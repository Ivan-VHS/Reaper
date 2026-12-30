"""Hyter: deterministic Reaper-native framework planning and lock management.

The semantic planner lives in hyter_core.rpr and executes through Reaper's
reference interpreter. This module owns bounded host I/O, canonical digests,
artifact publication and explicit snapshots; it never executes imported
framework code or performs framework runtime side effects.
"""
from __future__ import annotations

import argparse
from collections import deque
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import struct
import sys
import tempfile
from typing import Any

HYTER_VERSION = "1.0.0"
PROJECT_SCHEMA = "reaper.hyter.project.v1"
REQUEST_SCHEMA = "reaper.hyter.request.v1"
STATE_SCHEMA = "reaper.hyter.state.v1"
LOCK_VERSION = 1
PLAN_MAGIC = b"HYTERWF1"
PLAN_HEADER = struct.Struct("<IQ")
MAX_MANIFEST_BYTES = 16 * 1024 * 1024
MAX_PLAN_BYTES = 64 * 1024 * 1024
MAX_PLANNER_STEPS = 25_000_000
MAX_FRAMEWORKS = 64
MAX_NODES = 65_536
MAX_BRIDGES = 262_144
MAX_TEXT = 4096
_SEMVER = re.compile(r"^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(?:[-+][0-9A-Za-z.-]+)?$")
_IDENTIFIER = re.compile(r"^[A-Za-z][A-Za-z0-9_.-]{0,127}$")
_HEX_DIGEST = re.compile(r"^[0-9a-f]{64}$")
_ALLOWED_BRIDGES = {
    "sync_barrier", "state", "event", "before", "after",
    "io_barrier", "dependency", "tap", "telemetry",
}


class HyterError(ValueError):
    """A manifest, plan, lock or snapshot violates the Hyter contract."""


def _canonical_json(value: Any) -> bytes:
    try:
        return json.dumps(
            value, ensure_ascii=False, sort_keys=True,
            separators=(",", ":"), allow_nan=False,
        ).encode("utf-8")
    except (TypeError, ValueError, OverflowError) as error:
        raise HyterError(f"value is not canonical JSON: {error}") from error


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise HyterError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def _read_json(path: Path, *, limit: int = MAX_MANIFEST_BYTES) -> dict[str, Any]:
    try:
        raw = path.read_bytes()
    except OSError as error:
        raise HyterError(f"cannot read {path}: {error}") from error
    if len(raw) > limit:
        raise HyterError(f"{path} exceeds the {limit}-byte input limit")
    try:
        value = json.loads(
            raw.decode("utf-8"),
            object_pairs_hook=_unique_object,
            parse_constant=lambda token: (_ for _ in ()).throw(
                HyterError(f"non-finite JSON number is forbidden: {token}")
            ),
        )
    except (UnicodeError, json.JSONDecodeError) as error:
        raise HyterError(f"{path} is not valid UTF-8 JSON: {error}") from error
    if not isinstance(value, dict):
        raise HyterError(f"{path} must contain a JSON object")
    return value


def _require_keys(value: dict[str, Any], allowed: set[str], label: str) -> None:
    unknown = sorted(set(value) - allowed)
    if unknown:
        raise HyterError(f"{label} contains unsupported field(s): {', '.join(unknown)}")


def _require_text(value: Any, label: str, *, pattern: re.Pattern[str] | None = None) -> str:
    if not isinstance(value, str) or not value or len(value) > MAX_TEXT:
        raise HyterError(f"{label} must be non-empty text of at most {MAX_TEXT} characters")
    if pattern is not None and pattern.fullmatch(value) is None:
        raise HyterError(f"{label} has an invalid format: {value!r}")
    if any(ord(character) < 32 for character in value):
        raise HyterError(f"{label} contains a control character")
    return value


def _require_bool(value: Any, label: str, default: bool = False) -> bool:
    if value is None:
        return default
    if type(value) is not bool:
        raise HyterError(f"{label} must be boolean")
    return value


def _require_int(value: Any, label: str, minimum: int, maximum: int, default: int | None = None) -> int:
    if value is None and default is not None:
        value = default
    if type(value) is not int or not minimum <= value <= maximum:
        raise HyterError(f"{label} must be an integer in {minimum}..{maximum}")
    return value


def _string_list(value: Any, label: str, *, max_items: int = 256) -> list[str]:
    if value is None:
        return []
    if not isinstance(value, list) or len(value) > max_items:
        raise HyterError(f"{label} must be a list with at most {max_items} entries")
    items = [_require_text(item, f"{label}[{index}]") for index, item in enumerate(value)]
    if len(set(items)) != len(items):
        raise HyterError(f"{label} must not contain duplicate entries")
    return items


def _sha256_file(path: Path, *, limit: int) -> str:
    digest = hashlib.sha256()
    total = 0
    try:
        with path.open("rb") as stream:
            while True:
                block = stream.read(1024 * 1024)
                if not block:
                    break
                total += len(block)
                if total > limit:
                    raise HyterError(f"{path} exceeds the {limit}-byte digest input limit")
                digest.update(block)
    except OSError as error:
        raise HyterError(f"cannot hash {path}: {error}") from error
    return digest.hexdigest()


