"""Evidence-led, offline application planning and scaffold generation for Reaper.

The service is deliberately non-executing: it validates a declarative project
request, compares requirements with caller-reported repository evidence,
creates a deterministic repair DAG, and returns bounded file artifacts. It
never writes files, runs builds/tests, launches tools, or grants OS authority.
"""
from __future__ import annotations

import hashlib
import json
import re
from typing import Any
from pathlib import Path

from .application_input import ApplicationInputError, require_object

CATALOG_SCHEMA = "reaper.application-forge.catalog.v1"
REQUEST_SCHEMA = "reaper.application-forge.request.v1"
ANALYSIS_SCHEMA = "reaper.application-forge.analysis.v1"
PLAN_SCHEMA = "reaper.application-forge.plan.v1"
SCAFFOLD_SCHEMA = "reaper.application-forge.scaffold.v1"

MAX_REQUIREMENTS = 512
MAX_ARTIFACTS = 8192
MAX_CHECKS = 8192
MAX_TARGETS = 32
MAX_OUTPUT_FILES = 2048
MAX_OUTPUT_BYTES = 8 * 1024 * 1024
MAX_SINGLE_FILE_BYTES = 1024 * 1024
MAX_SOURCE_CATALOG_BYTES = 1024 * 1024

_ID_RE = re.compile(r"^[a-z][a-z0-9._-]{0,63}$")
_SHA256_RE = re.compile(r"^[0-9a-f]{64}$")
_COMMIT_RE = re.compile(r"^[0-9a-f]{40}$")
_ALLOWED_ARTIFACTS = {"contract", "source", "test", "docs", "ci", "build", "package"}
_ALLOWED_CHECKS = {
    "test", "build", "security", "performance", "accessibility",
    "offline", "package", "static-analysis",
}
_ALLOWED_OUTCOMES = {"passed", "failed", "skipped", "unknown"}
_PRIORITIES = {"critical", "high", "normal", "low"}

# Domain identifiers and owners align with the Reaper offline content-suite
# contract. Capability labels describe bounded behavior, not desktop-app parity.
_SUPPORTED_DOMAINS = ("publish", "visual", "audio", "motion", "foundry")
_DOMAIN_OWNERS = {
    "publish": "reaper+external-engines",
    "visual": "reaper+external-engines",
    "audio": "ventusample",
    "motion": "reaper+external-engines",
    "foundry": "reaper+dak",
}

# Only these task-level adapters have executable code in the current Content
# Foundry reference service. The full editors/engines are intentionally absent.
_CAPABILITY_RECIPES: dict[str, dict[str, Any]] = {
    "publish.font-css-manifest": {
        "domain": "publish", "task": "font", "maturity": "bounded",
        "summary": "CSS font stack, local @font-face manifest and Unicode coverage; no font outline editor or binary font compiler.",
        "payload": {"task": "font", "families": ["Inter", "Noto Sans"], "coverage_text": "AБЯ"},
    },
    "publish.markdown-document": {
        "domain": "publish", "task": "text", "maturity": "bounded",
        "summary": "Deterministic Markdown document construction; no word processor, DTP or pagination engine.",
        "payload": {"task": "text", "operation": "markdown", "title": "New document", "sections": []},
    },
    "publish.csv-export": {
        "domain": "publish", "task": "text", "maturity": "bounded",
        "summary": "CSV serialization from supplied records; no spreadsheet editor.",
        "payload": {"task": "text", "operation": "csv", "rows": []},
    },
    "visual.svg-primitives": {
        "domain": "visual", "task": "svg", "maturity": "bounded",
        "summary": "Escaped SVG primitive generation; no full vector editor or tracing engine.",
        "payload": {"task": "svg", "width": 256, "height": 256, "shapes": []},
    },
    "visual.procedural-raster": {
        "domain": "visual", "task": "raster", "maturity": "bounded",
        "summary": "Deterministic procedural PNG patterns; no layered raster editor, RAW developer or painting engine.",
        "payload": {"task": "raster", "width": 64, "height": 64, "pattern": "gradient", "seed": 42},
    },
    "motion.ffmpeg-render-plan": {
        "domain": "motion", "task": "video", "maturity": "plan_only",
        "summary": "FFmpeg argv recipe only; no execution, timeline editor, compositor or renderer invocation.",
        "payload": {"task": "video", "input": "input.mp4", "output": "output.mp4", "width": 1280, "height": 720},
    },
    "foundry.local-toolchain-inventory": {
        "domain": "foundry", "task": "toolchain", "maturity": "read_only", 
        "summary": "PATH-only local tool discovery; no executable probing or process launch.",
        "payload": {"task": "toolchain"},
    },
    "foundry.local-neural-plan": {
        "domain": "foundry", "task": "neural", "maturity": "plan_only",
        "summary": "Local inference-runtime discovery and invocation plan; no model execution or weights download.",
        "payload": {"task": "neural", "capability": "text", "model": "local-model", "prompt": "Replace with an approved prompt"},
    },
}


def _canonical(value: Any) -> str:
    return json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False)


def _digest(value: Any) -> str:
    return hashlib.sha256(_canonical(value).encode("utf-8")).hexdigest()


def _text(value: Any, label: str, *, maximum: int = 4096, allow_empty: bool = False) -> str:
    if not isinstance(value, str):
        raise ApplicationInputError(f"{label} must be text")
    if len(value) > maximum:
        raise ApplicationInputError(f"{label} exceeds {maximum} characters")
    if not allow_empty and not value.strip():
        raise ApplicationInputError(f"{label} must not be empty")
    if any(ord(char) < 32 and char not in "\n\r\t" for char in value):
        raise ApplicationInputError(f"{label} contains control characters")
    return value


