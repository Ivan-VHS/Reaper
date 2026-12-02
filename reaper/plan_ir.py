"""Bootstrap validator for the normative reaper.plan-ir/v1 contract.

The JSON Schema and specification define the contract. This module is a
read-only compatibility validator; it does not execute policies or acquire
host capabilities.
"""

from __future__ import annotations

import json
import re
from collections.abc import Mapping
from typing import Any


_EFFECTS = {
    "file.read",
    "file.write",
    "process",
    "clock",
    "network",
    "device.read",
    "device.write",
    "randomness",
}
_NONDETERMINISTIC_EFFECTS = {"process", "clock", "network", "randomness"}
_NODE_KINDS = {
    "source",
    "policy_check",
    "compatibility_check",
    "transform",
    "state_transition",
    "sink",
}
_IDENTIFIER = re.compile(r"^[a-z][a-z0-9._-]{0,63}$")
_CONTRACT_ID = re.compile(r"^[a-z][a-z0-9._-]{0,95}$")
_SEMVER = re.compile(r"^(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)$")


class PlanIRValidationError(ValueError):
    """Stable Plan IR validation failure."""

    def __init__(self, code: str, path: str, message: str) -> None:
        self.code = code
        self.path = path
        super().__init__(f"{code} at {path}: {message}")


def _fail(code: str, path: str, message: str) -> None:
    raise PlanIRValidationError(code, path, message)


def _object(value: Any, path: str, code: str = "RPR-PLAN-0001") -> Mapping[str, Any]:
    if not isinstance(value, Mapping):
        _fail(code, path, "expected object")
    return value


def _only_keys(value: Mapping[str, Any], path: str, allowed: set[str], code: str) -> None:
    """Reject fields outside the exact v1 object shape."""
    unknown = next((key for key in value if key not in allowed), None)
    if unknown is not None:
        _fail(code, f"{path}.{unknown}", "unknown field")

def _string(value: Any, path: str, pattern: re.Pattern[str], code: str) -> str:
    if not isinstance(value, str) or pattern.fullmatch(value) is None:
        _fail(code, path, "invalid identifier")
    return value


def _uint(value: Any, path: str, minimum: int, code: str) -> int:
    if type(value) is not int or value < minimum or value > (2**64 - 1):
        _fail(code, path, "expected bounded unsigned integer")
    return value


def _string_set(value: Any, path: str, allowed: set[str], code: str) -> set[str]:
    if not isinstance(value, list):
        _fail(code, path, "expected array")
    result: set[str] = set()
    for index, item in enumerate(value):
        if not isinstance(item, str) or item not in allowed:
            _fail(code, f"{path}[{index}]", "unknown value")
        if item in result:
            _fail(code, f"{path}[{index}]", "duplicate value")
        result.add(item)
    return result


def canonical_plan_bytes(plan: Mapping[str, Any]) -> bytes:
    """Return the deterministic UTF-8 representation used for golden hashes."""
    return (json.dumps(plan, ensure_ascii=False, sort_keys=True, separators=(",", ":")) + "\n").encode("utf-8")