def _safe_manifest_path(root: Path, raw_path: Any) -> Path:
    relative = _require_text(raw_path, "framework.manifest_path")
    candidate = PurePosixPath(relative.replace("\\", "/"))
    if candidate.is_absolute() or ".." in candidate.parts or not candidate.parts:
        raise HyterError(f"unsafe framework manifest path: {relative!r}")
    target = root.joinpath(*candidate.parts)
    if target.is_symlink():
        raise HyterError(f"symlink framework manifests are not accepted: {relative}")
    try:
        resolved = target.resolve(strict=True)
        resolved.relative_to(root.resolve())
    except (OSError, ValueError) as error:
        raise HyterError(f"framework manifest escapes the project or does not exist: {relative}") from error
    if not resolved.is_file():
        raise HyterError(f"framework manifest is not a regular file: {relative}")
    return resolved


def _version_major(version: str) -> int:
    match = _SEMVER.fullmatch(version)
    if match is None:
        raise HyterError(f"version is not semantic version text: {version!r}")
    return int(match.group(1))


def _validate_dag(nodes: list[dict[str, Any]], bridges: list[dict[str, Any]]) -> None:
    adjacency: list[list[int]] = [[] for _ in nodes]
    indegree = [0] * len(nodes)
    for bridge in bridges:
        source = bridge["from_index"]
        target = bridge["to_index"]
        adjacency[source].append(target)
        indegree[target] += 1

    ready = deque(index for index, degree in enumerate(indegree) if degree == 0)
    visited = 0
    while ready:
        current = ready.popleft()
        visited += 1
        for target in adjacency[current]:
            indegree[target] -= 1
            if indegree[target] == 0:
                ready.append(target)
    if visited != len(nodes):
        raise HyterError("framework bridge graph contains a cycle; Hyter requires a DAG")