def _string_list(value: Any, label: str, *, maximum: int, item_maximum: int = 256) -> list[str]:
    if not isinstance(value, list) or len(value) > maximum:
        raise ApplicationInputError(f"{label} must be an array with at most {maximum} entries")
    result: list[str] = []
    for index, item in enumerate(value):
        text = _text(item, f"{label}[{index}]", maximum=item_maximum)
        if text in result:
            raise ApplicationInputError(f"{label} contains a duplicate value: {text}")
        result.append(text)
    return result


def _reject_unknown_keys(row: dict[str, Any], allowed: set[str], label: str) -> None:
    unknown = set(row) - allowed
    if unknown:
        raise ApplicationInputError(f"{label} contains unsupported field(s): {', '.join(sorted(unknown))}")


def _safe_relative_path(value: Any, label: str) -> str:
    path = _text(value, label, maximum=512)
    if path.startswith(("/", "\\")) or "\\" in path or re.match(r"^[A-Za-z]:", path):
        raise ApplicationInputError(f"{label} must be a safe relative POSIX path")
    parts = path.split("/")
    if any(part in {"", ".", ".."} for part in parts):
        raise ApplicationInputError(f"{label} contains an unsafe path component")
    if any(any(ord(ch) < 32 for ch in part) for part in parts):
        raise ApplicationInputError(f"{label} contains a control character")
    return path


def _topological_order(nodes: dict[str, list[str]], label: str) -> list[str]:
    incoming = {key: set(deps) for key, deps in nodes.items()}
    for key, deps in incoming.items():
        unknown = deps - incoming.keys()
        if unknown:
            raise ApplicationInputError(f"{label} {key} depends on unknown item(s): {', '.join(sorted(unknown))}")
        if key in deps:
            raise ApplicationInputError(f"{label} {key} cannot depend on itself")
    ready = sorted(key for key, deps in incoming.items() if not deps)
    order: list[str] = []
    while ready:
        current = ready.pop(0)
        order.append(current)
        for candidate in sorted(incoming):
            if current in incoming[candidate]:
                incoming[candidate].remove(current)
                if not incoming[candidate] and candidate not in order and candidate not in ready:
                    ready.append(candidate)
                    ready.sort()
    if len(order) != len(incoming):
        cyclic = sorted(key for key, deps in incoming.items() if deps)
        raise ApplicationInputError(f"{label} contains a dependency cycle: {', '.join(cyclic)}")
    return order


def _project_record(value: Any) -> dict[str, Any]:
    row = require_object(value, "project")
    _reject_unknown_keys(row, {"id", "name", "domain", "version", "targets", "language", "source_catalog_sha256"}, "project")
    project_id = _text(row.get("id"), "project.id", maximum=64)
    if not _ID_RE.fullmatch(project_id):
        raise ApplicationInputError("project.id must match [a-z][a-z0-9._-]{0,63}")
    domain = row.get("domain")
    if not isinstance(domain, str) or domain not in _SUPPORTED_DOMAINS:
        raise ApplicationInputError("project.domain must be one of publish, visual, audio, motion or foundry")
    targets = _string_list(row.get("targets", ["host-native"]), "project.targets", maximum=MAX_TARGETS, item_maximum=128)
    if not targets:
        raise ApplicationInputError("project.targets must contain at least one target")
    version = _text(row.get("version", "0.1.0"), "project.version", maximum=32)
    if not re.fullmatch(r"(?:0|[1-9]\d*)\.(?:0|[1-9]\d*)\.(?:0|[1-9]\d*)", version):
        raise ApplicationInputError("project.version must be semantic MAJOR.MINOR.PATCH")
    normalized = {
        "id": project_id,
        "name": _text(row.get("name"), "project.name", maximum=160),
        "domain": domain,
        "version": version,
        "targets": targets,
        "language": _text(row.get("language", "reaper"), "project.language", maximum=32),
    }
    source_catalog_sha256 = row.get("source_catalog_sha256")
    if source_catalog_sha256 is not None:
        if not isinstance(source_catalog_sha256, str) or not _SHA256_RE.fullmatch(source_catalog_sha256):
            raise ApplicationInputError("project.source_catalog_sha256 must be 64 lowercase hex characters")
        normalized["source_catalog_sha256"] = source_catalog_sha256
    return normalized


