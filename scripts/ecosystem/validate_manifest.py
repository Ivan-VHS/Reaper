#!/usr/bin/env python3
"""Validate the pinned Ivan-VHS cross-repository release manifest (stdlib only)."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path, PurePosixPath

MANIFEST_SCHEMA = "ivan-vhs.ecosystem-manifest.v1"
COMPONENT_SCHEMA = "ivan-vhs.ecosystem-component.v1"
SHA_RE = re.compile(r"^[0-9a-f]{40}$")
SEMVER_RE = re.compile(r"^[0-9]+\.[0-9]+\.[0-9]+$")
REPO_RE = re.compile(r"^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$")


def safe_repo_path(value: object) -> bool:
    if not isinstance(value, str) or not value:
        return False
    path = PurePosixPath(value)
    return not path.is_absolute() and all(part not in ("", ".", "..") for part in path.parts)


def validate_manifest(data: dict) -> list[str]:
    errors: list[str] = []
    if not isinstance(data, dict):
        return ["manifest must be a JSON object"]
    if data.get("schema_version") != MANIFEST_SCHEMA:
        errors.append(f"schema_version must be {MANIFEST_SCHEMA}")
    if not isinstance(data.get("ecosystem_id"), str) or not data["ecosystem_id"]:
        errors.append("ecosystem_id is required")
    if not isinstance(data.get("ecosystem_version"), str) or not SEMVER_RE.fullmatch(data["ecosystem_version"]):
        errors.append("ecosystem_version must be semantic X.Y.Z")
    runtime = data.get("runtime")
    if not isinstance(runtime, dict):
        errors.append("runtime must be an object")
        runtime = {}
    runtime_repo = runtime.get("repository", "")
    runtime_ref = runtime.get("ref", "")
    if not isinstance(runtime_repo, str) or not REPO_RE.fullmatch(runtime_repo):
        errors.append("runtime.repository must be owner/repository")
    if not isinstance(runtime_ref, str) or not SHA_RE.fullmatch(runtime_ref):
        errors.append("runtime.ref must be a full immutable 40-character commit SHA")
    if not isinstance(data.get("runtime_contract"), str) or not data["runtime_contract"]:
        errors.append("runtime_contract is required")
    iconography = data.get("iconography")
    if not isinstance(iconography, dict) or iconography.get("name") != "MORA" or iconography.get("version") != 1:
        errors.append("iconography must pin MORA iconography v1")
    elif not safe_repo_path(iconography.get("sprite")):
        errors.append("iconography.sprite must be a safe repository-relative path")
    design = data.get("design_system")
    if not isinstance(design, dict) or design.get("name") != "MORA" or design.get("version") != 3 or design.get("manifest") != "Future Dirty Swag & Uptown Bounce 2026":
        errors.append("design_system must pin the MORA v3 Future Dirty Swag & Uptown Bounce 2026 contract")

    policy = data.get("release_policy")
    if not isinstance(policy, dict):
        errors.append("release_policy must be an object")
    else:
        if policy.get("require_all_components") is not True:
            errors.append("release_policy.require_all_components must be true")
        if policy.get("allow_mutable_refs") is not False:
            errors.append("release_policy.allow_mutable_refs must be false")
        if policy.get("auto_publish") is not False:
            errors.append("release_policy.auto_publish must be false")

    components = data.get("components")
    if not isinstance(components, list) or not components:
        errors.append("components must be a non-empty array")
        return errors

    ids: set[str] = set()
    repositories: set[str] = set()
    for index, item in enumerate(components):
        prefix = f"components[{index}]"
        if not isinstance(item, dict):
            errors.append(f"{prefix} must be an object")
            continue
        component_id = item.get("id")
        repository = item.get("repository")
        ref = item.get("ref")
        if not isinstance(component_id, str) or not component_id:
            errors.append(f"{prefix}.id is required")
        elif component_id in ids:
            errors.append(f"duplicate component id: {component_id}")
        else:
            ids.add(component_id)
        if not isinstance(repository, str) or not REPO_RE.fullmatch(repository):
            errors.append(f"{prefix}.repository must be owner/repository")
        elif repository in repositories:
            errors.append(f"duplicate repository entry: {repository}")
        else:
            repositories.add(repository)
        if ref == "self":
            if repository != runtime_repo:
                errors.append(f"{prefix}: only the runtime repository may use ref=self")
        elif not isinstance(ref, str) or not SHA_RE.fullmatch(ref):
            errors.append(f"{prefix}.ref must be a full immutable commit SHA or self for the runtime repository")
        if not isinstance(item.get("component_version"), str) or not SEMVER_RE.fullmatch(item["component_version"]):
            errors.append(f"{prefix}.component_version must be semantic X.Y.Z")
        if item.get("compatibility_profile") != data.get("runtime_contract"):
            errors.append(f"{prefix}.compatibility_profile must match runtime_contract")
        if item.get("design_system_version") != 3:
            errors.append(f"{prefix}.design_system_version must be MORA v3")
        if item.get("iconography_version") != 1:
            errors.append(f"{prefix}.iconography_version must be MORA iconography v1")
        if item.get("release_channel") != "preview":
            errors.append(f"{prefix}.release_channel must be preview")
        if item.get("engine") not in ("default", "vm"):
            errors.append(f"{prefix}.engine must be default or vm")
        if not isinstance(item.get("pass_marker"), str) or not item["pass_marker"]:
            errors.append(f"{prefix}.pass_marker is required")
        for field in ("descriptor", "contract_file", "test_file", "workflow_file", "theme_file", "icon_sprite"):
            if not safe_repo_path(item.get(field)):
                errors.append(f"{prefix}.{field} must be a safe repository-relative path")
        if not isinstance(item.get("requires"), list) or any(not isinstance(x, str) for x in item["requires"]):
            errors.append(f"{prefix}.requires must be an array of component ids")
        elif len(set(item["requires"])) != len(item["requires"]):
            errors.append(f"{prefix}.requires contains duplicates")

    known_ids = {x.get("id") for x in components if isinstance(x, dict) and isinstance(x.get("id"), str)}
    graph: dict[str, list[str]] = {}
    for item in components:
        if not isinstance(item, dict) or not isinstance(item.get("id"), str):
            continue
        component_id = item["id"]
        requires = item.get("requires", [])
        if not isinstance(requires, list):
            continue
        graph[component_id] = []
        for dependency in requires:
            if dependency not in known_ids:
                errors.append(f"{component_id} requires unknown component {dependency}")
            else:
                graph[component_id].append(dependency)

    visiting: set[str] = set()
    visited: set[str] = set()

    def visit(node: str) -> None:
        if node in visiting:
            errors.append(f"dependency cycle detected at {node}")
            return
        if node in visited:
            return
        visiting.add(node)
        for dependency in graph.get(node, []):
            visit(dependency)
        visiting.remove(node)
        visited.add(node)

    for node in graph:
        visit(node)

    self_entries = [x for x in components if isinstance(x, dict) and x.get("ref") == "self"]
    if len(self_entries) != 1:
        errors.append("manifest must contain exactly one ref=self component")
    elif self_entries[0].get("repository") != runtime_repo:
        errors.append("ref=self component must be the runtime repository")
    return errors


def component_entry(data: dict, component_id: str) -> dict:
    for item in data.get("components", []):
        if isinstance(item, dict) and item.get("id") == component_id:
            return item
    raise ValueError(f"component not found in manifest: {component_id}")


def validate_component(data: dict, component_id: str, component_root: Path) -> list[str]:
    errors: list[str] = []
    entry = component_entry(data, component_id)
    descriptor_path = component_root / entry["descriptor"]
    try:
        descriptor = json.loads(descriptor_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return [f"{component_id}: cannot read descriptor {entry['descriptor']}: {exc}"]

    expected_runtime = {
        "repository": data["runtime"]["repository"],
        "ref": "self" if entry["ref"] == "self" else data["runtime"]["ref"],
    }
    expected = {
        "schema_version": COMPONENT_SCHEMA,
        "component_id": entry["id"],
        "repository": entry["repository"],
        "component_version": entry["component_version"],
        "contract": data["runtime_contract"],
        "compatibility_profile": entry["compatibility_profile"],
        "runtime": expected_runtime,
        "requires": entry["requires"],
        "contract_file": entry["contract_file"],
        "test_file": entry["test_file"],
        "workflow_file": entry["workflow_file"],
        "theme_file": entry["theme_file"],
        "design_system_version": entry["design_system_version"],
        "icon_sprite": entry["icon_sprite"],
        "iconography_version": entry["iconography_version"],
        "release_channel": entry["release_channel"],
    }
    for field, wanted in expected.items():
        if descriptor.get(field) != wanted:
            errors.append(f"{component_id}: descriptor field {field} does not match manifest")
    for field in ("contract_file", "test_file", "workflow_file", "theme_file", "icon_sprite"):
        path = entry[field]
        if not safe_repo_path(path) or not (component_root / path).is_file():
            errors.append(f"{component_id}: required file missing or unsafe: {path}")
    workflow_path = component_root / entry["workflow_file"]
    if workflow_path.is_file() and entry["ref"] != "self":
        workflow = workflow_path.read_text(encoding="utf-8")
        if ".ecosystem/component.json" not in workflow:
            errors.append(f"{component_id}: workflow must trigger on .ecosystem/component.json")
        if data["runtime"]["ref"] not in workflow:
            errors.append(f"{component_id}: workflow must pin the shared Reaper runtime commit")
    return errors


def build_matrix(data: dict) -> dict:
    include = []
    for item in data["components"]:
        if item["ref"] == "self":
            continue
        include.append({
            "id": item["id"],
            "repository": item["repository"],
            "ref": item["ref"],
            "contract_file": item["contract_file"],
            "test_file": item["test_file"],
            "theme_file": item["theme_file"],
            "design_system_version": item["design_system_version"],
            "icon_sprite": item["icon_sprite"],
            "iconography_version": item["iconography_version"],
            "pass_marker": item["pass_marker"],
            "engine": item["engine"],
            "runtime_repository": data["runtime"]["repository"],
            "runtime_ref": data["runtime"]["ref"],
        })
    return {"include": include}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", default="ecosystem/manifest.v1.json")
    parser.add_argument("--validate-self", action="store_true")
    parser.add_argument("--component-id")
    parser.add_argument("--component-root", default=".")
    parser.add_argument("--print-matrix", action="store_true")
    parser.add_argument("--write-report")
    args = parser.parse_args()

    manifest_path = Path(args.manifest)
    try:
        raw = manifest_path.read_bytes()
        data = json.loads(raw)
    except (OSError, json.JSONDecodeError) as exc:
        print(f"manifest read failed: {exc}", file=sys.stderr)
        return 2

    errors = validate_manifest(data)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1

    if args.validate_self:
        self_entries = [x for x in data["components"] if x["ref"] == "self"]
        errors.extend(validate_component(data, self_entries[0]["id"], Path(args.component_root)))
    if args.component_id:
        errors.extend(validate_component(data, args.component_id, Path(args.component_root)))
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1

    if args.print_matrix:
        print(json.dumps(build_matrix(data), separators=(",", ":"), sort_keys=True))
    if args.write_report:
        report = {
            "schema_version": "ivan-vhs.ecosystem-readiness.v1",
            "ecosystem_id": data["ecosystem_id"],
            "ecosystem_version": data["ecosystem_version"],
            "release_train": data["release_train"],
            "manifest_sha256": hashlib.sha256(raw).hexdigest(),
            "runtime": data["runtime"],
            "design_system": data["design_system"],
            "iconography": data["iconography"],
            "components": [{"id": x["id"], "repository": x["repository"], "ref": x["ref"], "theme_file": x["theme_file"], "icon_sprite": x["icon_sprite"]} for x in data["components"]],
            "status": "ci-ready",
            "promotion_status": "not-promoted",
            "promotion_requirements": [
                "all-component-prs-merged",
                "manifest-pins-refreshed-to-main-commits",
                "dak-global-release-audit-passed",
                "human-approval",
            ],
        }
        Path(args.write_report).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    if args.validate_self:
        print("ECOSYSTEM_SELF_COMPONENT:PASS")
    if args.component_id:
        print(f"ECOSYSTEM_COMPONENT:{args.component_id}:PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
