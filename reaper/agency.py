"""Human Agency runtime: reversible state, previews, local export and consent gates.

This module is deliberately host-agnostic. It does not access the network, clock,
filesystem, shell or UI. Hosts inject timestamps, persistence and action handlers.
Irreversible actions are represented as proposals and require explicit confirmation.
"""
from __future__ import annotations

import copy
import hashlib
import json
import secrets
import threading
from dataclasses import dataclass, field
from typing import Any, Callable, Iterable, Mapping

SCHEMA = "reaper.human-agency.v1"
MAX_PAYLOAD_BYTES = 8 * 1024 * 1024


class AgencyError(ValueError):
    """Invalid state, stale revision, missing permission or malformed contract."""


def _canonical(value: Any) -> bytes:
    try:
        raw = json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False).encode("utf-8")
    except (TypeError, ValueError) as exc:
        raise AgencyError("agency values must be finite JSON-compatible data") from exc
    if len(raw) > MAX_PAYLOAD_BYTES:
        raise AgencyError("agency payload exceeds the configured 8 MiB limit")
    return raw


def _clone(value: Any) -> Any:
    _canonical(value)
    return copy.deepcopy(value)


@dataclass(frozen=True, slots=True)
class Event:
    revision: int
    actor: str
    kind: str
    at_ms: int
    reason: str
    before: dict[str, Any]
    after: dict[str, Any]

    def wire(self) -> dict[str, Any]:
        return {
            "revision": self.revision, "actor": self.actor, "kind": self.kind,
            "at_ms": self.at_ms, "reason": self.reason,
            "before": self.before, "after": self.after,
        }


@dataclass(frozen=True, slots=True)
class Action:
    name: str
    inputs: tuple[str, ...]
    outputs: tuple[str, ...]
    capability: str
    irreversible: bool
    handler: Callable[[dict[str, Any]], Mapping[str, Any]] = field(compare=False, repr=False)


@dataclass(frozen=True, slots=True)
class UIProfile:
    minimum_target_px: int
    text_scale: float
    voice_primary: bool
    captions: bool
    contrast: str
    one_hand_layout: bool


@dataclass(frozen=True, slots=True)
class SharedOperation:
    key: str
    value: Any
    actor: str
    lamport: int


@dataclass(slots=True)
class _Proposal:
    token: str
    action: str
    arguments: dict[str, Any]
    summary: str
    created_ms: int
    status: str = "pending"