def _requirements(value: Any, domain: str, project_targets: list[str]) -> list[dict[str, Any]]:
    if not isinstance(value, list) or not 1 <= len(value) <= MAX_REQUIREMENTS:
        raise ApplicationInputError(f"requirements must contain 1..{MAX_REQUIREMENTS} entries")
    result: list[dict[str, Any]] = []
    by_id: dict[str, dict[str, Any]] = {}
    for index, item in enumerate(value):
        row = require_object(item, f"requirements[{index}]")
        _reject_unknown_keys(row, {"id", "title", "description", "capability_id", "source_tool_id", "source_feature_id", "acceptance", "depends_on", "priority", "required_artifacts", "required_checks", "targets"}, f"requirements[{index}]")
        requirement_id = _text(row.get("id"), f"requirements[{index}].id", maximum=64)
        if not _ID_RE.fullmatch(requirement_id):
            raise ApplicationInputError(f"requirements[{index}].id has an invalid format")
        if requirement_id in by_id:
            raise ApplicationInputError(f"duplicate requirement id: {requirement_id}")
        source_tool_id = row.get("source_tool_id")
        source_feature_id = row.get("source_feature_id")
        for source_field, source_value in (("source_tool_id", source_tool_id), ("source_feature_id", source_feature_id)):
            if source_value is not None:
                source_value = _text(source_value, f"requirements[{index}].{source_field}", maximum=64)
                if not _ID_RE.fullmatch(source_value):
                    raise ApplicationInputError(f"requirements[{index}].{source_field} has an invalid format")
            if source_field == "source_tool_id":
                source_tool_id = source_value
            else:
                source_feature_id = source_value
        if (source_tool_id is None) != (source_feature_id is None):
            raise ApplicationInputError(f"requirements[{index}] must provide both source_tool_id and source_feature_id")
        if source_tool_id is not None and requirement_id != f"{source_tool_id}.{source_feature_id}":
            raise ApplicationInputError(f"requirements[{index}].id must equal source_tool_id + '.' + source_feature_id")
        capability_id = row.get("capability_id")
        if capability_id is not None:
            capability_id = _text(capability_id, f"requirements[{index}].capability_id", maximum=128)
            recipe = _CAPABILITY_RECIPES.get(capability_id)
            if recipe and recipe["domain"] != domain:
                raise ApplicationInputError(f"capability {capability_id} does not belong to project domain {domain}")
        acceptance = _string_list(row.get("acceptance", []), f"requirements[{index}].acceptance", maximum=64, item_maximum=1000)
        depends_on = _string_list(row.get("depends_on", []), f"requirements[{index}].depends_on", maximum=MAX_REQUIREMENTS, item_maximum=64)
        requested_artifacts = _string_list(
            row.get("required_artifacts", []),
            f"requirements[{index}].required_artifacts", maximum=len(_ALLOWED_ARTIFACTS), item_maximum=32,
        )
        # No caller may weaken the minimum product-completeness contract.
        required_artifacts = ["contract", "source", "test", "docs"]
        required_artifacts.extend(item for item in requested_artifacts if item not in required_artifacts)
        invalid_artifacts = sorted(set(required_artifacts) - _ALLOWED_ARTIFACTS)
        if invalid_artifacts:
            raise ApplicationInputError(f"unsupported artifact kind(s): {', '.join(invalid_artifacts)}")
        requested_checks = _string_list(
            row.get("required_checks", []),
            f"requirements[{index}].required_checks", maximum=len(_ALLOWED_CHECKS), item_maximum=32,
        )
        required_checks = ["test", "build", "security"]
        required_checks.extend(item for item in requested_checks if item not in required_checks)
        invalid_checks = sorted(set(required_checks) - _ALLOWED_CHECKS)
        if invalid_checks:
            raise ApplicationInputError(f"unsupported check kind(s): {', '.join(invalid_checks)}")
        priority = row.get("priority", "normal")
        if not isinstance(priority, str) or priority not in _PRIORITIES:
            raise ApplicationInputError(f"requirements[{index}].priority is invalid")
        targets = _string_list(row.get("targets", []), f"requirements[{index}].targets", maximum=MAX_TARGETS, item_maximum=128)
        item_normalized = {
            "id": requirement_id,
            "title": _text(row.get("title"), f"requirements[{index}].title", maximum=240),
            "description": _text(row.get("description", ""), f"requirements[{index}].description", maximum=4000, allow_empty=True),
            "capability_id": capability_id,
            "source_tool_id": source_tool_id,
            "source_feature_id": source_feature_id,
            "acceptance": acceptance,
            "depends_on": depends_on,
            "priority": priority,
            "required_artifacts": required_artifacts,
            "required_checks": required_checks,
            "targets": targets,
        }
        by_id[requirement_id] = item_normalized
        result.append(item_normalized)
    _topological_order({item["id"]: item["depends_on"] for item in result}, "requirement graph")
    for item in result:
        if "*" in item["targets"] and len(item["targets"]) > 1:
            raise ApplicationInputError(f"requirement {item['id']} must use '*' as its only target wildcard")
        if item["targets"] and "*" not in item["targets"]:
            unknown_targets = set(item["targets"]) - set(project_targets)
            # A requirement may narrow the project target matrix, but it may not
            # invent a target that the project did not declare.
            if unknown_targets:
                raise ApplicationInputError(f"requirement {item['id']} names targets outside the project matrix: {', '.join(sorted(unknown_targets))}")
    return result


