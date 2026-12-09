"""Bounded dual-anchor Prism execution for the Reaper reference runtime."""

from __future__ import annotations

import math
import re
from dataclasses import dataclass
from typing import Any, Callable


MAX_PRISM_STEPS = 256
MAX_PRISM_DEPTH = 64
_IDENTIFIER = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")

_DEFAULT_INVARIANTS = (
    "non_destructive",
    "deterministic_order",
    "traceable_steps",
)
_SUPPORTED_INVARIANTS = frozenset(
    {
        *_DEFAULT_INVARIANTS,
        "preserve_type",
        "preserve_map_keys",
    }
)
_META_CAPABILITIES = frozenset({"score", "format"})


class PrismContractError(ValueError):
    """A Prism descriptor or value violates the v1 contract."""


class PrismExecutionError(ValueError):
    """A Prism capability failed while the configured policy required failure."""


@dataclass(frozen=True, slots=True)
class OsnovaAnchor:
    invariants: tuple[str, ...]
    max_steps: int
    checkpoint: str
    on_error: str


@dataclass(frozen=True, slots=True)
class VtorayaAnchor:
    capabilities: tuple[tuple[str, Any], ...]


@dataclass(frozen=True, slots=True)
class Prism:
    name: str
    osnova: OsnovaAnchor
    vtoraya: VtorayaAnchor
    facets: tuple[str, ...]


