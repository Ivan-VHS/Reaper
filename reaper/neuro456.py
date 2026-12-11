"""Reaper 456 NeuroFabric: deterministic orchestration for Reaper neurofunctions.

456 is an orchestration protocol, not a claim that this module performs neural
network inference. It registers Reaper functions as bounded event handlers and
runs them through an explicit dependency/effect contract.
"""
from __future__ import annotations

import copy
import heapq
import json
import re
import threading
from collections import deque
from collections.abc import Callable, Mapping
from typing import Any

from .errors import ExecutionLimitError, ReaperRuntimeError
from .lexer import Token


class Neuro456Error(ReaperRuntimeError):
    """A NeuroFabric registration, contract, or execution error."""


class Neuro456:
    """Per-interpreter registry and deterministic execution fabric.

    The default capability set is intentionally local and low-risk. A trusted
    embedding host may provide a replacement capability allow-list at construction;
    Reaper source code cannot grant itself capabilities.
    """

    PROTOCOL = "reaper.456.neurofabric.v1"
    BRAND = "REAPER 456 // NEUROFABRIC"
    PHASES = ("observe", "normalize", "plan", "commit")
    ROLES = ("classify", "recall", "select", "compose", "verify")
    GUARANTEES = (
        "deterministic_order",
        "explicit_effects",
        "bounded_execution",
        "transactional_state_patch",
        "trace_journal",
        "fail_closed_dependencies",
    )
    DEFAULT_CAPABILITIES = frozenset({"pure", "state.read", "state.write"})
    _ID = re.compile(r"^n456\.[a-z][a-z0-9_.-]{0,94}$")
    _EVENT = re.compile(r"^(?:\*|[a-z][a-z0-9_.-]{0,126})$")
    _EFFECT = re.compile(r"^[a-z][a-z0-9_.-]{0,63}$")
    _TYPE_NAMES = {"any", "text", "integer", "number", "boolean", "map", "list"}

    def __init__(
        self,
        interpreter: Any,
        *,
        capabilities: set[str] | frozenset[str] | None = None,
        max_functions: int = 4096,
        max_handlers_per_dispatch: int = 256,
        max_payload_bytes: int = 262_144,
        journal_size: int = 256,
    ) -> None:
        for name, value, minimum in (
            ("max_functions", max_functions, 1),
            ("max_handlers_per_dispatch", max_handlers_per_dispatch, 1),
            ("max_payload_bytes", max_payload_bytes, 256),
            ("journal_size", journal_size, 1),
        ):
            if isinstance(value, bool) or not isinstance(value, int) or value < minimum:
                raise ValueError(f"{name} must be an integer >= {minimum}")

        self.interpreter = interpreter
        self.capabilities = self._normalize_capabilities(
            self.DEFAULT_CAPABILITIES if capabilities is None else capabilities
        )
        self.max_functions = max_functions
        self.max_handlers_per_dispatch = max_handlers_per_dispatch
        self.max_payload_bytes = max_payload_bytes
        self._registry: dict[str, dict[str, Any]] = {}
        self._state: dict[str, Any] = {}
        self._journal: deque[dict[str, Any]] = deque(maxlen=journal_size)
        self._next_run_id = 1
        self._lock = threading.RLock()
        self._dispatching = False

    @staticmethod
    def _normalize_capabilities(values: Any) -> frozenset[str]:
        if not isinstance(values, (set, frozenset, list, tuple)):
            raise ValueError("capabilities must be a set or list of text labels")
        normalized: set[str] = set()
        for value in values:
            if not isinstance(value, str) or not Neuro456._EFFECT.fullmatch(value):
                raise ValueError("capability labels must be lowercase identifiers")
            normalized.add(value)
        return frozenset(normalized)

    def _json_copy(self, value: Any, label: str) -> Any:
        try:
            rendered = json.dumps(
                value,
                ensure_ascii=False,
                sort_keys=True,
                separators=(",", ":"),
                allow_nan=False,
            )
            encoded = rendered.encode("utf-8")
            if len(encoded) > self.max_payload_bytes:
                raise Neuro456Error(
                    f"{label} exceeds the 456 payload limit ({self.max_payload_bytes} bytes)"
                )
            return json.loads(rendered)
        except Neuro456Error:
            raise
        except (TypeError, ValueError, RecursionError, UnicodeError) as error:
            raise Neuro456Error(f"{label} must be finite JSON-compatible data: {error}") from error

    @staticmethod
    def _text(value: Any, label: str, maximum: int = 128) -> str:
        if not isinstance(value, str) or not value.strip() or len(value) > maximum:
            raise Neuro456Error(f"{label} must be non-empty text (max {maximum} characters)")
        return value

    @staticmethod
    def _integer(value: Any, label: str, minimum: int, maximum: int) -> int:
        if isinstance(value, bool) or not isinstance(value, int) or not minimum <= value <= maximum:
            raise Neuro456Error(f"{label} must be a whole number in [{minimum}, {maximum}]")
        return value

    def _validate_callback(self, callback: Any) -> None:
        # Reaper UserFunction exposes parameters but is intentionally not a Python
        # callable. Host callbacks are accepted for embedding/tests and are still
        # invoked through the same one-context contract.
        parameters = getattr(callback, "parameters", None)
        if parameters is not None:
            if len(parameters) != 1:
                raise Neuro456Error("a 456 handler must declare exactly one context parameter")
            return
        minimum = getattr(callback, "minimum", None)
        maximum = getattr(callback, "maximum", None)
        if minimum is not None:
            if minimum > 1 or (maximum is not None and maximum < 1):
                raise Neuro456Error("a 456 builtin handler must accept exactly one context argument")
            return
        if not callable(callback):
            raise Neuro456Error("handler must be a Reaper craft function or host callback")

    def _normalize_schema(self, schema: Any) -> dict[str, Any] | None:
        if schema is None:
            return None
        if not isinstance(schema, Mapping) or not all(isinstance(k, str) for k in schema):
            raise Neuro456Error("input schema must be a map or nothing")
        properties = schema.get("properties", {})
        required = schema.get("required", [])
        allow_extra = schema.get("allow_extra", False)
        if not isinstance(properties, Mapping) or not all(isinstance(k, str) for k in properties):
            raise Neuro456Error("schema.properties must be a map")
        if not isinstance(required, (list, tuple)) or any(not isinstance(k, str) for k in required):
            raise Neuro456Error("schema.required must be a list of field names")
        if not isinstance(allow_extra, bool):
            raise Neuro456Error("schema.allow_extra must be boolean")
        normalized_properties: dict[str, str] = {}
        for field, type_name in properties.items():
            if not isinstance(type_name, str) or type_name not in self._TYPE_NAMES:
                raise Neuro456Error(
                    f"schema field '{field}' has unsupported type '{type_name}'"
                )
            normalized_properties[field] = type_name
        unknown_required = sorted(set(required) - set(normalized_properties))
        if unknown_required:
            raise Neuro456Error("required schema fields need declared properties: " + ", ".join(unknown_required))
        return {
            "properties": normalized_properties,
            "required": sorted(set(required)),
            "allow_extra": allow_extra,
        }

    def _validate_payload(self, schema: dict[str, Any] | None, payload: dict[str, Any], function_id: str) -> None:
        if schema is None:
            return
        properties = schema["properties"]
        missing = [key for key in schema["required"] if key not in payload]
        if missing:
            raise Neuro456Error(f"{function_id}: missing required payload field(s): {', '.join(missing)}")
        if not schema["allow_extra"]:
            extras = sorted(set(payload) - set(properties))
            if extras:
                raise Neuro456Error(f"{function_id}: unexpected payload field(s): {', '.join(extras)}")
        for key, expected in properties.items():
            if key not in payload:
                continue
            value = payload[key]
            valid = (
                expected == "any"
                or (expected == "text" and isinstance(value, str))
                or (expected == "integer" and isinstance(value, int) and not isinstance(value, bool))
                or (expected == "number" and isinstance(value, (int, float)) and not isinstance(value, bool))
                or (expected == "boolean" and isinstance(value, bool))
                or (expected == "map" and isinstance(value, dict))
                or (expected == "list" and isinstance(value, list))
            )
            if not valid:
                raise Neuro456Error(
                    f"{function_id}: payload field '{key}' must have type {expected}"
                )

    def register(
        self,
        function_id: Any,
        event: Any,
        handler: Any,
        priority: Any,
        effects: Any,
        depends_on: Any,
        schema: Any,
    ) -> dict[str, Any]:
        """Register a handler; dependencies must already be registered."""
        if not isinstance(function_id, str) or not self._ID.fullmatch(function_id):
            raise Neuro456Error("456 function id must match n456.<lowercase-name>")
        if not isinstance(event, str) or not self._EVENT.fullmatch(event):
            raise Neuro456Error("456 event must be a lowercase event name or '*'")
        self._validate_callback(handler)
        priority_value = self._integer(priority, "priority", -1000, 1000)

        if not isinstance(effects, (list, tuple)) or len(effects) > 16:
            raise Neuro456Error("effects must be a list of at most 16 labels")
        normalized_effects: list[str] = []
        for effect in effects:
            if not isinstance(effect, str) or not self._EFFECT.fullmatch(effect):
                raise Neuro456Error("effect labels must be lowercase identifiers")
            if effect not in normalized_effects:
                normalized_effects.append(effect)
        if not normalized_effects:
            normalized_effects = ["pure"]

        if not isinstance(depends_on, (list, tuple)) or len(depends_on) > 64:
            raise Neuro456Error("depends_on must be a list of at most 64 function ids")
        if any(not isinstance(item, str) or not self._ID.fullmatch(item) for item in depends_on):
            raise Neuro456Error("dependency ids must match n456.<lowercase-name>")
        dependencies = sorted(set(depends_on))
        normalized_schema = self._normalize_schema(schema)

        with self._lock:
            if self._dispatching:
                raise Neuro456Error("the 456 registry is immutable during dispatch")
            if function_id in self._registry:
                raise Neuro456Error(f"456 function '{function_id}' is already registered")
            if len(self._registry) >= self.max_functions:
                raise Neuro456Error(f"456 registry limit ({self.max_functions}) exceeded")
            missing = [item for item in dependencies if item not in self._registry]
            if missing:
                raise Neuro456Error("register dependencies first: " + ", ".join(missing))
            record = {
                "id": function_id,
                "event": event,
                "handler": handler,
                "priority": priority_value,
                "effects": sorted(normalized_effects),
                "depends_on": dependencies,
                "schema": normalized_schema,
                "enabled": True,
            }
            self._registry[function_id] = record

        return {
            "ok": True,
            "protocol": self.PROTOCOL,
            "id": function_id,
            "event": event,
            "priority": priority_value,
            "effects": sorted(normalized_effects),
            "depends_on": dependencies,
        }

    def enable(self, function_id: Any, enabled: Any) -> dict[str, Any]:
        if not isinstance(function_id, str) or not self._ID.fullmatch(function_id):
            raise Neuro456Error("456 function id is invalid")
        if not isinstance(enabled, bool):
            raise Neuro456Error("enabled must be boolean")
        with self._lock:
            if self._dispatching:
                raise Neuro456Error("the 456 registry cannot change during dispatch")
            record = self._registry.get(function_id)
            if record is None:
                raise Neuro456Error(f"unknown 456 function '{function_id}'")
            record["enabled"] = enabled
        return {"ok": True, "id": function_id, "enabled": enabled}

    def _selected(self, event: str) -> dict[str, dict[str, Any]]:
        selected = {
            key: value
            for key, value in self._registry.items()
            if value["enabled"] and value["event"] in {event, "*"}
        }
        pending = list(selected.values())
        cursor = 0
        while cursor < len(pending):
            record = pending[cursor]
            cursor += 1
            for dependency in record["depends_on"]:
                if dependency not in selected:
                    selected[dependency] = self._registry[dependency]
                    pending.append(selected[dependency])
        if len(selected) > self.max_handlers_per_dispatch:
            raise Neuro456Error(
                f"456 dispatch handler limit ({self.max_handlers_per_dispatch}) exceeded"
            )
        return selected

    @staticmethod
    def _execution_order(selected: dict[str, dict[str, Any]]) -> list[str]:
        dependencies = {
            key: {item for item in record["depends_on"] if item in selected}
            for key, record in selected.items()
        }
        dependents: dict[str, list[str]] = {key: [] for key in selected}
        for key, required in dependencies.items():
            for dependency in required:
                dependents[dependency].append(key)
        ready: list[tuple[int, str]] = [
            (-selected[key]["priority"], key)
            for key, required in dependencies.items()
            if not required
        ]
        heapq.heapify(ready)
        order: list[str] = []
        while ready:
            _, function_id = heapq.heappop(ready)
            order.append(function_id)
            for dependent in sorted(dependents[function_id]):
                dependencies[dependent].discard(function_id)
                if not dependencies[dependent]:
                    heapq.heappush(ready, (-selected[dependent]["priority"], dependent))
        if len(order) != len(selected):
            raise Neuro456Error("456 dependency graph contains a cycle")
        return order

    def _invoke(self, handler: Any, context: dict[str, Any], function_id: str) -> Any:
        if getattr(handler, "parameters", None) is not None or getattr(handler, "minimum", None) is not None:
            token = Token("BUILTIN", "456." + function_id, 1, 1)
            return self.interpreter._call(handler, [context], token)
        return handler(context)

    def dispatch(self, event: Any, payload: Any) -> dict[str, Any]:
        """Run one event through its deterministic, dependency-ordered plan."""
        event_name = self._text(event, "event", 127)
        if not self._EVENT.fullmatch(event_name) or event_name == "*":
            raise Neuro456Error("dispatch event must be a concrete lowercase event name")
        if not isinstance(payload, Mapping) or not all(isinstance(key, str) for key in payload):
            raise Neuro456Error("456 event payload must be a map with text keys")
        safe_payload = self._json_copy(dict(payload), "event payload")

        with self._lock:
            if self._dispatching:
                raise Neuro456Error("nested 456 dispatch is not permitted")
            self._dispatching = True
            run_id = self._next_run_id
            self._next_run_id += 1
            initial_state = copy.deepcopy(self._state)

        results: list[dict[str, Any]] = []
        completed: set[str] = set()
        failed: set[str] = set()
        unavailable: set[str] = set()
        signals: list[Any] = []
        previous: Any = None
        halted = False
        try:
            selected = self._selected(event_name)
            order = self._execution_order(selected)
            working_state = copy.deepcopy(initial_state)
            for function_id in order:
                record = selected[function_id]
                unmet = [item for item in record["depends_on"] if item in unavailable]
                if halted or unmet or not record["enabled"]:
                    reason = (
                        "pipeline_halted" if halted
                        else "dependency_failed" if unmet
                        else "disabled_dependency"
                    )
                    unavailable.add(function_id)
                    results.append({"id": function_id, "status": "skipped", "reason": reason})
                    continue

                denied = sorted(set(record["effects"]) - self.capabilities)
                if denied:
                    failed.add(function_id)
                    unavailable.add(function_id)
                    results.append({
                        "id": function_id,
                        "status": "denied",
                        "reason": "missing_capability",
                        "effects": denied,
                    })
                    continue

                try:
                    self._validate_payload(record["schema"], safe_payload, function_id)
                    context = {
                        "protocol": self.PROTOCOL,
                        "run_id": run_id,
                        "phase": list(self.PHASES),
                        "function_id": function_id,
                        "event": event_name,
                        "payload": copy.deepcopy(safe_payload),
                        "state": (
                            copy.deepcopy(working_state)
                            if "state.read" in record["effects"] else {}
                        ),
                        "previous": copy.deepcopy(previous),
                        "signals": copy.deepcopy(signals),
                    }
                    raw_result = self._invoke(record["handler"], context, function_id)
                    safe_result = self._json_copy(raw_result, f"{function_id} result")
                    value = safe_result
                    patch: dict[str, Any] = {}
                    new_signals: list[Any] = []
                    should_halt = False
                    if isinstance(safe_result, dict) and any(
                        key in safe_result for key in ("value", "state_patch", "signals", "halt")
                    ):
                        value = safe_result.get("value")
                        patch_value = safe_result.get("state_patch", {})
                        if not isinstance(patch_value, dict):
                            raise Neuro456Error(f"{function_id}: state_patch must be a map")
                        patch = patch_value
                        if patch and "state.write" not in record["effects"]:
                            raise Neuro456Error(
                                f"{function_id}: state_patch requires declared state.write effect"
                            )
                        new_signals = safe_result.get("signals", [])
                        if not isinstance(new_signals, list):
                            raise Neuro456Error(f"{function_id}: signals must be a list")
                        should_halt = safe_result.get("halt", False)
                        if not isinstance(should_halt, bool):
                            raise Neuro456Error(f"{function_id}: halt must be boolean")

                    candidate_state = copy.deepcopy(working_state)
                    candidate_state.update(copy.deepcopy(patch))
                    candidate_state = self._json_copy(candidate_state, "456 state")
                    candidate_signals = self._json_copy(
                        [*signals, *new_signals], "456 signals"
                    )
                    working_state = candidate_state
                    signals = candidate_signals
                    previous = value
                    completed.add(function_id)
                    results.append({"id": function_id, "status": "completed", "value": value})
                    halted = should_halt
                except ExecutionLimitError:
                    raise
                except Exception as error:
                    failed.add(function_id)
                    unavailable.add(function_id)
                    results.append({
                        "id": function_id,
                        "status": "failed",
                        "error": str(error)[:512],
                    })

            if failed:
                overall = "degraded"
                committed_state = initial_state
            elif halted:
                overall = "halted"
                committed_state = working_state
            elif not order:
                overall = "no_match"
                committed_state = initial_state
            else:
                overall = "completed"
                committed_state = working_state

            report = {
                "protocol": self.PROTOCOL,
                "brand": self.BRAND,
                "run_id": run_id,
                "event": event_name,
                "status": overall,
                "order": order,
                "results": results,
                "value": previous,
                "state": copy.deepcopy(committed_state),
                "state_committed": not bool(failed),
                "signals": copy.deepcopy(signals),
                "counts": {
                    "selected": len(order),
                    "completed": len(completed),
                    "failed_or_skipped": len(unavailable),
                    "failed": len(failed),
                },
            }
            safe_report = self._json_copy(report, "456 dispatch report")
            with self._lock:
                self._state = committed_state
                self._journal.append({
                    "run_id": run_id,
                    "event": event_name,
                    "status": overall,
                    "order": order,
                    "counts": safe_report["counts"],
                })
            return safe_report
        finally:
            with self._lock:
                self._dispatching = False

    def catalog(self) -> list[dict[str, Any]]:
        with self._lock:
            records = sorted(
                self._registry.values(),
                key=lambda item: (item["event"], -item["priority"], item["id"]),
            )
            return [
                {
                    "id": item["id"],
                    "event": item["event"],
                    "priority": item["priority"],
                    "effects": list(item["effects"]),
                    "depends_on": list(item["depends_on"]),
                    "enabled": item["enabled"],
                }
                for item in records
            ]

    def inspect(self) -> dict[str, Any]:
        with self._lock:
            return {
                "protocol": self.PROTOCOL,
                "brand": self.BRAND,
                "version": 1,
                "phases": list(self.PHASES),
                "roles": list(self.ROLES),
                "guarantees": list(self.GUARANTEES),
                "registered": len(self._registry),
                "enabled": sum(1 for item in self._registry.values() if item["enabled"]),
                "capabilities": sorted(self.capabilities),
                "state_keys": sorted(self._state),
                "journal_entries": len(self._journal),
                "recent_runs": list(self._journal)[-16:],
            }

    def reset_state(self) -> dict[str, Any]:
        with self._lock:
            if self._dispatching:
                raise Neuro456Error("456 state cannot be reset during dispatch")
            removed = len(self._state)
            self._state.clear()
        return {"ok": True, "removed_keys": removed}