def _inventory(value: Any, requirement_ids: set[str]) -> dict[str, Any]:
    row = require_object(value or {}, "inventory")
    _reject_unknown_keys(row, {"head_commit", "artifacts", "checks"}, "inventory")
    head_commit = row.get("head_commit")
    if head_commit is not None and (not isinstance(head_commit, str) or not _COMMIT_RE.fullmatch(head_commit)):
        raise ApplicationInputError("inventory.head_commit must be a 40-character lowercase commit SHA")
    artifacts = row.get("artifacts", [])
    checks = row.get("checks", [])
    if not isinstance(artifacts, list) or len(artifacts) > MAX_ARTIFACTS:
        raise ApplicationInputError(f"inventory.artifacts must contain at most {MAX_ARTIFACTS} entries")
    if not isinstance(checks, list) or len(checks) > MAX_CHECKS:
        raise ApplicationInputError(f"inventory.checks must contain at most {MAX_CHECKS} entries")
    clean_artifacts: list[dict[str, Any]] = []
    seen_paths: set[str] = set()
    for index, item in enumerate(artifacts):
        artifact = require_object(item, f"inventory.artifacts[{index}]")
        _reject_unknown_keys(artifact, {"path", "kind", "sha256", "requirement_ids"}, f"inventory.artifacts[{index}]")
        path = _safe_relative_path(artifact.get("path"), f"inventory.artifacts[{index}].path")
        if path in seen_paths:
            raise ApplicationInputError(f"duplicate artifact path: {path}")
        seen_paths.add(path)
        kind = artifact.get("kind")
        if not isinstance(kind, str) or kind not in _ALLOWED_ARTIFACTS:
            raise ApplicationInputError(f"inventory.artifacts[{index}].kind is unsupported")
        sha = artifact.get("sha256")
        if sha is not None and (not isinstance(sha, str) or not _SHA256_RE.fullmatch(sha)):
            raise ApplicationInputError(f"inventory.artifacts[{index}].sha256 must be 64 lowercase hex characters")
        req_ids = _string_list(artifact.get("requirement_ids", []), f"inventory.artifacts[{index}].requirement_ids", maximum=MAX_REQUIREMENTS, item_maximum=64)
        unknown = set(req_ids) - requirement_ids
        if unknown:
            raise ApplicationInputError(f"artifact {path} references unknown requirement(s): {', '.join(sorted(unknown))}")
        clean_artifacts.append({"path": path, "kind": kind, "sha256": sha, "requirement_ids": req_ids})
    clean_checks: list[dict[str, Any]] = []
    seen_check_ids: set[str] = set()
    for index, item in enumerate(checks):
        check = require_object(item, f"inventory.checks[{index}]")
        _reject_unknown_keys(check, {"id", "kind", "outcome", "commit_sha", "targets", "requirement_ids"}, f"inventory.checks[{index}]")
        check_id = _text(check.get("id"), f"inventory.checks[{index}].id", maximum=96)
        if check_id in seen_check_ids:
            raise ApplicationInputError(f"duplicate check id: {check_id}")
        seen_check_ids.add(check_id)
        kind = check.get("kind")
        outcome = check.get("outcome")
        if not isinstance(kind, str) or not isinstance(outcome, str) or kind not in _ALLOWED_CHECKS or outcome not in _ALLOWED_OUTCOMES:
            raise ApplicationInputError(f"inventory.checks[{index}] has unsupported kind or outcome")
        commit_sha = check.get("commit_sha")
        if commit_sha is not None and (not isinstance(commit_sha, str) or not _COMMIT_RE.fullmatch(commit_sha)):
            raise ApplicationInputError(f"inventory.checks[{index}].commit_sha must be a 40-character lowercase SHA")
        targets = _string_list(check.get("targets", []), f"inventory.checks[{index}].targets", maximum=MAX_TARGETS, item_maximum=128)
        req_ids = _string_list(check.get("requirement_ids", []), f"inventory.checks[{index}].requirement_ids", maximum=MAX_REQUIREMENTS, item_maximum=64)
        unknown = set(req_ids) - requirement_ids
        if unknown:
            raise ApplicationInputError(f"check {check_id} references unknown requirement(s): {', '.join(sorted(unknown))}")
        clean_checks.append({
            "id": check_id, "kind": kind, "outcome": outcome,
            "commit_sha": commit_sha, "targets": targets, "requirement_ids": req_ids,
        })
    return {"head_commit": head_commit, "artifacts": clean_artifacts, "checks": clean_checks}


def _validate_source_traceability(
    project: dict[str, Any],
    requirements: list[dict[str, Any]],
) -> None:
    linked = [item for item in requirements if item["source_tool_id"] is not None]
    if not linked:
        return
    catalog = _load_source_catalog()
    actual_digest = _digest(catalog)
    if project.get("source_catalog_sha256") != actual_digest:
        raise ApplicationInputError(
            "source-linked requirements require the exact source_catalog_sha256 for the installed catalog"
        )
    tools = {item["id"]: item for item in catalog["tools"]}
    for requirement in linked:
        tool_id = requirement["source_tool_id"]
        feature_id = requirement["source_feature_id"]
        tool = tools.get(tool_id)
        if tool is None:
            raise ApplicationInputError(f"requirement {requirement['id']} references an unknown source tool profile: {tool_id}")
        if tool["domain"] != project["domain"]:
            raise ApplicationInputError(f"requirement {requirement['id']} source profile belongs to another domain")
        if feature_id not in {feature["id"] for feature in tool["capabilities"]}:
            raise ApplicationInputError(
                f"requirement {requirement['id']} references an unknown capability in source profile {tool_id}"
            )


def _normalize_request(payload: dict[str, Any]) -> dict[str, Any]:
    project = _project_record(payload.get("project"))
    requirements = _requirements(payload.get("requirements"), project["domain"], project["targets"])
    _validate_source_traceability(project, requirements)
    inventory = _inventory(payload.get("inventory", {}), {item["id"] for item in requirements})
    return {
        "schema": REQUEST_SCHEMA,
        "project": project,
        "requirements": requirements,
        "inventory": inventory,
    }


def _applicable_target(req: dict[str, Any], project: dict[str, Any]) -> list[str]:
    if not req["targets"]:
        return project["targets"]
    if "*" in req["targets"]:
        return project["targets"]
    return req["targets"]