def _normalize_manifest(path: Path) -> tuple[dict[str, Any], str]:
    manifest = _read_json(path)
    _require_keys(manifest, {"schema", "version", "frameworks", "bridges", "pruning"}, "project manifest")
    if manifest.get("schema") != PROJECT_SCHEMA or type(manifest.get("version")) is not int or manifest.get("version") != 1:
        raise HyterError(f"expected schema {PROJECT_SCHEMA} version 1")

    root = path.resolve().parent
    raw_frameworks = manifest.get("frameworks")
    raw_bridges = manifest.get("bridges", [])
    raw_pruning = manifest.get("pruning", {})
    if not isinstance(raw_frameworks, list) or not 1 <= len(raw_frameworks) <= MAX_FRAMEWORKS:
        raise HyterError(f"frameworks must contain 1..{MAX_FRAMEWORKS} entries")
    if not isinstance(raw_bridges, list) or len(raw_bridges) > MAX_BRIDGES:
        raise HyterError(f"bridges must contain at most {MAX_BRIDGES} entries")
    if not isinstance(raw_pruning, dict):
        raise HyterError("pruning must be an object")
    _require_keys(raw_pruning, {"max_tensor_steps", "forbidden_domain_pairs"}, "pruning")

    frameworks: list[dict[str, Any]] = []
    nodes: list[dict[str, Any]] = []
    framework_ids: set[str] = set()
    node_keys: set[str] = set()
    total_nodes = 0

    for framework_index, source in enumerate(raw_frameworks):
        if not isinstance(source, dict):
            raise HyterError(f"frameworks[{framework_index}] must be an object")
        _require_keys(source, {"id", "version", "namespace", "role", "manifest_path", "nodes"}, f"frameworks[{framework_index}]")
        framework_id = _require_text(source.get("id"), f"frameworks[{framework_index}].id", pattern=_IDENTIFIER)
        version = _require_text(source.get("version"), f"frameworks[{framework_index}].version")
        _version_major(version)
        namespace = _require_text(source.get("namespace"), f"frameworks[{framework_index}].namespace", pattern=_IDENTIFIER)
        role = _require_text(source.get("role", "component"), f"frameworks[{framework_index}].role")
        if framework_id in framework_ids:
            raise HyterError(f"duplicate framework id: {framework_id}")
        framework_ids.add(framework_id)

        raw_nodes = source.get("nodes")
        if not isinstance(raw_nodes, list) or not raw_nodes:
            raise HyterError(f"framework {framework_id} must declare at least one node")
        total_nodes += len(raw_nodes)
        if total_nodes > MAX_NODES:
            raise HyterError(f"project exceeds the {MAX_NODES}-node limit")

        framework_nodes: list[dict[str, Any]] = []
        for node_index, raw_node in enumerate(raw_nodes):
            if not isinstance(raw_node, dict):
                raise HyterError(f"{framework_id}.nodes[{node_index}] must be an object")
            _require_keys(
                raw_node,
                {"id", "phase", "tier", "bridge_weight", "domains", "effects",
                 "mandatory", "root", "read_only", "side_effect_free", "kind", "digest"},
                f"{framework_id}.nodes[{node_index}]",
            )
            node_id = _require_text(raw_node.get("id"), f"{framework_id}.nodes[{node_index}].id", pattern=_IDENTIFIER)
            key = f"{namespace}::{node_id}"
            if key in node_keys:
                raise HyterError(f"duplicate canonical node key: {key}")
            node_keys.add(key)
            phase = _require_text(raw_node.get("phase"), f"{key}.phase", pattern=_IDENTIFIER)
            tier = _require_int(raw_node.get("tier", 0), f"{key}.tier", 0, 1_000_000)
            bridge_weight = _require_int(raw_node.get("bridge_weight", 0), f"{key}.bridge_weight", 0, 1_000_000)
            domains = _string_list(raw_node.get("domains"), f"{key}.domains")
            effects = _string_list(raw_node.get("effects"), f"{key}.effects")
            mandatory = _require_bool(raw_node.get("mandatory"), f"{key}.mandatory")
            is_root = _require_bool(raw_node.get("root"), f"{key}.root")
            read_only = _require_bool(raw_node.get("read_only"), f"{key}.read_only")
            side_effect_free = _require_bool(raw_node.get("side_effect_free"), f"{key}.side_effect_free")
            kind = raw_node.get("kind", "normal")
            if _require_text(kind, f"{key}.kind") not in {"normal", "barrier"}:
                raise HyterError(f"{key}.kind must be normal or barrier")
            digest = raw_node.get("digest")
            if digest is None:
                digest_material = {item_key: item_value for item_key, item_value in raw_node.items() if item_key != "digest"}
                digest = hashlib.sha256(_canonical_json(digest_material)).hexdigest()
            if not isinstance(digest, str) or _HEX_DIGEST.fullmatch(digest) is None:
                raise HyterError(f"{key}.digest must be a lowercase SHA-256 hex digest")

            node = {
                "key": key, "framework_id": framework_id, "namespace": namespace,
                "id": node_id, "phase": phase, "tier": tier,
                "bridge_weight": bridge_weight, "domains": domains, "effects": effects,
                "mandatory": mandatory, "root": is_root, "read_only": read_only,
                "side_effect_free": side_effect_free, "kind": kind, "digest": digest,
            }
            nodes.append(node)
            framework_nodes.append(node)

        framework_nodes.sort(key=lambda item: (
            item["phase"], item["tier"], item["bridge_weight"],
            item["namespace"], item["id"],
        ))
        framework_record: dict[str, Any] = {
            "id": framework_id, "version": version, "namespace": namespace,
            "role": role, "node_count": len(framework_nodes), "nodes": framework_nodes,
        }
        manifest_path = source.get("manifest_path")
        if manifest_path is not None:
            manifest_file = _safe_manifest_path(root, manifest_path)
            framework_record["manifest_path"] = str(PurePosixPath(str(manifest_path).replace("\\", "/")))
            framework_record["manifest_sha256"] = hashlib.sha256(manifest_file.read_bytes()).hexdigest()
        else:
            framework_record["manifest_sha256"] = hashlib.sha256(
                _canonical_json({key: value for key, value in framework_record.items() if key != "manifest_sha256"})
            ).hexdigest()
        frameworks.append(framework_record)

    frameworks.sort(key=lambda item: item["id"])
    nodes.sort(key=lambda item: (
        item["phase"], item["tier"], item["bridge_weight"], item["namespace"], item["id"]
    ))
    node_indexes = {node["key"]: index for index, node in enumerate(nodes)}

    bridges: list[dict[str, Any]] = []
    seen_bridges: set[tuple[str, str, str]] = set()
    for bridge_index, raw_bridge in enumerate(raw_bridges):
        if not isinstance(raw_bridge, dict):
            raise HyterError(f"bridges[{bridge_index}] must be an object")
        _require_keys(raw_bridge, {"from", "to", "kind", "timeout_ms"}, f"bridges[{bridge_index}]")
        source_key = _require_text(raw_bridge.get("from"), f"bridges[{bridge_index}].from")
        target_key = _require_text(raw_bridge.get("to"), f"bridges[{bridge_index}].to")
        kind = _require_text(raw_bridge.get("kind"), f"bridges[{bridge_index}].kind")
        if source_key not in node_indexes or target_key not in node_indexes:
            raise HyterError(f"bridge references an unknown node: {source_key} -> {target_key}")
        if source_key == target_key:
            raise HyterError(f"self-bridges are forbidden: {source_key}")
        if kind not in _ALLOWED_BRIDGES:
            raise HyterError(f"unsupported bridge kind: {kind}")
        timeout_ms = _require_int(raw_bridge.get("timeout_ms", 0), f"bridges[{bridge_index}].timeout_ms", 0, 600_000)
        identity = (source_key, target_key, kind)
        if identity in seen_bridges:
            raise HyterError(f"duplicate bridge: {source_key} -> {target_key} ({kind})")
        seen_bridges.add(identity)
        bridges.append({
            "from": source_key, "to": target_key, "kind": kind,
            "timeout_ms": timeout_ms,
            "from_index": node_indexes[source_key], "to_index": node_indexes[target_key],
        })
    bridges.sort(key=lambda item: (item["from"], item["to"], item["kind"], item["timeout_ms"]))
    _validate_dag(nodes, bridges)

    forbidden_pairs = raw_pruning.get("forbidden_domain_pairs", [])
    if not isinstance(forbidden_pairs, list) or len(forbidden_pairs) > 256:
        raise HyterError("pruning.forbidden_domain_pairs must be a bounded list")
    normalized_pairs: list[list[str]] = []
    for pair_index, pair in enumerate(forbidden_pairs):
        if not isinstance(pair, list) or len(pair) != 2:
            raise HyterError(f"forbidden_domain_pairs[{pair_index}] must contain exactly two domain names")
        first = _require_text(pair[0], f"forbidden_domain_pairs[{pair_index}][0]")
        second = _require_text(pair[1], f"forbidden_domain_pairs[{pair_index}][1]")
        if first == second:
            raise HyterError("a forbidden domain pair must name two distinct domains")
        normalized_pairs.append(sorted([first, second]))
    normalized_pairs.sort()
    max_steps = _require_int(
        raw_pruning.get("max_tensor_steps", 4096),
        "pruning.max_tensor_steps", 1, MAX_NODES,
    )
    pruning = {
        "max_tensor_steps": max_steps,
        "forbidden_domain_pairs": normalized_pairs,
        "policy": "ccp_l0_l4_v1",
    }
    normalized_frameworks = [
        {key: value for key, value in item.items() if key != "nodes"}
        for item in frameworks
    ]
    normalized = {
        "schema": PROJECT_SCHEMA, "version": 1,
        "frameworks": normalized_frameworks, "nodes": nodes,
        "bridges": [
            {key: value for key, value in item.items() if not key.endswith("_index")}
            for item in bridges
        ],
        "pruning": pruning,
    }
    fingerprint = hashlib.sha256(_canonical_json(normalized)).hexdigest()
    request = {
        "schema": REQUEST_SCHEMA, "framework_count": len(frameworks),
        "nodes": nodes,
        "bridges": [
            {"from": bridge["from"], "to": bridge["to"], "kind": bridge["kind"]}
            for bridge in bridges
        ],
        "pruning": pruning,
    }
    return {
        "frameworks": frameworks, "nodes": nodes, "bridges": bridges,
        "pruning": pruning, "request": request, "normalized_manifest": normalized,
    }, fingerprint