def validate_plan(plan: Mapping[str, Any]) -> tuple[str, ...]:
    """Validate a Plan IR document and return its deterministic topological order."""
    root = _object(plan, "$")
    _only_keys(root, "$", {"schema", "plan_id", "version", "deterministic", "budgets", "declared_effects", "granted_effects", "compatibility", "nodes"}, "RPR-PLAN-0001")
    if root.get("schema") != "reaper.plan-ir/v1" or type(root.get("version")) is not int or root.get("version") != 1:
        _fail("RPR-PLAN-0001", "$.schema", "unsupported Plan IR schema or version")
    _string(root.get("plan_id"), "$.plan_id", _IDENTIFIER, "RPR-PLAN-0001")
    if root.get("deterministic") is not True:
        _fail("RPR-PLAN-0008", "$.deterministic", "v1 requires deterministic=true")

    budgets = _object(root.get("budgets"), "$.budgets", "RPR-PLAN-0005")
    _only_keys(budgets, "$.budgets", {"max_steps", "max_memory_bytes"}, "RPR-PLAN-0005")
    max_steps = _uint(budgets.get("max_steps"), "$.budgets.max_steps", 1, "RPR-PLAN-0005")
    max_memory = _uint(budgets.get("max_memory_bytes"), "$.budgets.max_memory_bytes", 0, "RPR-PLAN-0005")

    declared = _string_set(root.get("declared_effects"), "$.declared_effects", _EFFECTS, "RPR-PLAN-0004")
    granted = _string_set(root.get("granted_effects"), "$.granted_effects", _EFFECTS, "RPR-PLAN-0004")
    if not declared.issubset(granted):
        _fail("RPR-PLAN-0004", "$.declared_effects", "declared effect is not granted")

    compatibility = _object(root.get("compatibility"), "$.compatibility", "RPR-PLAN-0007")
    _only_keys(compatibility, "$.compatibility", {"requires"}, "RPR-PLAN-0007")
    requirements = compatibility.get("requires")
    if not isinstance(requirements, list):
        _fail("RPR-PLAN-0007", "$.compatibility.requires", "expected array")
    required_versions: dict[str, str] = {}
    for index, requirement_value in enumerate(requirements):
        requirement = _object(requirement_value, f"$.compatibility.requires[{index}]", "RPR-PLAN-0007")
        _only_keys(requirement, f"$.compatibility.requires[{index}]", {"id", "version"}, "RPR-PLAN-0007")
        contract_id = _string(requirement.get("id"), f"$.compatibility.requires[{index}].id", _CONTRACT_ID, "RPR-PLAN-0007")
        version = requirement.get("version")
        if not isinstance(version, str) or _SEMVER.fullmatch(version) is None:
            _fail("RPR-PLAN-0007", f"$.compatibility.requires[{index}].version", "expected SemVer triple")
        if contract_id in required_versions:
            _fail("RPR-PLAN-0007", f"$.compatibility.requires[{index}].id", "duplicate contract requirement")
        required_versions[contract_id] = version

    nodes_value = root.get("nodes")
    if not isinstance(nodes_value, list) or not 1 <= len(nodes_value) <= 256:
        _fail("RPR-PLAN-0002", "$.nodes", "expected 1..256 nodes")

    nodes: dict[str, Mapping[str, Any]] = {}
    dependency_map: dict[str, tuple[str, ...]] = {}
    total_steps = 0
    total_memory = 0

    for index, node_value in enumerate(nodes_value):
        path = f"$.nodes[{index}]"
        node = _object(node_value, path, "RPR-PLAN-0002")
        _only_keys(node, path, {"id", "kind", "depends_on", "effects", "cost", "contract_ref", "accepted_versions", "transition"}, "RPR-PLAN-0002")
        node_id = _string(node.get("id"), f"{path}.id", _IDENTIFIER, "RPR-PLAN-0002")
        if node_id in nodes:
            _fail("RPR-PLAN-0002", f"{path}.id", "duplicate node identifier")
        kind = node.get("kind")
        if not isinstance(kind, str) or kind not in _NODE_KINDS:
            _fail("RPR-PLAN-0002", f"{path}.kind", "unknown node kind")
        deps_value = node.get("depends_on")
        if not isinstance(deps_value, list) or any(not isinstance(dep, str) for dep in deps_value):
            _fail("RPR-PLAN-0003", f"{path}.depends_on", "expected identifier array")
        deps = tuple(deps_value)
        if len(deps) != len(set(deps)) or node_id in deps:
            _fail("RPR-PLAN-0003", f"{path}.depends_on", "duplicate or self dependency")

        effects = _string_set(node.get("effects"), f"{path}.effects", _EFFECTS, "RPR-PLAN-0004")
        if not effects.issubset(declared):
            _fail("RPR-PLAN-0004", f"{path}.effects", "node effect was not declared by the plan")
        if root["deterministic"] and effects.intersection(_NONDETERMINISTIC_EFFECTS):
            _fail("RPR-PLAN-0008", f"{path}.effects", "effect is not allowed in deterministic v1")

        cost = _object(node.get("cost"), f"{path}.cost", "RPR-PLAN-0005")
        _only_keys(cost, f"{path}.cost", {"steps", "memory_bytes"}, "RPR-PLAN-0005")
        steps = _uint(cost.get("steps"), f"{path}.cost.steps", 0, "RPR-PLAN-0005")
        memory = _uint(cost.get("memory_bytes"), f"{path}.cost.memory_bytes", 0, "RPR-PLAN-0005")
        total_steps += steps
        total_memory += memory
        if total_steps > 2**64 - 1 or total_memory > 2**64 - 1:
            _fail("RPR-PLAN-0005", path, "budget sum overflow")

        if kind == "state_transition":
            transition = _object(node.get("transition"), f"{path}.transition", "RPR-PLAN-0006")
            _only_keys(transition, f"{path}.transition", {"from", "to", "guard"}, "RPR-PLAN-0006")
            old_state = transition.get("from")
            new_state = transition.get("to")
            guard = transition.get("guard")
            if not isinstance(old_state, str) or not old_state or len(old_state) > 64:
                _fail("RPR-PLAN-0006", f"{path}.transition.from", "invalid source state")
            if not isinstance(new_state, str) or not new_state or len(new_state) > 64 or old_state == new_state:
                _fail("RPR-PLAN-0006", f"{path}.transition.to", "invalid target state")
            _string(guard, f"{path}.transition.guard", _CONTRACT_ID, "RPR-PLAN-0006")
        elif "transition" in node:
            _fail("RPR-PLAN-0006", f"{path}.transition", "only state_transition nodes may carry transitions")

        if kind == "compatibility_check":
            contract_ref = _string(node.get("contract_ref"), f"{path}.contract_ref", _CONTRACT_ID, "RPR-PLAN-0007")
            accepted = node.get("accepted_versions")
            if not isinstance(accepted, list) or not accepted:
                _fail("RPR-PLAN-0007", f"{path}.accepted_versions", "expected non-empty version array")
            if contract_ref not in required_versions:
                _fail("RPR-PLAN-0007", f"{path}.contract_ref", "contract is not declared in compatibility.requires")
            for version_index, accepted_version in enumerate(accepted):
                if not isinstance(accepted_version, str) or _SEMVER.fullmatch(accepted_version) is None:
                    _fail("RPR-PLAN-0007", f"{path}.accepted_versions[{version_index}]", "expected SemVer triple")
            if len(accepted) != len(set(accepted)):
                _fail("RPR-PLAN-0007", f"{path}.accepted_versions", "duplicate accepted version")
            if required_versions[contract_ref] not in accepted:
                _fail("RPR-PLAN-0007", f"{path}.accepted_versions", "required version is not accepted")

        nodes[node_id] = node
        dependency_map[node_id] = deps

    if total_steps > max_steps or total_memory > max_memory:
        _fail("RPR-PLAN-0005", "$.budgets", "declared node costs exceed plan budget")

    for node_id, deps in dependency_map.items():
        for dependency in deps:
            if dependency not in nodes:
                _fail("RPR-PLAN-0003", f"$.nodes.{node_id}.depends_on", f"unknown dependency: {dependency}")

    # Kahn's algorithm with a lexical ready queue makes the reported order stable.
    pending = {node_id: len(deps) for node_id, deps in dependency_map.items()}
    dependents: dict[str, list[str]] = {node_id: [] for node_id in nodes}
    for node_id, deps in dependency_map.items():
        for dependency in deps:
            dependents[dependency].append(node_id)
    ready = sorted(node_id for node_id, count in pending.items() if count == 0)
    order: list[str] = []
    while ready:
        current = ready.pop(0)
        order.append(current)
        for dependent in sorted(dependents[current]):
            pending[dependent] -= 1
            if pending[dependent] == 0:
                ready.append(dependent)
                ready.sort()
    if len(order) != len(nodes):
        _fail("RPR-PLAN-0003", "$.nodes", "dependency cycle detected")
    return tuple(order)