def _matching_checks(req: dict[str, Any], project: dict[str, Any], inventory: dict[str, Any], kind: str) -> list[dict[str, Any]]:
    targets = set(_applicable_target(req, project))
    return [
        check for check in inventory["checks"]
        if check["kind"] == kind
        and check["outcome"] == "passed"
        and inventory["head_commit"] is not None
        and check["commit_sha"] == inventory["head_commit"]
        and set(check["requirement_ids"]).intersection({req["id"]})
        and set(check["targets"]).intersection(targets)
    ]


def _analyze(request: dict[str, Any]) -> dict[str, Any]:
    project, inventory = request["project"], request["inventory"]
    reports: list[dict[str, Any]] = []
    total_slots = 0
    covered_slots = 0
    status_counts: dict[str, int] = {}
    for req in request["requirements"]:
        gaps: list[dict[str, Any]] = []
        if not req["description"].strip():
            gaps.append({"code": "missing-description", "severity": "high", "action": "clarify-requirement"})
        if not req["acceptance"]:
            gaps.append({"code": "missing-acceptance-criteria", "severity": "critical", "action": "define-acceptance-tests"})
        linked_artifacts = [item for item in inventory["artifacts"] if req["id"] in item["requirement_ids"]]
        for kind in req["required_artifacts"]:
            total_slots += 1
            kind_items = [item for item in linked_artifacts if item["kind"] == kind]
            digest_items = [item for item in kind_items if item["sha256"]]
            if digest_items:
                covered_slots += 1
            elif kind_items:
                gaps.append({"code": f"missing-{kind}-digest", "severity": "high", "action": "hash-artifact"})
            else:
                action = "implement-feature" if kind == "source" else f"generate-{kind}-artifact"
                if kind == "source" and req["capability_id"] in _CAPABILITY_RECIPES:
                    action = "generate-bounded-adapter"
                gaps.append({"code": f"missing-{kind}", "severity": "critical" if kind == "source" else "high", "action": action})
        matching: dict[str, list[dict[str, Any]]] = {}
        applicable_targets = _applicable_target(req, project)
        for kind in req["required_checks"]:
            checks = _matching_checks(req, project, inventory, kind)
            matching[kind] = checks
            total_slots += len(applicable_targets)
            missing_targets = [target for target in applicable_targets if not any(target in check["targets"] for check in checks)]
            covered_slots += len(applicable_targets) - len(missing_targets)
            if missing_targets:
                gaps.append({"code": f"missing-current-passing-{kind}-check", "severity": "critical", "action": f"run-{kind}-verification", "missing_targets": missing_targets})
        if any(gap["severity"] == "critical" for gap in gaps):
            status = "blocked"
        elif gaps:
            status = "incomplete"
        else:
            status = "candidate-for-independent-review"
        status_counts[status] = status_counts.get(status, 0) + 1
        reports.append({
            "id": req["id"], "title": req["title"], "capability_id": req["capability_id"],
            "source_tool_id": req["source_tool_id"], "source_feature_id": req["source_feature_id"],
            "status": status, "priority": req["priority"],
            "acceptance_criteria_count": len(req["acceptance"]),
            "reported_artifacts": [{"path": item["path"], "kind": item["kind"], "sha256": item["sha256"]} for item in linked_artifacts],
            "checks": {kind: [item["id"] for item in checks] for kind, checks in matching.items()},
            "gaps": gaps,
        })
    denominator = max(total_slots, 1)
    return {
        "schema": ANALYSIS_SCHEMA, "project": project, "head_commit": inventory["head_commit"],
        "trust_level": "caller-reported-unattested",
        "summary": {
            "requirement_count": len(reports),
            "candidate_for_review": status_counts.get("candidate-for-independent-review", 0),
            "incomplete": status_counts.get("incomplete", 0),
            "blocked": status_counts.get("blocked", 0),
            "evidence_slot_coverage_percent": round(covered_slots * 100 / denominator, 2),
            "evidence_slots_covered": covered_slots, "evidence_slots_total": total_slots,
        },
        "requirements": reports,
        "release_decision": "not-certified",
        "release_blockers": [
            "Caller-supplied inventory is not cryptographically attested by a trusted runner.",
            "Independent review and target-specific release qualification are outside this service.",
            "Evidence coverage does not prove behavioral parity with the referenced desktop applications.",
        ],
    }