def _run_reaper_planner(request: dict[str, Any]) -> dict[str, Any]:
    from .runtime import Interpreter

    source_module = Path(__file__).with_name("hyter_core.rpr")
    if not source_module.is_file():
        raise HyterError(f"packaged Hyter Reaper core is missing: {source_module}")
    source = (
        f"import {json.dumps(source_module.as_posix(), ensure_ascii=False)} as hyter\n"
        f"make request := json_decode({json.dumps(_canonical_json(request).decode('utf-8'), ensure_ascii=False)})\n"
        'emit json_encode(hyter["hyter_solve"](request))\n'
    )
    output: list[str] = []
    try:
        Interpreter(
            output=output.append,
            max_steps=MAX_PLANNER_STEPS,
            max_collection_items=MAX_BRIDGES,
            max_text_length=MAX_PLAN_BYTES,
            max_heap_bytes=256 * 1024 * 1024,
        ).run(source, "<hyter-solver>")
    except Exception as error:
        raise HyterError(f"Reaper-native Hyter planner failed: {error}") from error
    if len(output) != 1:
        raise HyterError(f"Reaper-native Hyter planner returned {len(output)} result lines, expected exactly one")
    try:
        result = json.loads(output[0], object_pairs_hook=_unique_object)
    except (json.JSONDecodeError, TypeError) as error:
        raise HyterError(f"Reaper-native Hyter planner returned invalid JSON: {error}") from error
    if not isinstance(result, dict) or result.get("ok") is not True:
        error_code = result.get("error", "HYTER-E0099") if isinstance(result, dict) else "HYTER-E0099"
        message = result.get("message", "unknown planner error") if isinstance(result, dict) else "planner returned a non-object"
        raise HyterError(f"{error_code}: {message}")
    return result


def _build_plan(normalized: dict[str, Any], manifest_fingerprint: str) -> tuple[dict[str, Any], bytes, str]:
    result = _run_reaper_planner(normalized["request"])
    plan_document = {
        "schema": "reaper.hyter.plan.v1", "version": LOCK_VERSION,
        "generator": f"hyter {HYTER_VERSION}",
        "source_manifest_sha256": manifest_fingerprint,
        "frameworks": [
            {
                "id": item["id"], "version": item["version"],
                "namespace": item["namespace"], "manifest_sha256": item["manifest_sha256"],
                "role": item["role"],
            }
            for item in normalized["frameworks"]
        ],
        "bridges": [
            {
                "from": item["from"], "to": item["to"], "kind": item["kind"],
                "timeout_ms": item["timeout_ms"],
            }
            for item in normalized["bridges"]
        ],
        "pruning": normalized["pruning"],
        "plan": result["plan"],
        "pruned_entries": result["pruned_entries"],
        "folded_entries": result["folded_entries"],
        "linear_leaves": result["linear_leaves"],
        "summary": {
            "retained_steps": result["retained_steps"],
            "pruned_steps": result["pruned_steps"],
            "folded_steps": result["folded_steps"],
            "linear_leaf_steps": result["linear_leaf_steps"],
            "budget_exceeded": result["budget_exceeded"],
        },
    }
    payload = _canonical_json(plan_document)
    if len(payload) > MAX_PLAN_BYTES:
        raise HyterError(f"compiled plan exceeds the {MAX_PLAN_BYTES}-byte artifact limit")
    digest = hashlib.sha256(payload).hexdigest()
    binary = PLAN_MAGIC + PLAN_HEADER.pack(LOCK_VERSION, len(payload)) + bytes.fromhex(digest) + payload
    return plan_document, binary, digest


def _toml_string(value: str) -> str:
    return json.dumps(value, ensure_ascii=False)


