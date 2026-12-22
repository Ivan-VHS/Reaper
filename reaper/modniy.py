"""Validation primitives for the Modniy local service fabric.

This module validates contracts only. It does not open transports, start peer
processes, grant capabilities, access repositories or invoke domain operations.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Any

REGISTRY_SCHEMA = "ivan-vhs.modniy.registry/v1"
MESSAGE_SCHEMA = "ivan-vhs.modniy.message/v1"
MAX_MESSAGE_BYTES = 1_048_576
MAX_REGISTRY_BYTES = 4 * 1024 * 1024
_ALLOWED_TRANSPORTS = {"stdio", "unix-domain-socket", "windows-named-pipe"}
_ALLOWED_EFFECTS = {
    "filesystem.read",
    "filesystem.write",
    "process.spawn",
    "network.connect",
    "device.read",
    "device.write",
    "package.install",
}
_ALLOWED_MATURITY = {"planned", "specified_only", "implemented", "verified"}
_ID = re.compile(r"^[a-z][a-z0-9]*(?:[.-][a-z0-9]+)*$")
_CONTRACT = re.compile(r"^org\.ivanvhs\.modniy\.[a-z0-9.-]+/[0-9]+\.[0-9]+$")
_SHA = re.compile(r"^(?:[0-9a-f]{40}|[0-9a-f]{64})$")
_SHA256 = re.compile(r"^[0-9a-f]{64}$")
_REPOSITORY = re.compile(r"^Ivan-VHS/[A-Za-z0-9_.-]+$")

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_REGISTRY = ROOT / "platform" / "modniy" / "registry.v1.json"


class ModniyValidationError(ValueError):
    """Raised when a Modniy registry or message violates its v1 contract."""


def _require(condition: bool, message: str) -> None:
    if not condition:
        raise ModniyValidationError(message)


def _is_int(value: Any) -> bool:
    return isinstance(value, int) and not isinstance(value, bool)


def _load_json(path: Path) -> Any:
    try:
        if path.is_symlink() or not path.is_file():
            raise ValueError("registry must be a regular non-symlink file")
        raw = path.read_bytes()
        if len(raw) > MAX_REGISTRY_BYTES:
            raise ValueError(f"registry exceeds {MAX_REGISTRY_BYTES} bytes")
        return json.loads(raw.decode("utf-8"), object_pairs_hook=_unique_object, parse_constant=_reject_constant)
    except (OSError, UnicodeError, json.JSONDecodeError, ValueError) as error:
        raise ModniyValidationError(f"cannot load JSON from {path}: {error}") from error


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def _reject_constant(value: str) -> None:
    raise ValueError(f"non-finite JSON constant is not permitted: {value}")


def load_registry(path: str | Path = DEFAULT_REGISTRY) -> dict[str, Any]:
    value = _load_json(Path(path))
    _require(isinstance(value, dict), "registry root must be an object")
    validate_registry(value)
    return value


def validate_registry(registry: dict[str, Any]) -> None:
    """Validate the full registry, including provider uniqueness and dependency cycles."""
    _require(isinstance(registry, dict), "registry root must be an object")
    required_root = {"schema", "version", "coordinator", "repositories", "policy", "limits", "modules"}
    _require(set(registry) == required_root, "registry contains missing or unknown top-level fields")
    _require(registry["schema"] == REGISTRY_SCHEMA, f"unsupported registry schema: {registry['schema']!r}")
    _require(registry["version"] == "1.0.0", "unsupported Modniy registry version")

    coordinator = registry["coordinator"]
    _require(isinstance(coordinator, dict), "coordinator must be an object")
    _require(coordinator == {
        "project": "Reaper",
        "repository": "Ivan-VHS/Reaper",
        "role": "shared-contract-and-policy-coordinator",
    }, "Reaper must remain the shared-contract and policy coordinator")

    repositories = registry["repositories"]
    _require(isinstance(repositories, list) and repositories, "repositories must be a non-empty array")
    _require(all(isinstance(item, str) and _REPOSITORY.fullmatch(item) for item in repositories), "invalid repository identifier")
    _require(len(repositories) == len(set(repositories)), "duplicate repository identifier")
    allowed_repositories = {
        "Ivan-VHS/DAK", "Ivan-VHS/Reaper", "Ivan-VHS/Pytyliki", "Ivan-VHS/VentuSample",
        "Ivan-VHS/OPlague", "Ivan-VHS/Kaskad", "Ivan-VHS/Ynifed", "Ivan-VHS/MEMENTO",
        "Ivan-VHS/SAM", "Ivan-VHS/Kungen",
    }
    _require(set(repositories) == allowed_repositories, "Modniy repository inventory differs from the approved ten-repository portfolio")

    policy = registry["policy"]
    _require(isinstance(policy, dict), "policy must be an object")
    expected_policy = {
        "local_only": True,
        "remote_transport": False,
        "automatic_start": False,
        "dynamic_code_loading": False,
        "unknown_contracts": "reject",
        "default_effects": [],
        "explicit_host_grants_required": True,
        "durable_delivery_guaranteed": False,
        "hidden_telemetry": False,
    }
    _require(policy == expected_policy, "unsafe or unsupported Modniy security policy")

    global_limits = registry["limits"]
    _require(isinstance(global_limits, dict), "global limits must be an object")
    _require(set(global_limits) == {"max_message_bytes", "max_queue_capacity", "max_inflight"}, "unknown global limit")
    _check_int_range(global_limits["max_message_bytes"], 1, MAX_MESSAGE_BYTES, "max_message_bytes")
    _check_int_range(global_limits["max_queue_capacity"], 1, 4096, "max_queue_capacity")
    _check_int_range(global_limits["max_inflight"], 1, 256, "max_inflight")

    modules = registry["modules"]
    _require(isinstance(modules, list) and modules, "modules must be a non-empty array")
    allowed_fields = {
        "id", "repository", "role", "maturity", "provides", "requires", "transports",
        "effects", "enabled_by_default", "approval_required", "limits", "evidence", "summary",
    }
    modules_by_id: dict[str, dict[str, Any]] = {}
    provider_by_contract: dict[str, str] = {}

    for module in modules:
        _require(isinstance(module, dict), "every module descriptor must be an object")
        _require(set(module) == allowed_fields, f"module fields mismatch for {module.get('id', '<unknown>')}")
        module_id = module["id"]
        _require(isinstance(module_id, str) and _ID.fullmatch(module_id), f"invalid module id: {module_id!r}")
        _require(module_id not in modules_by_id, f"duplicate module id: {module_id}")
        modules_by_id[module_id] = module

        repository = module["repository"]
        _require(isinstance(repository, str) and repository in allowed_repositories, f"{module_id}: unknown repository owner")
        _require(isinstance(module["role"], str) and 1 <= len(module["role"]) <= 64, f"{module_id}: invalid role")
        _require(module["maturity"] in _ALLOWED_MATURITY, f"{module_id}: invalid maturity")
        _require(module["enabled_by_default"] is False, f"{module_id}: services must remain disabled by default")
        _require(isinstance(module["approval_required"], bool), f"{module_id}: approval_required must be boolean")

        for field in ("provides", "requires"):
            values = module[field]
            _require(isinstance(values, list), f"{module_id}: {field} must be an array")
            _require(all(isinstance(value, str) and _CONTRACT.fullmatch(value) for value in values), f"{module_id}: invalid contract in {field}")
            _require(len(values) == len(set(values)), f"{module_id}: duplicate contract in {field}")
        for contract in module["provides"]:
            _require(contract not in provider_by_contract, f"contract has multiple owners: {contract}")
            provider_by_contract[contract] = module_id

        transports = module["transports"]
        _require(isinstance(transports, list) and transports, f"{module_id}: at least one transport is required")
        _require(all(item in _ALLOWED_TRANSPORTS for item in transports), f"{module_id}: unsupported or remote transport")
        _require(len(transports) == len(set(transports)), f"{module_id}: duplicate transport")

        effects = module["effects"]
        _require(isinstance(effects, list), f"{module_id}: effects must be an array")
        _require(all(item in _ALLOWED_EFFECTS for item in effects), f"{module_id}: unknown host effect")
        _require(len(effects) == len(set(effects)), f"{module_id}: duplicate host effect")
        if effects:
            _require(module["approval_required"] is True, f"{module_id}: host effects require explicit approval")

        limits = module["limits"]
        _require(isinstance(limits, dict), f"{module_id}: limits must be an object")
        _require(set(limits) == {"max_message_bytes", "queue_capacity", "max_inflight"}, f"{module_id}: unknown limit")
        _check_int_range(limits["max_message_bytes"], 1, global_limits["max_message_bytes"], f"{module_id}.max_message_bytes")
        _check_int_range(limits["queue_capacity"], 1, global_limits["max_queue_capacity"], f"{module_id}.queue_capacity")
        _check_int_range(limits["max_inflight"], 1, global_limits["max_inflight"], f"{module_id}.max_inflight")
        _validate_evidence(module)

    for module in modules:
        for contract in module["requires"]:
            _require(contract in provider_by_contract, f"{module['id']}: unresolved required contract {contract}")
            _require(provider_by_contract[contract] != module["id"], f"{module['id']}: module cannot require its own contract")

    _validate_dependency_graph(modules_by_id, provider_by_contract)


def _check_int_range(value: Any, minimum: int, maximum: int, name: str) -> None:
    _require(_is_int(value) and minimum <= value <= maximum, f"{name} must be an integer in [{minimum}, {maximum}]")


def _validate_evidence(module: dict[str, Any]) -> None:
    evidence = module["evidence"]
    maturity = module["maturity"]
    if maturity in {"planned", "specified_only"}:
        _require(evidence is None, f"{module['id']}: planned/specification-only modules cannot claim implementation evidence")
        return

    _require(isinstance(evidence, dict), f"{module['id']}: implementation maturity requires evidence")
    required = {"source_path", "test_path", "checks", "source_commit", "artifact_sha256"}
    _require(set(evidence) == required, f"{module['id']}: evidence fields mismatch")
    _require(isinstance(evidence["source_path"], str) and evidence["source_path"], f"{module['id']}: source_path is required")
    _require(isinstance(evidence["test_path"], str) and evidence["test_path"], f"{module['id']}: test_path is required")
    checks = evidence["checks"]
    _require(isinstance(checks, list) and checks and all(isinstance(item, str) and item for item in checks), f"{module['id']}: executed check identifiers are required")
    if maturity == "verified":
        _require(isinstance(evidence["source_commit"], str) and _SHA.fullmatch(evidence["source_commit"]), f"{module['id']}: verified maturity requires an immutable source commit")
        _require(isinstance(evidence["artifact_sha256"], str) and _SHA256.fullmatch(evidence["artifact_sha256"]), f"{module['id']}: verified maturity requires an artifact digest")


def _validate_dependency_graph(
    modules_by_id: dict[str, dict[str, Any]],
    provider_by_contract: dict[str, str],
) -> None:
    graph: dict[str, set[str]] = {module_id: set() for module_id in modules_by_id}
    for module_id, module in modules_by_id.items():
        for contract in module["requires"]:
            graph[module_id].add(provider_by_contract[contract])

    visiting: set[str] = set()
    visited: set[str] = set()

    def visit(module_id: str) -> None:
        _require(module_id not in visiting, f"service dependency cycle detected at {module_id}")
        if module_id in visited:
            return
        visiting.add(module_id)
        for dependency in graph[module_id]:
            visit(dependency)
        visiting.remove(module_id)
        visited.add(module_id)

    for module_id in graph:
        visit(module_id)


def validate_message(message: dict[str, Any], *, max_bytes: int = MAX_MESSAGE_BYTES) -> None:
    """Validate one JSON message envelope without dispatching it."""
    _require(isinstance(message, dict), "message must be an object")
    allowed = {
        "schema", "message_id", "kind", "source", "target", "contract",
        "correlation_id", "trace_id", "created_ms", "deadline_ms", "payload",
    }
    required = {"schema", "message_id", "kind", "source", "target", "contract", "created_ms", "payload"}
    _require(required.issubset(message), "message is missing required fields")
    _require(set(message).issubset(allowed), "message contains unknown fields")
    _require(message["schema"] == MESSAGE_SCHEMA, "unsupported message schema")
    _require(isinstance(message["message_id"], str) and 1 <= len(message["message_id"]) <= 128, "invalid message_id")
    _require(bool(re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._:-]*", message["message_id"])), "invalid message_id")
    _require(message["kind"] in {"request", "response", "event", "progress", "cancel"}, "unsupported message kind")
    _require(isinstance(message["source"], str) and _ID.fullmatch(message["source"]), "invalid source service id")
    _require(isinstance(message["target"], str) and _ID.fullmatch(message["target"]), "invalid target service id")
    _require(isinstance(message["contract"], str) and _CONTRACT.fullmatch(message["contract"]), "invalid contract id")
    _require(_is_int(message["created_ms"]) and message["created_ms"] >= 0, "created_ms must be a non-negative integer")
    if "deadline_ms" in message:
        _require(_is_int(message["deadline_ms"]) and message["deadline_ms"] >= message["created_ms"], "deadline_ms must be an integer not earlier than created_ms")
    if message["kind"] in {"response", "progress", "cancel"}:
        _require("correlation_id" in message, f"{message['kind']} message requires correlation_id")
    for field in ("correlation_id", "trace_id"):
        if field in message:
            value = message[field]
            _require(isinstance(value, str) and 1 <= len(value) <= 128, f"invalid {field}")
            _require(bool(re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._:-]*", value)), f"invalid {field}")
    _require(isinstance(message["payload"], dict), "payload must be a JSON object")
    _require(len(message["payload"]) <= 128, "payload contains too many top-level properties")

    try:
        encoded = json.dumps(message, ensure_ascii=False, separators=(",", ":"), allow_nan=False).encode("utf-8")
    except (TypeError, ValueError, UnicodeError) as error:
        raise ModniyValidationError(f"message is not valid bounded JSON: {error}") from error
    _require(_is_int(max_bytes) and max_bytes > 0, "max_bytes must be a positive integer")
    _require(len(encoded) <= max_bytes, f"message exceeds the {max_bytes}-byte limit")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Validate the Modniy local service registry.")
    parser.add_argument("command", choices=["validate"], help="read-only validation command")
    parser.add_argument("--registry", type=Path, default=DEFAULT_REGISTRY, help="path to registry.v1.json")
    args = parser.parse_args(argv)
    try:
        registry = load_registry(args.registry)
    except ModniyValidationError as error:
        print(f"Modniy validation failed: {error}", file=sys.stderr)
        return 2

    module_count = len(registry["modules"])
    contract_count = sum(len(module["provides"]) for module in registry["modules"])
    print(f"Modniy registry valid: {module_count} modules, {contract_count} provided contracts.")
    print("Validation only; no peer process was started and no capability was granted.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