def _make_plan(request: dict[str, Any], analysis: dict[str, Any]) -> dict[str, Any]:
    req_by_id = {item["id"]: item for item in request["requirements"]}
    report_by_id = {item["id"]: item for item in analysis["requirements"]}
    req_order = _topological_order({item["id"]: item["depends_on"] for item in request["requirements"]}, "requirement graph")
    steps: list[dict[str, Any]] = []
    last_step: dict[str, str | None] = {}
    for req_id in req_order:
        req, report = req_by_id[req_id], report_by_id[req_id]
        previous: list[str] = [last_step[dep] for dep in req["depends_on"] if last_step.get(dep) is not None]
        gaps = {item["code"] for item in report["gaps"]}
        actions: list[tuple[str, str, str]] = []
        if "missing-description" in gaps or "missing-acceptance-criteria" in gaps:
            actions.append(("clarify-specification", "manual", "Confirm observable behavior and acceptance criteria before implementation."))
        if "missing-contract" in gaps:
            actions.append(("generate-contract", "scaffold", "Generate a versioned requirement/operation contract; review its semantics."))
        if "missing-source" in gaps:
            if not req["description"].strip() or not req["acceptance"]:
                actions.append(("defer-implementation-until-specification", "blocked", "Complete the description and acceptance criteria before code generation."))
            elif req["capability_id"] in _CAPABILITY_RECIPES:
                recipe = _CAPABILITY_RECIPES[req["capability_id"]]
                mode = "bounded-adapter" if recipe["maturity"] == "bounded" else "plan-only-adapter"
                actions.append(("generate-adapter", mode, recipe["summary"]))
            else:
                actions.append(("implement-domain-engine", "qualified-generator-or-engineering", "No proven recipe exists; implement a real domain engine and its adapter contract."))
        if "missing-test" in gaps:
            actions.append(("generate-acceptance-tests", "scaffold", "Generate test cases from acceptance criteria; implementation behavior must still be tested."))
        if "missing-docs" in gaps:
            actions.append(("generate-requirement-docs", "scaffold", "Generate traceable documentation from the normalized requirement."))
        if any(code.endswith("-digest") for code in gaps):
            actions.append(("hash-reported-artifacts", "host-scanner-required", "Recompute hashes from confined local files; do not trust caller-supplied digests as verification."))
        for gap in report["gaps"]:
            if gap["code"].startswith("missing-current-passing-"):
                check_kind = gap["code"].removeprefix("missing-current-passing-").removesuffix("-check")
                missing_targets = gap.get("missing_targets", [])
                target_note = ", ".join(missing_targets) if missing_targets else "all applicable targets"
                actions.append((f"verify-{check_kind}", "runner-required", f"Run the check on the current head commit for: {target_note}."))
        if not actions and report["status"] == "candidate-for-independent-review":
            actions.append(("independent-review", "human-review", "Inspect source, test logs, artifact provenance and target qualification."))
        for action, mode, description in actions:
            step_id = f"{req_id}.{action}"
            steps.append({"id": step_id, "requirement_id": req_id, "action": action, "mode": mode,
                          "description": description, "depends_on": list(previous), "effects": [],
                          "automatic_execution": False})
            previous = [step_id]
        last_step[req_id] = previous[-1] if previous else None
    graph = {step["id"]: step["depends_on"] for step in steps}
    order = _topological_order(graph, "repair plan") if graph else []
    return {
        "schema": PLAN_SCHEMA, "plan_id": _digest({"request": request, "analysis": analysis})[:24],
        "project_id": request["project"]["id"], "base_commit": request["inventory"]["head_commit"],
        "execution_policy": "plan-only-no-filesystem-or-process-effects",
        "step_count": len(steps), "steps": steps, "execution_order": order,
    }


def _rpr_adapter(application_name: str, requirement: dict[str, Any]) -> str:
    return (
        f"# Generated bounded adapter for {application_name}.\n"
        f"# Requirement: {requirement['id']} — {requirement['title']}\n"
        "# Calls an existing Content Foundry reference service; no OS authority is granted.\n"
        "make input_path := ask(\"Input JSON payload path: \")\n"
        "make payload := read_json(input_path)\n"
        "make result := app_run(\"content_foundry\", payload)\n"
        "make output_path := ask(\"Output JSON result path: \")\n"
        "make saved := write_json(output_path, result)\n"
        "emit \"Saved bounded adapter result: \" ++ saved\n"
    )