def _render_lock(
    plan: dict[str, Any], digest: str, *, epoch: int, last_known_good_plan: str
) -> str:
    lines = [
        "# Generated by Hyter. Edit the project manifest, then run hyter solve.",
        f"version = {LOCK_VERSION}",
        f"generator = {_toml_string('hyter ' + HYTER_VERSION)}",
        'order_mode = "phase_tier_bridge_weight_namespace"',
        f"source_manifest_sha256 = {_toml_string(plan['source_manifest_sha256'])}",
        f"tensor_digest = {_toml_string('sha256:' + digest)}",
        f"plan_digest = {_toml_string('sha256:' + digest)}",
        'plan_file = ".hyter/wfplan.bin"',
        "",
        "[pruning]",
        f"policy = {_toml_string(plan['pruning']['policy'])}",
        f"max_tensor_steps = {plan['pruning']['max_tensor_steps']}",
        f"forbidden_domain_pairs = {json.dumps(plan['pruning']['forbidden_domain_pairs'], ensure_ascii=False)}",
        f"retained_steps = {plan['summary']['retained_steps']}",
        f"pruned_steps = {plan['summary']['pruned_steps']}",
        f"folded_steps = {plan['summary']['folded_steps']}",
        f"linear_leaf_steps = {plan['summary']['linear_leaf_steps']}",
        "budget_exceeded = false",
        "",
    ]
    for framework in plan["frameworks"]:
        lines.extend([
            "[[frameworks]]",
            f"id = {_toml_string(framework['id'])}",
            f"version = {_toml_string(framework['version'])}",
            f"namespace = {_toml_string(framework['namespace'])}",
            f"manifest_sha256 = {_toml_string(framework['manifest_sha256'])}",
            f"role = {_toml_string(framework['role'])}",
            "",
        ])
    for bridge in plan["bridges"]:
        lines.extend([
            "[[bridges]]",
            f"from = {_toml_string(bridge['from'])}",
            f"to = {_toml_string(bridge['to'])}",
            f"kind = {_toml_string(bridge['kind'])}",
            f"timeout_ms = {bridge['timeout_ms']}",
            "",
        ])
    for entry in plan["pruned_entries"]:
        lines.extend([
            "[[pruned_entries]]",
            f"tuple_key = {_toml_string(entry['tuple_key'])}",
            f"layer = {_toml_string(entry['layer'])}",
            f"reason = {_toml_string(entry['reason'])}",
            "",
        ])
    for entry in plan["linear_leaves"]:
        lines.extend([
            "[[linear_leaves]]",
            f"key = {_toml_string(entry['key'])}",
            f"framework_id = {_toml_string(entry['framework_id'])}",
            f"execution_mode = {_toml_string(entry['execution_mode'])}",
            "",
        ])
    for entry in plan["folded_entries"]:
        lines.extend([
            "[[folded_entries]]",
            f"tuple_key = {_toml_string(entry['tuple_key'])}",
            f"canonical_key = {_toml_string(entry['canonical_key'])}",
            f"layer = {_toml_string(entry['layer'])}",
            f"reason = {_toml_string(entry['reason'])}",
            "",
        ])
    lines.extend([
        "[rollback]",
        f"last_known_good_plan = {_toml_string(last_known_good_plan)}",
        f"epoch = {epoch}",
        "",
    ])
    return "\n".join(lines)