class HumanAgency:
    """A deterministic control plane for user-owned application state.

    Revisions are immutable history points. Restoring an older revision appends a
    new event rather than erasing later history. Preview tokens are compare-and-
    swap guarded, so a stale draft cannot overwrite a newer committed state.
    """

    def __init__(self, initial: Mapping[str, Any] | None = None) -> None:
        state = dict(initial or {})
        _canonical(state)
        self._state = _clone(state)
        self._revision = 0
        self._events: list[Event] = [
            Event(0, "system", "initial", 0, "initial state", {}, _clone(state))
        ]
        self._previews: dict[str, tuple[int, dict[str, Any]]] = {}
        self._actions: dict[str, Action] = {}
        self._proposals: dict[str, _Proposal] = {}
        self._shared: dict[str, SharedOperation] = {}
        self._comments: list[dict[str, Any]] = []
        self._privacy: list[dict[str, Any]] = []
        self._memory: dict[str, dict[str, Any]] = {}
        self._attention: dict[str, int] = {}
        self._lock = threading.RLock()

    @property
    def revision(self) -> int:
        return self._revision

    def state(self) -> dict[str, Any]:
        with self._lock:
            return _clone(self._state)

    def timeline(self) -> list[dict[str, Any]]:
        with self._lock:
            return [event.wire() for event in self._events]

    def apply(
        self, patch: Mapping[str, Any], *, remove: Iterable[str] = (),
        actor: str, reason: str, at_ms: int, expected_revision: int | None = None,
    ) -> int:
        if not actor.strip() or not reason.strip() or at_ms < 0:
            raise AgencyError("actor, reason and non-negative at_ms are required")
        with self._lock:
            self._check_revision(expected_revision)
            before = _clone(self._state)
            after = _clone(self._state)
            for key in remove:
                if not isinstance(key, str) or not key:
                    raise AgencyError("removed state keys must be non-empty text")
                after.pop(key, None)
            for key, value in patch.items():
                if not isinstance(key, str) or not key:
                    raise AgencyError("state keys must be non-empty text")
                after[key] = _clone(value)
            _canonical(after)
            return self._append("patch", actor, reason, at_ms, before, after)

    def undo_to(self, target_revision: int, *, actor: str, at_ms: int,
                expected_revision: int | None = None) -> int:
        with self._lock:
            self._check_revision(expected_revision)
            target = next((e.after for e in self._events if e.revision == target_revision), None)
            if target is None:
                raise AgencyError("requested revision is not present in the local history")
            return self._append("restore", actor, f"restore revision {target_revision}",
                                at_ms, _clone(self._state), _clone(target))

    def preview(self, patch: Mapping[str, Any], *, remove: Iterable[str] = (),
                expected_revision: int | None = None) -> dict[str, Any]:
        with self._lock:
            self._check_revision(expected_revision)
            candidate = _clone(self._state)
            for key in remove:
                candidate.pop(key, None)
            for key, value in patch.items():
                if not isinstance(key, str) or not key:
                    raise AgencyError("preview keys must be non-empty text")
                candidate[key] = _clone(value)
            _canonical(candidate)
            token = secrets.token_urlsafe(24)
            self._previews[token] = (self._revision, candidate)
            return {"token": token, "base_revision": self._revision, "candidate": _clone(candidate)}

    def commit_preview(self, token: str, *, actor: str, reason: str, at_ms: int) -> int:
        with self._lock:
            item = self._previews.pop(token, None)
            if item is None:
                raise AgencyError("preview token is unknown, expired or already used")
            base_revision, candidate = item
            self._check_revision(base_revision)
            return self._append("preview_commit", actor, reason, at_ms,
                                _clone(self._state), candidate)

    def discard_preview(self, token: str) -> bool:
        with self._lock:
            return self._previews.pop(token, None) is not None

    def _append(self, kind: str, actor: str, reason: str, at_ms: int,
                before: dict[str, Any], after: dict[str, Any]) -> int:
        self._revision += 1
        self._state = _clone(after)
        self._events.append(Event(self._revision, actor, kind, at_ms, reason,
                                  _clone(before), _clone(after)))
        return self._revision

    def _check_revision(self, expected: int | None) -> None:
        if expected is not None and expected != self._revision:
            raise AgencyError(f"stale revision: expected {expected}, current {self._revision}")

    def export_json(self) -> str:
        with self._lock:
            body = {
                "schema": SCHEMA, "revision": self._revision,
                "state": self._state, "events": [event.wire() for event in self._events],
                "shared": {key: {"key": op.key, "value": op.value, "actor": op.actor,
                                 "lamport": op.lamport} for key, op in sorted(self._shared.items())},
                "comments": self._comments,
            }
            encoded = _canonical(body)
            envelope = {"body": body, "sha256": hashlib.sha256(encoded).hexdigest()}
            return json.dumps(envelope, ensure_ascii=False, sort_keys=True, separators=(",", ":"))

    @classmethod
    def import_json(cls, source: str) -> "HumanAgency":
        try:
            envelope = json.loads(source)
            body = envelope["body"]
            checksum = envelope["sha256"]
        except (ValueError, TypeError, KeyError) as exc:
            raise AgencyError("invalid agency export envelope") from exc
        if not isinstance(checksum, str) or hashlib.sha256(_canonical(body)).hexdigest() != checksum:
            raise AgencyError("agency export checksum mismatch")
        if body.get("schema") != SCHEMA:
            raise AgencyError("unsupported agency export schema")
        instance = cls(body.get("state", {}))
        events = body.get("events")
        if not isinstance(events, list) or not events:
            raise AgencyError("agency export must contain a non-empty event history")
        parsed: list[Event] = []
        for item in events:
            parsed.append(Event(
                int(item["revision"]), str(item["actor"]), str(item["kind"]),
                int(item["at_ms"]), str(item["reason"]),
                _clone(item["before"]), _clone(item["after"]),
            ))
        if parsed[-1].revision != int(body["revision"]) or parsed[-1].after != body["state"]:
            raise AgencyError("export history does not match its current state")
        if any(parsed[i].revision >= parsed[i + 1].revision for i in range(len(parsed) - 1)):
            raise AgencyError("event revisions must be strictly increasing")
        instance._events = parsed
        instance._revision = parsed[-1].revision
        instance._state = _clone(body["state"])
        for key, value in body.get("shared", {}).items():
            instance._shared[key] = SharedOperation(
                value["key"], _clone(value["value"]), value["actor"], int(value["lamport"])
            )
        instance._comments = _clone(body.get("comments", []))
        return instance

    def register_action(self, action: Action) -> None:
        if not action.name or not action.capability or action.name in self._actions:
            raise AgencyError("action name and capability must be unique and non-empty")
        self._actions[action.name] = action

    def plan(self, names: Iterable[str], initial_fields: Iterable[str],
             granted_capabilities: Iterable[str]) -> dict[str, Any]:
        fields = set(initial_fields)
        grants = set(granted_capabilities)
        steps = []
        for name in names:
            action = self._actions.get(name)
            if action is None or action.capability not in grants:
                raise AgencyError(f"action {name!r} is unavailable or not permitted")
            missing = set(action.inputs) - fields
            if missing:
                raise AgencyError(f"action {name!r} is missing inputs: {sorted(missing)}")
            fields.difference_update(action.outputs)
            fields.update(action.outputs)
            steps.append({"name": name, "capability": action.capability,
                          "inputs": list(action.inputs), "outputs": list(action.outputs),
                          "requires_confirmation": action.irreversible})
        return {"schema": "reaper.agency-action-plan.v1", "steps": steps,
                "result_fields": sorted(fields)}

    def run_plan(self, names: Iterable[str], values: Mapping[str, Any],
                 granted_capabilities: Iterable[str]) -> dict[str, Any]:
        steps = list(names)
        data = _clone(dict(values))
        self.plan(steps, data.keys(), granted_capabilities)
        for name in steps:
            action = self._actions[name]
            if action.irreversible:
                raise AgencyError("irreversible actions must be submitted as proposals")
            result = dict(action.handler(_clone(data)))
            if set(result) != set(action.outputs):
                raise AgencyError(f"action {name!r} returned an invalid output contract")
            data.update(_clone(result))
        return data

    def propose(self, action_name: str, arguments: Mapping[str, Any], *,
                summary: str, at_ms: int) -> str:
        action = self._actions.get(action_name)
        if action is None or not action.irreversible:
            raise AgencyError("only a registered irreversible action can become a proposal")
        if not summary.strip() or at_ms < 0:
            raise AgencyError("proposal summary and non-negative time are required")
        token = secrets.token_urlsafe(24)
        self._proposals[token] = _Proposal(token, action_name, _clone(dict(arguments)),
                                            summary, at_ms)
        return token

    def confirm(self, token: str, *, human_confirmed: bool,
                granted_capabilities: Iterable[str]) -> dict[str, Any]:
        proposal = self._proposals.get(token)
        if proposal is None or proposal.status != "pending":
            raise AgencyError("proposal is unknown or no longer pending")
        if human_confirmed is not True:
            raise AgencyError("explicit human confirmation is required")
        action = self._actions[proposal.action]
        if action.capability not in set(granted_capabilities):
            raise AgencyError("action capability is not granted")
        result = dict(action.handler(_clone(proposal.arguments)))
        if set(result) != set(action.outputs):
            raise AgencyError("action returned an invalid output contract")
        proposal.status = "confirmed"
        return _clone(result)

    @staticmethod
    def adaptive_profile(*, in_vehicle: bool = False, noisy: bool = False,
                         visual_fatigue: bool = False, one_hand: bool = False) -> UIProfile:
        return UIProfile(
            minimum_target_px=56 if in_vehicle or one_hand else 44,
            text_scale=1.25 if visual_fatigue else 1.0,
            voice_primary=in_vehicle,
            captions=noisy,
            contrast="soft" if visual_fatigue else "normal",
            one_hand_layout=one_hand or in_vehicle,
        )

    def merge_operations(self, operations: Iterable[SharedOperation]) -> dict[str, Any]:
        with self._lock:
            for op in operations:
                if not op.key or not op.actor or op.lamport < 0:
                    raise AgencyError("shared operations need key, actor and non-negative clock")
                _canonical(op.value)
                old = self._shared.get(op.key)
                if old is None or (op.lamport, op.actor) > (old.lamport, old.actor):
                    self._shared[op.key] = SharedOperation(op.key, _clone(op.value), op.actor, op.lamport)
            return {key: _clone(op.value) for key, op in sorted(self._shared.items())}

    def add_comment(self, object_id: str, actor: str, text: str, at_ms: int) -> None:
        if not object_id or not actor or not text.strip() or at_ms < 0:
            raise AgencyError("comment identity, author, text and time are required")
        self._comments.append({"object_id": object_id, "actor": actor,
                               "text": text, "at_ms": at_ms})

    @staticmethod
    def explain(decision: str, factors: Iterable[Mapping[str, Any]]) -> dict[str, Any]:
        rows = []
        for factor in factors:
            name, source = factor.get("name"), factor.get("source")
            weight = factor.get("weight")
            if not isinstance(name, str) or not isinstance(source, str) or not isinstance(weight, (int, float)):
                raise AgencyError("explanation factors require name, source and numeric weight")
            rows.append({"name": name, "source": source, "weight": float(weight),
                         "direction": "positive" if weight > 0 else "negative" if weight < 0 else "neutral"})
        rows.sort(key=lambda row: (-abs(row["weight"]), row["name"]))
        return {"decision": decision, "factors": rows,
                "evidence_sources": sorted({row["source"] for row in rows})}

    def privacy_receipt(self, *, subject: str, field: str, purpose: str,
                        destination: str, at_ms: int) -> None:
        if not all((subject, field, purpose, destination)) or at_ms < 0:
            raise AgencyError("privacy receipt fields and non-negative time are required")
        self._privacy.append({"subject": subject, "field": field, "purpose": purpose,
                              "destination": destination, "at_ms": at_ms})

    def privacy_report(self, subject: str) -> list[dict[str, Any]]:
        return [dict(row) for row in self._privacy if row["subject"] == subject]

    def forget_subject(self, subject: str) -> int:
        before = len(self._privacy)
        self._privacy = [row for row in self._privacy if row["subject"] != subject]
        self._memory = {key: value for key, value in self._memory.items()
                        if value["subject"] != subject}
        return before - len(self._privacy)

    def notify(self, *, notification_id: str, day_key: str, urgency: str,
               daily_budget: int) -> str:
        if not notification_id or not day_key or daily_budget < 0:
            raise AgencyError("notification id, day key and non-negative budget are required")
        if urgency == "urgent":
            return "deliver"
        if urgency not in {"normal", "low"}:
            raise AgencyError("urgency must be urgent, normal or low")
        used = self._attention.get(day_key, 0)
        if used >= daily_budget:
            return "defer_or_group"
        self._attention[day_key] = used + 1
        return "deliver"

    def remember(self, key: str, value: Any, *, subject: str, scope: str,
                 expires_ms: int, consumers: Iterable[str]) -> None:
        if not key or not subject or not scope or expires_ms < 0:
            raise AgencyError("memory needs key, subject, scope and non-negative expiry")
        allowed = sorted(set(consumers))
        self._memory[key] = {"value": _clone(value), "subject": subject, "scope": scope,
                             "expires_ms": expires_ms, "consumers": allowed}

    def recall(self, key: str, *, scope: str, consumer: str, now_ms: int) -> Any:
        item = self._memory.get(key)
        if item is None or now_ms > item["expires_ms"] or item["scope"] != scope:
            return None
        if consumer not in item["consumers"]:
            raise AgencyError("memory access is outside its declared consumer scope")
        return _clone(item["value"])

    def forget_memory(self, key: str) -> bool:
        return self._memory.pop(key, None) is not None

    @staticmethod
    def validate_extension(manifest: Mapping[str, Any], *,
                           granted_capabilities: Iterable[str], max_steps: int = 64) -> tuple[str, ...]:
        if manifest.get("schema") != "reaper.agency-extension.v1":
            raise AgencyError("unsupported extension manifest")
        actions = manifest.get("actions")
        capabilities = set(manifest.get("capabilities", []))
        if not isinstance(actions, list) or len(actions) > max_steps:
            raise AgencyError("extension exceeds its action budget")
        if not capabilities.issubset(set(granted_capabilities)):
            raise AgencyError("extension requests an ungranted capability")
        if any(not isinstance(name, str) or not name for name in actions):
            raise AgencyError("extension action names must be non-empty text")
        return tuple(actions)