class PrismRuntime:
    """Coordinates Reaper callbacks under an explicit Osnova/Vtoraya pair."""

    def __init__(
        self,
        invoke: Callable[[Any, list[Any]], Any],
        require_callable: Callable[[Any], None],
        max_steps: int,
        max_collection_items: int,
        max_text_length: int,
    ) -> None:
        self._invoke = invoke
        self._require_callable = require_callable
        self._max_steps = min(max_steps, MAX_PRISM_STEPS)
        self._max_collection_items = max_collection_items
        self._max_text_length = max_text_length

    def osnova(self, configuration: Any = None) -> OsnovaAnchor:
        config = self._mapping(configuration, "osnova configuration", optional=True)
        self._reject_unknown(config, {"invariants", "max_steps", "checkpoint", "on_error"}, "osnova")

        invariants_value = config.get("invariants", list(_DEFAULT_INVARIANTS))
        invariants = self._string_sequence(invariants_value, "osnova invariants")
        if len(invariants) != len(set(invariants)):
            raise PrismContractError("osnova invariants must not contain duplicates")
        unknown = [name for name in invariants if name not in _SUPPORTED_INVARIANTS]
        if unknown:
            raise PrismContractError("unsupported osnova invariant: " + ", ".join(unknown))

        required = {"non_destructive", "deterministic_order"}
        missing = sorted(required - set(invariants))
        if missing:
            raise PrismContractError(
                "osnova must include mandatory invariant(s): " + ", ".join(missing)
            )

        max_steps = config.get("max_steps", self._max_steps)
        if isinstance(max_steps, bool) or not isinstance(max_steps, int):
            raise PrismContractError("osnova max_steps must be a whole number")
        if max_steps < 1 or max_steps > self._max_steps:
            raise PrismContractError(
                "osnova max_steps must be between 1 and " + str(self._max_steps)
            )

        checkpoint = config.get("checkpoint", "before_apply")
        if checkpoint != "before_apply":
            raise PrismContractError("osnova checkpoint currently supports only 'before_apply'")

        on_error = config.get("on_error", "rollback")
        if not isinstance(on_error, str) or on_error not in {"rollback", "raise"}:
            raise PrismContractError("osnova on_error must be 'rollback' or 'raise'")

        return OsnovaAnchor(tuple(invariants), max_steps, checkpoint, on_error)

    def vtoraya(self, capabilities: Any) -> VtorayaAnchor:
        if not isinstance(capabilities, dict):
            raise PrismContractError("vtoraya expects a map of named Reaper functions")
        if len(capabilities) > self._max_collection_items:
            raise PrismContractError("vtoraya capability limit exceeded")
        if not capabilities:
            raise PrismContractError("vtoraya must provide at least one capability")

        normalized: list[tuple[str, Any]] = []
        for name, function in capabilities.items():
            if not self._valid_identifier(name):
                raise PrismContractError("vtoraya capability names must be Reaper identifiers")
            self._require_callable(function)
            normalized.append((name, function))
        return VtorayaAnchor(tuple(normalized))

    def prism(
        self,
        name: Any,
        osnova: Any,
        vtoraya: Any,
        facets: Any = None,
    ) -> Prism:
        if not self._valid_identifier(name):
            raise PrismContractError("prism name must be a Reaper identifier")
        if not isinstance(osnova, OsnovaAnchor):
            raise PrismContractError("prism requires an explicit osnova(...) anchor")
        if not isinstance(vtoraya, VtorayaAnchor):
            raise PrismContractError("prism requires an explicit vtoraya(...) anchor")

        available = dict(vtoraya.capabilities)
        if facets is None:
            selected = [
                key for key in available
                if key not in _META_CAPABILITIES
            ]
        else:
            selected = self._string_sequence(facets, "prism facets")
        if len(selected) != len(set(selected)):
            raise PrismContractError("prism facets must not contain duplicates")
        missing = [key for key in selected if key not in available]
        if missing:
            raise PrismContractError("unknown vtoraya facet: " + ", ".join(missing))
        if len(selected) > osnova.max_steps:
            raise PrismContractError("prism facet count exceeds osnova max_steps")
        return Prism(name, osnova, vtoraya, tuple(selected))

    def bind_secondary(self, prism: Any, name: Any, function: Any) -> Prism:
        current = self._require_prism(prism)
        if not self._valid_identifier(name):
            raise PrismContractError("secondary capability name must be a Reaper identifier")
        self._require_callable(function)
        capabilities = dict(current.vtoraya.capabilities)
        if name in capabilities:
            raise PrismContractError("vtoraya capability already exists: " + name)
        capabilities[name] = function
        facets = current.facets
        if name not in _META_CAPABILITIES:
            facets = (*facets, name)
        if len(facets) > current.osnova.max_steps:
            raise PrismContractError("binding would exceed osnova max_steps")
        return Prism(
            current.name,
            current.osnova,
            VtorayaAnchor(tuple(capabilities.items())),
            tuple(facets),
        )

    def saturate(self, target: Any, prism: Any) -> dict[str, Any]:
        current_prism = self._require_prism(prism)
        baseline = self._snapshot(target)
        current = self._snapshot(target)
        ledger: list[dict[str, Any]] = []
        capabilities = dict(current_prism.vtoraya.capabilities)

        for index, name in enumerate(current_prism.facets):
            before_step = self._snapshot(current)
            try:
                candidate = self._snapshot(
                    self._invoke(capabilities[name], [self._snapshot(before_step)])
                )
                self._verify_invariants(current_prism.osnova, baseline, candidate)
            except Exception as error:
                if self._is_execution_limit(error):
                    raise
                ledger.append(
                    {
                        "index": index,
                        "capability": name,
                        "source": "vtoraya",
                        "status": "failed",
                        "error": str(error),
                    }
                )
                if current_prism.osnova.on_error == "raise":
                    raise PrismExecutionError(
                        "prism '" + current_prism.name + "' failed at capability '"
                        + name + "': " + str(error)
                    ) from error
                return {
                    "kind": "saturated_view",
                    "version": 1,
                    "prism": current_prism.name,
                    "status": "rolled_back",
                    "value": self._snapshot(baseline),
                    "baseline": self._snapshot(baseline),
                    "completed_steps": len(ledger) - 1,
                    "failed_capability": name,
                    "error": str(error),
                    "ledger": ledger,
                }

            current = candidate
            ledger.append(
                {
                    "index": index,
                    "capability": name,
                    "source": "vtoraya",
                    "status": "applied",
                }
            )

        return {
            "kind": "saturated_view",
            "version": 1,
            "prism": current_prism.name,
            "status": "sealed",
            "value": current,
            "baseline": baseline,
            "completed_steps": len(ledger),
            "failed_capability": None,
            "error": None,
            "ledger": ledger,
        }

    def project_slice(self, target: Any, selector: Any, prism: Any) -> dict[str, Any]:
        current_prism = self._require_prism(prism)
        raw_slice, normalized_selector = self._extract_slice(target, selector)
        result = self.saturate(raw_slice, current_prism)
        return {
            "kind": "projected_slice",
            "version": 1,
            "prism": current_prism.name,
            "source_kind": self._kind(target),
            "selector": normalized_selector,
            "lineage": {
                "source_kind": self._kind(target),
                "selector": self._snapshot(normalized_selector),
            },
            "status": result["status"],
            "baseline": self._snapshot(result["baseline"]),
            "value": self._snapshot(result["value"]),
            "completed_steps": result["completed_steps"],
            "failed_capability": result["failed_capability"],
            "error": result["error"],
            "ledger": self._snapshot(result["ledger"]),
        }

    def refract(self, target: Any, prism: Any, facets: Any = None) -> dict[str, Any]:
        current_prism = self._require_prism(prism)
        selected = (
            current_prism.facets
            if facets is None
            else self._string_sequence(facets, "refract facets")
        )
        if len(selected) != len(set(selected)):
            raise PrismContractError("refract facets must not contain duplicates")
        capabilities = dict(current_prism.vtoraya.capabilities)
        missing = [name for name in selected if name not in capabilities]
        if missing:
            raise PrismContractError("unknown vtoraya facet: " + ", ".join(missing))
        if len(selected) > current_prism.osnova.max_steps:
            raise PrismContractError("refract facet count exceeds osnova max_steps")

        baseline = self._snapshot(target)
        beams: list[dict[str, Any]] = []
        for name in selected:
            view = self._snapshot(
                self._invoke(capabilities[name], [self._snapshot(baseline)])
            )
            beams.append({"facet": name, "source": "vtoraya", "view": view})
        return {
            "kind": "refracted_view",
            "version": 1,
            "prism": current_prism.name,
            "baseline": baseline,
            "beams": beams,
        }

    def synthesize(self, fragments: Any, prism: Any) -> dict[str, Any]:
        current_prism = self._require_prism(prism)
        if not isinstance(fragments, (list, tuple)):
            raise PrismContractError("synthesize expects a list of fragments")
        if len(fragments) > current_prism.osnova.max_steps:
            raise PrismContractError("synthesize fragment count exceeds osnova max_steps")
        ranked = self._snapshot(list(fragments))
        capabilities = dict(current_prism.vtoraya.capabilities)
        scorer = capabilities.get("score")
        formatter = capabilities.get("format")
        if scorer is not None:
            scored: list[tuple[float, int, Any]] = []
            for index, fragment in enumerate(ranked):
                score = self._invoke(scorer, [self._snapshot(fragment)])
                if isinstance(score, bool) or not isinstance(score, (int, float)):
                    raise PrismContractError("vtoraya score capability must return a number")
                if not math.isfinite(float(score)):
                    raise PrismContractError("vtoraya score capability returned a non-finite score")
                scored.append((float(score), index, fragment))
            scored.sort(key=lambda item: (-item[0], item[1]))
            ranked = [item[2] for item in scored]

        value = (
            self._snapshot(self._invoke(formatter, [self._snapshot(ranked)]))
            if formatter is not None
            else {"prism": current_prism.name, "count": len(ranked), "fragments": ranked}
        )
        return {
            "kind": "synthesis",
            "version": 1,
            "prism": current_prism.name,
            "ranked": scorer is not None,
            "value": value,
            "fragments": ranked,
        }

    def guard_step(
        self,
        step: Any,
        state: Any,
        prism: Any,
        fallback: Any = None,
    ) -> dict[str, Any]:
        current_prism = self._require_prism(prism)
        capabilities = dict(current_prism.vtoraya.capabilities)
        step_name, function = self._resolve_step(step, capabilities)
        fallback_name, fallback_function = (
            self._resolve_step(fallback, capabilities)
            if fallback is not None
            else (None, None)
        )
        baseline = self._snapshot(state)
        try:
            value = self._snapshot(self._invoke(function, [self._snapshot(baseline)]))
            self._verify_invariants(current_prism.osnova, baseline, value)
            status = "applied"
            source = "vtoraya" if step_name is not None else "inline"
            error_text = None
        except Exception as error:
            if self._is_execution_limit(error):
                raise
            if fallback_function is not None:
                try:
                    value = self._snapshot(
                        self._invoke(fallback_function, [self._snapshot(baseline)])
                    )
                    self._verify_invariants(current_prism.osnova, baseline, value)
                    status = "fallback"
                    source = "vtoraya"
                    error_text = str(error)
                except Exception as fallback_error:
                    if self._is_execution_limit(fallback_error):
                        raise
                    return self._guard_failure(
                        current_prism, baseline, step_name, fallback_name, error,
                        fallback_error,
                    )
            else:
                return self._guard_failure(
                    current_prism, baseline, step_name, fallback_name, error, None
                )

        return {
            "kind": "guarded_step",
            "version": 1,
            "prism": current_prism.name,
            "status": status,
            "source": source,
            "step": step_name or "inline",
            "fallback": fallback_name,
            "value": value,
            "baseline": baseline,
            "error": error_text,
            "ledger": [
                {
                    "index": 0,
                    "capability": step_name or "inline",
                    "source": source,
                    "status": status,
                }
            ],
        }

    def weave_functions(self, primary: Any, secondary: Any) -> VtorayaAnchor:
        if not isinstance(primary, dict) or not isinstance(secondary, dict):
            raise PrismContractError("weave_functions expects two maps of named Reaper functions")
        if len(primary) + len(secondary) > self._max_collection_items:
            raise PrismContractError("woven capability count exceeds interpreter limits")
        merged: dict[str, Any] = {}
        for name, function in (*primary.items(), *secondary.items()):
            if name in merged:
                raise PrismContractError("weave_functions capability collision: " + str(name))
            merged[name] = function
        return self.vtoraya(merged)

    def compose_prisms(self, left: Any, right: Any) -> Prism:
        first = self._require_prism(left)
        second = self._require_prism(right)
        first_invariants = first.osnova.invariants
        for invariant in second.osnova.invariants:
            if invariant not in first_invariants:
                first_invariants = (*first_invariants, invariant)
        if first.osnova.on_error != second.osnova.on_error:
            raise PrismContractError("compose_prisms requires matching osnova on_error policies")
        capabilities = dict(first.vtoraya.capabilities)
        for name, function in second.vtoraya.capabilities:
            if name in capabilities and capabilities[name] is not function:
                raise PrismContractError("compose_prisms capability collision: " + name)
            capabilities[name] = function
        facets = tuple(dict.fromkeys((*first.facets, *second.facets)))
        max_steps = min(first.osnova.max_steps, second.osnova.max_steps)
        if len(facets) > max_steps:
            raise PrismContractError("composed facets exceed the combined osnova step limit")
        name = first.name + "_" + second.name
        if not self._valid_identifier(name):
            raise PrismContractError("composed prism name is too long or invalid")
        return Prism(
            name,
            OsnovaAnchor(
                tuple(first_invariants),
                max_steps,
                "before_apply",
                first.osnova.on_error,
            ),
            VtorayaAnchor(tuple(capabilities.items())),
            facets,
        )

    def inspect_saturation(self, view: Any) -> dict[str, Any]:
        self._require_view(view)
        if view.get("kind") not in {"saturated_view", "projected_slice", "guarded_step"}:
            raise PrismContractError("expected a saturation, projected-slice or guarded-step result")
        ledger = view.get("ledger")
        if not isinstance(ledger, list):
            raise PrismContractError("saturated view ledger must be a list")
        return {
            "prism": view.get("prism"),
            "status": view.get("status"),
            "completed_steps": view.get("completed_steps", 0),
            "failed_capability": view.get("failed_capability"),
            "capabilities": [entry.get("capability") for entry in ledger],
            "ledger": self._snapshot(ledger),
            "error": view.get("error"),
        }

    def diff_against_osnova(self, view: Any) -> dict[str, Any]:
        self._require_view(view)
        baseline = self._snapshot(view["baseline"])
        current = self._snapshot(view["value"])
        return {
            "prism": view.get("prism"),
            "changed": baseline != current,
            "baseline_kind": self._kind(baseline),
            "value_kind": self._kind(current),
            "baseline": baseline,
            "value": current,
        }

    def rollback_to_osnova(self, view: Any) -> dict[str, Any]:
        self._require_view(view)
        baseline = self._snapshot(view["baseline"])
        result = dict(view)
        result["value"] = self._snapshot(baseline)
        result["status"] = "rolled_back"
        result["rollback_reason"] = "explicit_rollback_to_osnova"
        result["completed_steps"] = 0
        return result

    def _guard_failure(
        self,
        prism: Prism,
        baseline: Any,
        step_name: str | None,
        fallback_name: str | None,
        error: Exception,
        fallback_error: Exception | None,
    ) -> dict[str, Any]:
        detail = str(error)
        if fallback_error is not None:
            detail += "; fallback failed: " + str(fallback_error)
        if prism.osnova.on_error == "raise":
            raise PrismExecutionError(
                "guard_step in prism '" + prism.name + "' failed: " + detail
            ) from (fallback_error or error)
        return {
            "kind": "guarded_step",
            "version": 1,
            "prism": prism.name,
            "status": "rolled_back",
            "source": "osnova",
            "step": step_name or "inline",
            "fallback": fallback_name,
            "value": self._snapshot(baseline),
            "baseline": self._snapshot(baseline),
            "error": detail,
            "ledger": [
                {
                    "index": 0,
                    "capability": step_name or "inline",
                    "source": "vtoraya",
                    "status": "failed",
                    "error": detail,
                }
            ],
        }

    def _resolve_step(
        self, step: Any, capabilities: dict[str, Any]
    ) -> tuple[str | None, Any]:
        if isinstance(step, str):
            if step not in capabilities:
                raise PrismContractError("unknown vtoraya capability: " + step)
            return step, capabilities[step]
        self._require_callable(step)
        return None, step

    def _verify_invariants(
        self, osnova: OsnovaAnchor, baseline: Any, candidate: Any
    ) -> None:
        invariants = set(osnova.invariants)
        if "preserve_type" in invariants and self._kind(baseline) != self._kind(candidate):
            raise PrismContractError("osnova preserve_type invariant was violated")
        if "preserve_map_keys" in invariants and isinstance(baseline, dict):
            if not isinstance(candidate, dict) or not set(baseline).issubset(candidate):
                raise PrismContractError("osnova preserve_map_keys invariant was violated")

    def _extract_slice(self, entity: Any, selector: Any) -> tuple[Any, dict[str, Any]]:
        if isinstance(entity, dict):
            if isinstance(selector, (list, tuple)):
                keys = self._string_sequence(selector, "project_slice keys")
            elif isinstance(selector, dict):
                self._reject_unknown(selector, {"keys"}, "project_slice selector")
                keys = self._string_sequence(selector.get("keys"), "project_slice keys")
            else:
                raise PrismContractError("map project_slice selector must be a list of keys")
            if not keys:
                raise PrismContractError("project_slice requires at least one map key")
            if len(keys) != len(set(keys)):
                raise PrismContractError("project_slice keys must not contain duplicates")
            missing = [key for key in keys if key not in entity]
            if missing:
                raise PrismContractError("project_slice map key not found: " + ", ".join(missing))
            selected = {key: self._snapshot(entity[key]) for key in keys}
            return selected, {"keys": list(keys)}

        if isinstance(entity, (list, tuple, str)):
            selector_map = self._mapping(selector, "sequence project_slice selector")
            self._reject_unknown(selector_map, {"start", "stop"}, "project_slice selector")
            total = len(entity)
            if total > self._max_collection_items:
                raise PrismContractError("project_slice source exceeds interpreter collection limit")
            start = selector_map.get("start", 0)
            stop = selector_map.get("stop", total)
            if (
                isinstance(start, bool) or not isinstance(start, int) or
                isinstance(stop, bool) or not isinstance(stop, int)
            ):
                raise PrismContractError("project_slice start and stop must be whole numbers")
            if start < 0 or stop < start or stop > total:
                raise PrismContractError("project_slice range must satisfy 0 <= start <= stop <= size")
            selected = entity[start:stop]
            return self._snapshot(selected), {"start": start, "stop": stop}

        raise PrismContractError(
            "project_slice supports only maps, lists, tuples and text values"
        )

    def _snapshot(self, value: Any) -> Any:
        budget = [self._max_collection_items]
        return self._clone_value(value, set(), 0, budget)

    def _clone_value(
        self, value: Any, active: set[int], depth: int, budget: list[int]
    ) -> Any:
        if depth > MAX_PRISM_DEPTH:
            raise PrismContractError("Prism value nesting limit exceeded")
        budget[0] -= 1
        if budget[0] < 0:
            raise PrismContractError("Prism value item limit exceeded")

        if value is None or isinstance(value, (bool, int)):
            return value
        if isinstance(value, float):
            if not math.isfinite(value):
                raise PrismContractError("Prism values cannot contain non-finite numbers")
            return value
        if isinstance(value, str):
            if len(value) > self._max_text_length:
                raise PrismContractError("Prism text length limit exceeded")
            return value

        if isinstance(value, (list, tuple, dict)):
            identity = id(value)
            if identity in active:
                raise PrismContractError("Prism values cannot contain reference cycles")
            active.add(identity)
            try:
                if isinstance(value, list):
                    return [
                        self._clone_value(item, active, depth + 1, budget)
                        for item in value
                    ]
                if isinstance(value, tuple):
                    return tuple(
                        self._clone_value(item, active, depth + 1, budget)
                        for item in value
                    )
                result: dict[str, Any] = {}
                for key, item in value.items():
                    if not isinstance(key, str):
                        raise PrismContractError("Prism map keys must be text")
                    if len(key) > self._max_text_length:
                        raise PrismContractError("Prism map key length limit exceeded")
                    result[key] = self._clone_value(item, active, depth + 1, budget)
                return result
            finally:
                active.remove(identity)

        raise PrismContractError(
            "Prism values support only null, booleans, finite numbers, text, lists, tuples and text-keyed maps"
        )

    @staticmethod
    def _kind(value: Any) -> str:
        if value is None:
            return "null"
        if isinstance(value, bool):
            return "bool"
        if isinstance(value, int):
            return "int"
        if isinstance(value, float):
            return "float"
        if isinstance(value, str):
            return "text"
        if isinstance(value, list):
            return "list"
        if isinstance(value, tuple):
            return "tuple"
        if isinstance(value, dict):
            return "map"
        return type(value).__name__

    @staticmethod
    def _is_execution_limit(error: Exception) -> bool:
        return getattr(error, "code", None) == "RPR-R0002"

    @staticmethod
    def _mapping(value: Any, label: str, optional: bool = False) -> dict[str, Any]:
        if value is None and optional:
            return {}
        if not isinstance(value, dict):
            raise PrismContractError(label + " must be a map")
        if any(not isinstance(key, str) for key in value):
            raise PrismContractError(label + " keys must be text")
        return value

    @staticmethod
    def _string_sequence(value: Any, label: str) -> tuple[str, ...]:
        if not isinstance(value, (list, tuple)):
            raise PrismContractError(label + " must be a list of text values")
        if any(not isinstance(item, str) or not item for item in value):
            raise PrismContractError(label + " must contain non-empty text values")
        return tuple(value)

    @staticmethod
    def _reject_unknown(value: dict[str, Any], allowed: set[str], label: str) -> None:
        unknown = sorted(set(value) - allowed)
        if unknown:
            raise PrismContractError(label + " contains unknown option(s): " + ", ".join(unknown))

    @staticmethod
    def _valid_identifier(value: Any) -> bool:
        return isinstance(value, str) and len(value) <= 128 and _IDENTIFIER.fullmatch(value) is not None

    @staticmethod
    def _require_prism(value: Any) -> Prism:
        if not isinstance(value, Prism):
            raise PrismContractError("expected a Prism created by prism(...)")
        return value

    @staticmethod
    def _require_view(value: Any, kind: str | None = None) -> None:
        if not isinstance(value, dict) or value.get("version") != 1:
            raise PrismContractError("expected a version 1 Prism result map")
        supported_kinds = {"saturated_view", "projected_slice", "guarded_step"}
        if kind is not None and value.get("kind") != kind:
            raise PrismContractError("expected a " + kind + " result")
        if kind is None and value.get("kind") not in supported_kinds:
            raise PrismContractError("expected a supported Prism result")
        if "baseline" not in value or "value" not in value:
            raise PrismContractError("Prism result is missing its baseline or value")