def _scaffold(request: dict[str, Any], analysis: dict[str, Any], plan: dict[str, Any]) -> dict[str, Any]:
    project = request["project"]
    owner = _DOMAIN_OWNERS[project["domain"]]
    requirements_doc = [f"# {project['name']} — requirements", "", f"Application domain: `{project['domain']}`", ""]
    for req in request["requirements"]:
        requirements_doc.extend([f"## {req['id']}: {req['title']}", "", req["description"] or "Specification pending.", ""])
        if req["source_tool_id"]:
            requirements_doc.append(f"Source profile: {req['source_tool_id']} / {req['source_feature_id']}")
        requirements_doc.extend(["", "Acceptance criteria:"])
        requirements_doc.extend([f"- [ ] {item}" for item in req["acceptance"]] or ["- [ ] Define measurable acceptance criteria."])
        if req["depends_on"]:
            requirements_doc.extend(["", "Dependencies: " + ", ".join(f"`{item}`" for item in req["depends_on"])])
        requirements_doc.append("")
    readme = (
        f"# {project['name']}\n\nGenerated application scaffold for the Reaper `{project['domain']}` domain.\n\n"
        "Contains normalized requirements and a deterministic repair plan. Only explicitly registered bounded adapters are generated.\n\n"
        f"- Domain owner: `{owner}`\n- Target platforms: {', '.join(project['targets'])}\n"
        f"- Requirements: {len(request['requirements'])}\n- Maturity: scaffold; no feature parity is claimed.\n"
        "- All files require review and explicit host-side write approval.\n"
    )
    acceptance_matrix = {
        "schema": "reaper.application-forge.acceptance-matrix.v1", "project_id": project["id"],
        "requirements": [{
            "id": req["id"], "source_tool_id": req["source_tool_id"], "source_feature_id": req["source_feature_id"], "acceptance": req["acceptance"],
            "required_artifacts": req["required_artifacts"], "required_checks": req["required_checks"],
            "status": next(row["status"] for row in analysis["requirements"] if row["id"] == req["id"]),
        } for req in request["requirements"]],
        "note": "Acceptance definitions only; no tests have been executed by scaffold generation.",
    }
    files: list[dict[str, str]] = []

    def add_file(path: str, content: str) -> None:
        path = _safe_relative_path(path, "generated artifact path")
        encoded = content.encode("utf-8")
        if len(encoded) > MAX_SINGLE_FILE_BYTES:
            raise ApplicationInputError(f"generated file exceeds {MAX_SINGLE_FILE_BYTES} bytes: {path}")
        files.append({"path": path, "content": content, "sha256": hashlib.sha256(encoded).hexdigest()})

    add_file("README.md", readme)
    add_file("application.json", _canonical({"schema": "reaper.application-project.v1", **project,
             "maturity": "scaffold", "source_domain_owner": owner}) + "\n")
    add_file("requirements.json", _canonical({"schema": REQUEST_SCHEMA, "project": project,
             "requirements": request["requirements"]}) + "\n")
    add_file("docs/requirements.md", "\n".join(requirements_doc).rstrip() + "\n")
    add_file("tests/acceptance-matrix.json", _canonical(acceptance_matrix) + "\n")
    add_file(".reaper/application-forge-evidence.json", _canonical({
        "schema": "reaper.application-forge.evidence.v1",
        "version": 1,
        "artifacts": [],
        "checks": [],
    }) + "\n")
    add_file(".reaper/application-plan.json", _canonical(plan) + "\n")
    recipe_artifacts: list[str] = []
    for req in request["requirements"]:
        recipe = _CAPABILITY_RECIPES.get(req["capability_id"] or "")
        if not recipe or not req["description"].strip() or not req["acceptance"]:
            continue
        req_report = next(row for row in analysis["requirements"] if row["id"] == req["id"])
        if not any(gap["code"] == "missing-source" for gap in req_report["gaps"]):
            continue
        adapter_path, fixture_path = f"src/adapters/{req['id']}.rpr", f"examples/{req['id']}.json"
        add_file(adapter_path, _rpr_adapter(project["name"], req))
        add_file(fixture_path, _canonical(recipe["payload"]) + "\n")
        recipe_artifacts.extend([adapter_path, fixture_path])
    total_bytes = sum(len(item["content"].encode("utf-8")) for item in files)
    if len(files) > MAX_OUTPUT_FILES or total_bytes > MAX_OUTPUT_BYTES:
        raise ApplicationInputError("generated scaffold exceeds output limits")
    return {
        "schema": SCAFFOLD_SCHEMA, "project_id": project["id"], "file_count": len(files),
        "total_bytes": total_bytes,
        "write_policy": "no-write-performed; host must validate paths and require explicit approval",
        "generated_recipe_files": recipe_artifacts, "files": files, "analysis": analysis, "plan": plan,
    }


def _load_source_catalog() -> dict[str, Any]:
    path = Path(__file__).with_name("offline_content_catalog.v1.json")
    try:
        if path.is_symlink() or not path.is_file() or path.stat().st_size > MAX_SOURCE_CATALOG_BYTES:
            raise ApplicationInputError("offline content source catalog is missing, linked or oversized")
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ApplicationInputError(f"cannot load offline content source catalog: {error}") from error
    if not isinstance(value, dict) or value.get("schema") != "reaper.offline-content-source-catalog.v1":
        raise ApplicationInputError("offline content source catalog has an unsupported schema")
    tools = value.get("tools")
    domains = value.get("domains")
    if not isinstance(tools, list) or not isinstance(domains, list):
        raise ApplicationInputError("offline content source catalog is incomplete")
    seen: set[str] = set()
    for item in tools:
        if not isinstance(item, dict):
            raise ApplicationInputError("offline content source catalog contains an invalid tool profile")
        tool_id = item.get("id")
        if not isinstance(tool_id, str) or not _ID_RE.fullmatch(tool_id) or tool_id in seen:
            raise ApplicationInputError("offline content source catalog contains an invalid or duplicate tool id")
        seen.add(tool_id)
        if item.get("domain") not in _SUPPORTED_DOMAINS or not isinstance(item.get("capabilities"), list):
            raise ApplicationInputError(f"offline content source profile {tool_id} is malformed")
        feature_ids: set[str] = set()
        for feature in item["capabilities"]:
            if not isinstance(feature, dict):
                raise ApplicationInputError(f"offline content source profile {tool_id} has an invalid feature")
            feature_id = feature.get("id")
            if not isinstance(feature_id, str) or not _ID_RE.fullmatch(feature_id) or feature_id in feature_ids:
                raise ApplicationInputError(f"offline content source profile {tool_id} has an invalid feature id")
            if not isinstance(feature.get("description"), str) or not feature["description"].strip():
                raise ApplicationInputError(f"offline content source feature {tool_id}.{feature_id} has no description")
            feature_ids.add(feature_id)
    return value