def _atomic_write(path: Path, data: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    file_descriptor = -1
    temporary: str | None = None
    try:
        file_descriptor, temporary = tempfile.mkstemp(
            prefix=f".{path.name}.", suffix=".tmp", dir=path.parent
        )
        with os.fdopen(file_descriptor, "wb") as stream:
            file_descriptor = -1
            stream.write(data)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
        temporary = None
    except OSError as error:
        raise HyterError(f"atomic write failed for {path}: {error}") from error
    finally:
        if file_descriptor >= 0:
            os.close(file_descriptor)
        if temporary is not None:
            try:
                os.unlink(temporary)
            except OSError:
                pass


def _encode_state(
    manifest_fingerprint: str, digest: str, *, epoch: int,
    last_known_good_plan: str, frameworks: list[dict[str, Any]],
) -> dict[str, Any]:
    return {
        "schema": STATE_SCHEMA, "schema_major": LOCK_VERSION,
        "manifest_sha256": manifest_fingerprint, "tensor_digest": digest,
        "epoch": epoch, "last_known_good_plan": last_known_good_plan,
        "framework_versions": {item["id"]: item["version"] for item in frameworks},
    }


def _write_publication(
    project: Path, plan: dict[str, Any], binary: bytes, digest: str,
    manifest_fingerprint: str, *, epoch: int, last_known_good_plan: str,
) -> dict[str, Any]:
    state = _encode_state(
        manifest_fingerprint, digest, epoch=epoch,
        last_known_good_plan=last_known_good_plan, frameworks=plan["frameworks"],
    )
    lock_text = _render_lock(
        plan, digest, epoch=epoch, last_known_good_plan=last_known_good_plan
    )
    report = {
        "schema": "reaper.hyter.report.v1", "generator": f"hyter {HYTER_VERSION}",
        "tensor_digest": f"sha256:{digest}", "summary": plan["summary"],
        "plan": plan["plan"], "pruned_entries": plan["pruned_entries"],
        "folded_entries": plan["folded_entries"], "linear_leaves": plan["linear_leaves"],
    }
    staging = project / ".hyter" / "staging" / digest
    staging.mkdir(parents=True, exist_ok=True)
    _atomic_write(staging / "wfplan.bin", binary)
    _atomic_write(staging / "report.json", _canonical_json(report) + b"\n")
    _atomic_write(staging / "state.json", _canonical_json(state) + b"\n")

    target = project / ".hyter"
    target.mkdir(parents=True, exist_ok=True)
    # The root lock is the commit marker and is replaced last. Readers verify
    # all digests, so an interrupted multi-file publish is detected, not hidden.
    _atomic_write(target / "wfplan.bin", binary)
    _atomic_write(target / "report.json", _canonical_json(report) + b"\n")
    _atomic_write(target / "state.json", _canonical_json(state) + b"\n")
    _atomic_write(project / "workframe.lock", lock_text.encode("utf-8"))
    return state


def solve_project(manifest_path: Path, *, update: bool = False) -> dict[str, Any]:
    manifest_path = manifest_path.resolve()
    if manifest_path.is_dir():
        manifest_path = manifest_path / "hyter.json"
    project = manifest_path.parent
    normalized, fingerprint = _normalize_manifest(manifest_path)
    plan, binary, digest = _build_plan(normalized, fingerprint)

    state_path = project / ".hyter" / "state.json"
    lock_path = project / "workframe.lock"
    epoch = 0
    last_good = ""
    if state_path.exists() or lock_path.exists():
        if not state_path.is_file() or not lock_path.is_file():
            raise HyterError("existing publication is incomplete; inspect or restore it before solving")
        previous = _read_json(state_path, limit=1_000_000)
        if previous.get("schema") != STATE_SCHEMA or previous.get("schema_major") != LOCK_VERSION:
            raise HyterError("existing Hyter state uses an incompatible schema")
        if previous.get("manifest_sha256") != fingerprint and not update:
            raise HyterError("framework inputs changed; rerun hyter solve with --update to accept them")
        epoch = _require_int(previous.get("epoch"), "state.epoch", 0, 2**63 - 1)
        last_good = previous.get("last_known_good_plan", "")
        if not isinstance(last_good, str):
            raise HyterError("state.last_known_good_plan must be text")

    state = _write_publication(
        project, plan, binary, digest, fingerprint,
        epoch=epoch, last_known_good_plan=last_good,
    )
    return {
        "project": str(project), "tensor_digest": f"sha256:{digest}",
        "retained_steps": plan["summary"]["retained_steps"],
        "pruned_steps": plan["summary"]["pruned_steps"],
        "folded_steps": plan["summary"]["folded_steps"],
        "linear_leaf_steps": plan["summary"]["linear_leaf_steps"],
        "epoch": state["epoch"], "lock": str(project / "workframe.lock"),
        "plan": str(project / ".hyter" / "wfplan.bin"),
    }


def _decode_plan(binary: bytes) -> tuple[dict[str, Any], str]:
    minimum = len(PLAN_MAGIC) + PLAN_HEADER.size + 32
    if len(binary) < minimum or binary[:len(PLAN_MAGIC)] != PLAN_MAGIC:
        raise HyterError("wfplan.bin has an invalid Hyter header")
    if len(binary) > MAX_PLAN_BYTES + minimum:
        raise HyterError(f"wfplan.bin exceeds the {MAX_PLAN_BYTES}-byte artifact limit")
    header_start = len(PLAN_MAGIC)
    version, payload_length = PLAN_HEADER.unpack(binary[header_start:header_start + PLAN_HEADER.size])
    digest_start = header_start + PLAN_HEADER.size
    expected_digest = binary[digest_start:digest_start + 32].hex()
    payload = binary[digest_start + 32:]
    if version != LOCK_VERSION or len(payload) != payload_length:
        raise HyterError("wfplan.bin has an unsupported version or invalid payload length")
    actual_digest = hashlib.sha256(payload).hexdigest()
    if actual_digest != expected_digest:
        raise HyterError("wfplan.bin digest verification failed")
    try:
        document = json.loads(payload.decode("utf-8"), object_pairs_hook=_unique_object)
    except (UnicodeError, json.JSONDecodeError) as error:
        raise HyterError(f"wfplan.bin payload is not valid JSON: {error}") from error
    if not isinstance(document, dict) or document.get("schema") != "reaper.hyter.plan.v1":
        raise HyterError("wfplan.bin payload has an invalid plan schema")
    return document, actual_digest


def verify_project(manifest_path: Path) -> dict[str, Any]:
    manifest_path = manifest_path.resolve()
    if manifest_path.is_dir():
        manifest_path = manifest_path / "hyter.json"
    project = manifest_path.parent
    normalized, fingerprint = _normalize_manifest(manifest_path)
    expected_plan, expected_binary, expected_digest = _build_plan(normalized, fingerprint)
    state = _read_json(project / ".hyter" / "state.json", limit=1_000_000)
    if state.get("schema") != STATE_SCHEMA:
        raise HyterError("missing or incompatible Hyter state")
    if state.get("manifest_sha256") != fingerprint:
        raise HyterError("workframe.lock is stale: project manifests have changed")
    plan_path = project / ".hyter" / "wfplan.bin"
    if plan_path.stat().st_size > MAX_PLAN_BYTES + len(PLAN_MAGIC) + PLAN_HEADER.size + 32:
        raise HyterError("wfplan.bin exceeds the configured artifact limit")
    binary = plan_path.read_bytes()
    actual_plan, actual_digest = _decode_plan(binary)
    if actual_digest != expected_digest or binary != expected_binary:
        raise HyterError("wfplan.bin is not the deterministic output of the current manifests")
    if state.get("tensor_digest") != expected_digest:
        raise HyterError("Hyter state digest does not match wfplan.bin")
    epoch = _require_int(state.get("epoch"), "state.epoch", 0, 2**63 - 1)
    last_good = state.get("last_known_good_plan", "")
    if not isinstance(last_good, str):
        raise HyterError("state.last_known_good_plan must be text")
    expected_lock = _render_lock(
        expected_plan, expected_digest, epoch=epoch, last_known_good_plan=last_good
    )
    actual_lock = (project / "workframe.lock").read_text(encoding="utf-8")
    if actual_lock != expected_lock:
        raise HyterError("workframe.lock does not match the canonical plan and state")
    return {
        "ok": True, "tensor_digest": f"sha256:{actual_digest}",
        "epoch": epoch, "retained_steps": actual_plan["summary"]["retained_steps"],
        "pruned_steps": actual_plan["summary"]["pruned_steps"],
    }


def _read_current_state(project: Path) -> tuple[dict[str, Any], bytes]:
    state = _read_json(project / ".hyter" / "state.json", limit=1_000_000)
    plan_path = project / ".hyter" / "wfplan.bin"
    if plan_path.stat().st_size > MAX_PLAN_BYTES + len(PLAN_MAGIC) + PLAN_HEADER.size + 32:
        raise HyterError("wfplan.bin exceeds the configured artifact limit")
    binary = plan_path.read_bytes()
    _plan, digest = _decode_plan(binary)
    if (state.get("schema") != STATE_SCHEMA or
            state.get("schema_major") != LOCK_VERSION or
            state.get("tensor_digest") != digest):
        raise HyterError("current plan/state integrity check failed")
    return state, binary


def promote_project(manifest_path: Path, *, reason: str) -> dict[str, Any]:
    manifest_path = manifest_path.resolve()
    if manifest_path.is_dir():
        manifest_path = manifest_path / "hyter.json"
    project = manifest_path.parent
    verify_project(manifest_path)
    state, binary = _read_current_state(project)
    plan, digest = _decode_plan(binary)
    reason = _require_text(reason, "promotion reason")
    new_epoch = _require_int(state.get("epoch"), "state.epoch", 0, 2**63 - 2) + 1
    snapshot_state = dict(state)
    snapshot_state["epoch"] = new_epoch
    snapshot_state["last_known_good_plan"] = digest
    snapshot = project / ".hyter" / "epochs" / f"{new_epoch:08d}"
    if snapshot.exists():
        raise HyterError(f"epoch snapshot already exists: {new_epoch}")
    staging = snapshot.with_name(snapshot.name + ".staging")
    if staging.exists():
        raise HyterError(f"snapshot staging directory already exists: {staging}")
    staging.mkdir(parents=True, exist_ok=False)
    lock_text = _render_lock(plan, digest, epoch=new_epoch, last_known_good_plan=digest)
    lock_bytes = lock_text.encode("utf-8")
    _atomic_write(staging / "workframe.lock", lock_bytes)
    _atomic_write(staging / "wfplan.bin", binary)
    _atomic_write(staging / "state.json", _canonical_json(snapshot_state) + b"\n")
    report_path = project / ".hyter" / "report.json"
    if report_path.is_file():
        _atomic_write(staging / "report.json", report_path.read_bytes())
    _atomic_write(staging / "metadata.json", _canonical_json({
        "schema": "reaper.hyter.snapshot.v1", "epoch": new_epoch,
        "reason": reason, "tensor_digest": digest, "schema_major": LOCK_VERSION,
        "lock_sha256": hashlib.sha256(lock_bytes).hexdigest(),
        "framework_versions": state.get("framework_versions", {}),
    }) + b"\n")
    snapshot.parent.mkdir(parents=True, exist_ok=True)
    os.replace(staging, snapshot)

    _atomic_write(project / ".hyter" / "state.json", _canonical_json(snapshot_state) + b"\n")
    _atomic_write(project / "workframe.lock", lock_text.encode("utf-8"))
    return {
        "ok": True, "epoch": new_epoch, "tensor_digest": f"sha256:{digest}",
        "snapshot": str(snapshot),
    }


def _rewrite_snapshot_epoch(lock_text: str, *, epoch: int, digest: str) -> str:
    marker = "[rollback]\n"
    if marker not in lock_text:
        raise HyterError("snapshot lock is missing its rollback section")
    prefix, _old = lock_text.split(marker, 1)
    return (
        prefix + marker +
        f"last_known_good_plan = {_toml_string('sha256:' + digest)}\n" +
        f"epoch = {epoch}\n"
    )


def rollback_project(
    manifest_path: Path, *, to_epoch: int, verify_digest: bool,
    confirm_major_downgrade: bool = False,
) -> dict[str, Any]:
    manifest_path = manifest_path.resolve()
    if manifest_path.is_dir():
        manifest_path = manifest_path / "hyter.json"
    project = manifest_path.parent
    if not verify_digest:
        raise HyterError("rollback requires --verify-digest")
    current_state, _current_binary = _read_current_state(project)
    current_epoch = _require_int(current_state.get("epoch"), "state.epoch", 0, 2**63 - 2)
    to_epoch = _require_int(to_epoch, "to_epoch", 1, 2**63 - 1)
    snapshot = project / ".hyter" / "epochs" / f"{to_epoch:08d}"
    metadata = _read_json(snapshot / "metadata.json", limit=1_000_000)
    snapshot_state = _read_json(snapshot / "state.json", limit=1_000_000)
    _current_manifest, current_fingerprint = _normalize_manifest(manifest_path)
    if snapshot_state.get("manifest_sha256") != current_fingerprint:
        raise HyterError("restore the exact snapshot framework manifests before rolling back; a plan cannot be applied to different inputs")
    lock_bytes = (snapshot / "workframe.lock").read_bytes()
    lock_text = lock_bytes.decode("utf-8")
    snapshot_plan_path = snapshot / "wfplan.bin"
    if snapshot_plan_path.stat().st_size > MAX_PLAN_BYTES + len(PLAN_MAGIC) + PLAN_HEADER.size + 32:
        raise HyterError("snapshot wfplan.bin exceeds the configured artifact limit")
    binary = snapshot_plan_path.read_bytes()
    _plan, digest = _decode_plan(binary)
    if metadata.get("schema") != "reaper.hyter.snapshot.v1" or metadata.get("epoch") != to_epoch:
        raise HyterError("snapshot metadata is invalid")
    if metadata.get("tensor_digest") != digest or snapshot_state.get("tensor_digest") != digest:
        raise HyterError("snapshot digest verification failed")
    if metadata.get("lock_sha256") != hashlib.sha256(lock_bytes).hexdigest():
        raise HyterError("snapshot workframe.lock integrity verification failed")
    if (
        f'tensor_digest = "sha256:{digest}"' not in lock_text or
        f'plan_digest = "sha256:{digest}"' not in lock_text
    ):
        raise HyterError("snapshot workframe.lock does not identify the stored plan")

    incompatible: list[str] = []
    if metadata.get("schema_major") != LOCK_VERSION:
        incompatible.append("WFRM schema")
    current_versions = current_state.get("framework_versions", {})
    snapshot_versions = metadata.get("framework_versions", {})
    for framework_id in sorted(set(current_versions) & set(snapshot_versions)):
        if _version_major(current_versions[framework_id]) != _version_major(snapshot_versions[framework_id]):
            incompatible.append(framework_id)
    if incompatible and not confirm_major_downgrade:
        raise HyterError(
            "rollback crosses incompatible major versions: " + ", ".join(incompatible) +
            "; explicit operator confirmation is required"
        )

    new_epoch = current_epoch + 1
    restored_lock = _rewrite_snapshot_epoch(lock_text, epoch=new_epoch, digest=digest)
    restored_state = dict(snapshot_state)
    restored_state["epoch"] = new_epoch
    restored_state["last_known_good_plan"] = digest
    restored_state["framework_versions"] = snapshot_versions
    _atomic_write(project / ".hyter" / "wfplan.bin", binary)
    report_path = snapshot / "report.json"
    if report_path.is_file():
        _atomic_write(project / ".hyter" / "report.json", report_path.read_bytes())
    _atomic_write(project / ".hyter" / "state.json", _canonical_json(restored_state) + b"\n")
    _atomic_write(project / "workframe.lock", restored_lock.encode("utf-8"))
    return {
        "ok": True, "restored_epoch": to_epoch, "current_epoch": new_epoch,
        "tensor_digest": f"sha256:{digest}",
        "major_downgrade_confirmed": bool(incompatible),
    }


def _project_argument(value: str) -> Path:
    path = Path(value).expanduser()
    return path / "hyter.json" if path.is_dir() else path


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="hyter",
        description="Deterministic Reaper framework unifier and bounded tensor-plan compiler.",
    )
    commands = parser.add_subparsers(dest="command", required=True)

    solve = commands.add_parser("solve", help="validate, prune and publish a reproducible framework plan")
    solve.add_argument("project", help="project directory or path to hyter.json")
    solve.add_argument("--update", action="store_true", help="explicitly accept changed framework manifests")

    verify = commands.add_parser("verify", help="recompute and verify workframe.lock and wfplan.bin")
    verify.add_argument("project", help="project directory or path to hyter.json")

    promote = commands.add_parser("promote", help="snapshot the verified current plan as last-known-good")
    promote.add_argument("project", help="project directory or path to hyter.json")
    promote.add_argument("--reason", required=True, help="operator reason for promoting this plan")

    rollback = commands.add_parser("rollback", help="restore a verified epoch without a silent major downgrade")
    rollback.add_argument("project", help="project directory or path to hyter.json")
    rollback.add_argument("--to-epoch", type=int, required=True)
    rollback.add_argument("--verify-digest", action="store_true", help="verify snapshot and binary digests before restore")
    rollback.add_argument(
        "--confirm-major-downgrade", action="store_true",
        help="explicit operator confirmation for incompatible framework/WFRM major versions",
    )
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        manifest = _project_argument(args.project)
        if args.command == "solve":
            result = solve_project(manifest, update=args.update)
        elif args.command == "verify":
            result = verify_project(manifest)
        elif args.command == "promote":
            result = promote_project(manifest, reason=args.reason)
        elif args.command == "rollback":
            result = rollback_project(
                manifest, to_epoch=args.to_epoch,
                verify_digest=args.verify_digest,
                confirm_major_downgrade=args.confirm_major_downgrade,
            )
        else:
            parser.error(f"unknown command: {args.command}")
            return 2
    except (HyterError, OSError) as error:
        print(f"hyter: {error}", file=sys.stderr)
        return 2
    print(json.dumps(result, ensure_ascii=False, sort_keys=True, indent=2))
    return 0


def wf_solve_main(argv: list[str] | None = None) -> int:
    """Compatibility entry point for the original wf-solve command name."""
    arguments = sys.argv[1:] if argv is None else argv
    return main(["solve", *arguments])


def wf_cli_main(argv: list[str] | None = None) -> int:
    """Compatibility entry point for the original wf-cli command name."""
    return main(argv)


if __name__ == "__main__":
    raise SystemExit(main())