def _decompose(project: dict[str, Any], source_tool_ids: Any = None) -> dict[str, Any]:
    catalog = _load_source_catalog()
    requested = _string_list(source_tool_ids if source_tool_ids is not None else [], "source_tool_ids", maximum=128, item_maximum=64)
    by_id = {item["id"]: item for item in catalog["tools"]}
    if requested:
        unknown = set(requested) - by_id.keys()
        if unknown:
            raise ApplicationInputError(f"unknown source tool profile(s): {', '.join(sorted(unknown))}")
        selected = [by_id[item] for item in requested]
        wrong_domain = [item["id"] for item in selected if item["domain"] != project["domain"]]
        if wrong_domain:
            raise ApplicationInputError(
                f"source tool profiles do not belong to project domain {project['domain']}: {', '.join(wrong_domain)}"
            )
    else:
        selected = [item for item in catalog["tools"] if item["domain"] == project["domain"]]
    if not selected:
        raise ApplicationInputError(f"no source tool profiles are registered for domain {project['domain']}")
    requirements: list[dict[str, Any]] = []
    domain_acceptance = {
        "publish": [
            "A fixture verifies the requested authoring, editing or typesetting behavior.",
            "Supported document/font outputs are validated and retain their declared structure.",
            "The workflow can be completed with a local workspace and preinstalled resources.",
        ],
        "visual": [
            "A fixture verifies the requested image, vector, diagram or CAD operation.",
            "Geometry, color, dimensions and exported-file structure are validated at boundaries.",
            "The project can be reopened without losing the declared editable state.",
        ],
        "audio": [
            "A fixture verifies the requested recording, sequencing, synthesis or DSP behavior.",
            "Audio output has validated format, sample rate, channel layout and bounded duration.",
            "Project and processing state can be reproduced from local assets and settings.",
        ],
        "motion": [
            "A fixture verifies the requested timeline, animation, compositing or rendering behavior.",
            "Frame dimensions, timing, media references and output encoding are validated.",
            "The project can be reopened and rendered reproducibly from local dependencies.",
        ],
        "foundry": [
            "A fixture verifies the requested developer, infrastructure, knowledge or utility operation.",
            "Formats, paths, dependencies and failure cases are validated without implicit network access.",
            "Operations disclose host effects and require explicit permissions for writes or process execution.",
        ],
    }
    for tool in selected:
        for feature in tool["capabilities"]:
            requirements.append({
                "id": f"{tool['id']}.{feature['id']}",
                "title": f"{tool['name']}: {feature.get('name') or feature['description'][:96]}",
                "description": (
                    f"Source tool profile: {tool['name']}. {tool['purpose']} "
                    f"Required functional capability: {feature['description']}"
                ),
                "source_tool_id": tool["id"],
                "source_feature_id": feature["id"],
                "acceptance": list(domain_acceptance[project["domain"]]),
                "priority": "normal",
            })
    source_bytes = _canonical(catalog).encode("utf-8")
    source_catalog_sha256 = hashlib.sha256(source_bytes).hexdigest()
    project = {**project, "source_catalog_sha256": source_catalog_sha256}
    return {
        "schema": "reaper.application-forge.decomposition.v1",
        "project": project,
        "source_catalog_sha256": source_catalog_sha256,
        "source_catalog_provenance": catalog.get("provenance", {}),
        "domain": project["domain"],
        "selected_tools": [{"id": item["id"], "name": item["name"], "capability_count": len(item["capabilities"])} for item in selected],
        "requirement_count": len(requirements),
        "requirements": requirements,
        "follow_on_request": {
            "task": "analyze",
            "project": project,
            "requirements": requirements,
            "inventory": {},
        },
        "notes": [
            "This is requirement decomposition, not implementation or parity evidence.",
            "Each generated requirement must be refined with product-specific acceptance fixtures before release.",
            "No source code, assets, model weights, installers or proprietary application content are copied by this operation.",
        ],
    }


def _catalog() -> dict[str, Any]:
    domains = [{"id": domain, "owner": owner, "profile_version": 1} for domain, owner in _DOMAIN_OWNERS.items()]
    recipes = [{"id": key, "domain": item["domain"], "content_foundry_task": item["task"],
                "maturity": item["maturity"], "summary": item["summary"]}
               for key, item in sorted(_CAPABILITY_RECIPES.items())]
    source_catalog = _load_source_catalog()
    return {
        "schema": CATALOG_SCHEMA, "version": 1, "domains": domains,
        "registered_capability_recipes": recipes,
        "offline_content_source_catalog": source_catalog,
        "generator_boundary": "Requirements, plans, contracts, docs, acceptance matrices and registered adapters only; no arbitrary native engine generation or build/test execution.",
    }


def run(payload: dict[str, Any]) -> dict[str, Any]:
    """Run one bounded Application Forge operation."""
    data = require_object(payload)
    _reject_unknown_keys(data, {"task", "project", "requirements", "inventory", "source_tool_ids"}, "request")
    task = data.get("task", "analyze")
    if task == "catalog":
        if "source_tool_ids" in data:
            raise ApplicationInputError("source_tool_ids is only valid for decompose")
        return _catalog()
    if task == "decompose":
        project = _project_record(data.get("project"))
        return _decompose(project, data.get("source_tool_ids"))
    if "source_tool_ids" in data:
        raise ApplicationInputError("source_tool_ids is only valid for decompose")
    if task not in {"analyze", "plan", "scaffold"}:
        raise ApplicationInputError("task must be catalog, decompose, analyze, plan or scaffold")
    project = _project_record(data.get("project"))
    requirements = _requirements(data.get("requirements"), project["domain"], project["targets"])
    _validate_source_traceability(project, requirements)
    inventory = _inventory(data.get("inventory", {}), {item["id"] for item in requirements})
    normalized = {"schema": REQUEST_SCHEMA, "project": project, "requirements": requirements, "inventory": inventory}
    analysis = _analyze(normalized)
    if task == "analyze":
        return analysis
    plan = _make_plan(normalized, analysis)
    if task == "plan":
        return {"schema": PLAN_SCHEMA, "analysis": analysis, "plan": plan}
    return _scaffold(normalized, analysis, plan)
