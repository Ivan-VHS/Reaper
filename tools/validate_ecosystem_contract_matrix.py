#!/usr/bin/env python3
"""Validate the pinned cross-project contract matrix without third-party packages."""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
MATRIX_PATH = ROOT / "federation" / "ecosystem-contract-matrix.v1.json"
HEX_SHA = re.compile(r"^(?:[0-9a-f]{40}|[0-9a-f]{64})$")
REPO_PATH = re.compile(r"^(?!/)(?!.*(?:^|/)\.\.(?:/|$))[A-Za-z0-9_.@+-]+(?:/[A-Za-z0-9_.@+-]+)*$")


class ContractError(ValueError):
    pass


def _require(condition: bool, message: str) -> None:
    if not condition:
        raise ContractError(message)


def load_matrix(path: Path = MATRIX_PATH) -> dict[str, Any]:
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ContractError(f"cannot load matrix: {exc}") from exc
    _require(isinstance(data, dict), "matrix root must be an object")
    return data


def validate_matrix(data: dict[str, Any]) -> list[str]:
    errors: list[str] = []
    try:
        _require(data.get("schema") == "ivhs.ecosystem-contract-matrix.v1", "unsupported matrix schema")
        _require(data.get("version") == "1.0.0", "unsupported matrix version")
        _require(data.get("coordinator", {}).get("project_id") == "reaper", "Reaper must remain the coordinator")
        _require(data.get("coordinator", {}).get("repository") == "Ivan-VHS/Reaper", "coordinator repository mismatch")

        repositories = data.get("repositories")
        _require(isinstance(repositories, list) and len(repositories) >= 11, "expected all 11 ecosystem repositories")
        by_id: dict[str, dict[str, Any]] = {}
        names: set[str] = set()
        for item in repositories:
            _require(isinstance(item, dict), "repository entries must be objects")
            repo_id = item.get("id")
            name = item.get("repository")
            _require(isinstance(repo_id, str) and repo_id not in by_id, f"duplicate or invalid project id: {repo_id}")
            _require(isinstance(name, str) and name not in names, f"duplicate or invalid repository name: {name}")
            by_id[repo_id] = item
            names.add(name)
            revision = item.get("source_revision", "")
            object_format = item.get("object_format")
            _require(bool(HEX_SHA.fullmatch(revision)), f"{repo_id}: invalid immutable source revision")
            expected_len = 40 if object_format == "sha1" else 64 if object_format == "sha256" else 0
            _require(len(revision) == expected_len, f"{repo_id}: Git object format does not match pin length")
            _require(item.get("default_branch") == "main", f"{repo_id}: unexpected default branch")
            _require(item.get("security_coverage") in {"independent", "partial", "gap"}, f"{repo_id}: invalid security coverage state")
            if item.get("security_coverage") == "gap":
                _require(bool(item.get("security_gap")), f"{repo_id}: security gap must be explicit")
            for field in ("contract_artifacts", "independent_gates"):
                paths = item.get(field, [])
                _require(isinstance(paths, list), f"{repo_id}: {field} must be an array")
                for value in paths:
                    _require(isinstance(value, str) and REPO_PATH.fullmatch(value), f"{repo_id}: unsafe path in {field}: {value!r}")
            for gate in item.get("independent_gates", []):
                _require(gate.startswith(".github/workflows/"), f"{repo_id}: gate is not a workflow path: {gate}")

        required_ids = {"reaper", "pytyliki", "oplague", "ventusample", "dak", "kaskad", "ynifed", "memento", "sam", "kungen", "ponble"}
        _require(set(by_id) == required_ids, "repository inventory differs from the approved ecosystem set")

        interfaces = data.get("interfaces", [])
        _require(isinstance(interfaces, list) and len(interfaces) >= 5, "explicit cross-project interfaces are required")
        interface_ids: set[str] = set()
        allowed_interface_status = {"implemented_interop", "partial_host_stub", "adapter_required", "specified_only", "evidence_only"}
        for interface in interfaces:
            iid = interface.get("id")
            _require(isinstance(iid, str) and iid not in interface_ids, f"duplicate interface id: {iid}")
            interface_ids.add(iid)
            _require(interface.get("producer") in by_id, f"{iid}: unknown producer")
            _require(interface.get("consumer") in by_id, f"{iid}: unknown consumer")
            _require(interface.get("producer") != interface.get("consumer"), f"{iid}: producer and consumer must differ")
            _require(interface.get("status") in allowed_interface_status, f"{iid}: invalid interface status")
            _require(bool(interface.get("version")) and bool(interface.get("contract")), f"{iid}: contract identity/version is required")
            artifacts = interface.get("artifacts", [])
            _require(isinstance(artifacts, list) and artifacts, f"{iid}: interface artifacts are required")
            for artifact in artifacts:
                _require(artifact.get("repository") in by_id, f"{iid}: artifact references unknown repository")
                _require(REPO_PATH.fullmatch(artifact.get("path", "")) is not None, f"{iid}: unsafe artifact path")
        profiles = data.get("abi_profiles", [])
        profile_ids: set[str] = set()
        for profile in profiles:
            pid = profile.get("id")
            _require(isinstance(pid, str) and pid not in profile_ids, f"duplicate ABI profile: {pid}")
            profile_ids.add(pid)
            _require(profile.get("owner") in by_id, f"{pid}: unknown ABI owner")
            _require(REPO_PATH.fullmatch(profile.get("contract_path", "")) is not None, f"{pid}: unsafe contract path")
        compatibility = data.get("compatibility_rules", [])
        for rule in compatibility:
            _require(rule.get("left") in profile_ids and rule.get("right") in profile_ids, "compatibility rule references an unknown ABI")
            if rule.get("direct_binary_compatibility") is False:
                _require(rule.get("adapter_required") is True, "non-compatible ABIs must require an adapter")
                _require(bool(rule.get("reason")), "non-compatible ABIs need a reason")

        for rule in data.get("compatibility_rules", []):
            if rule.get("direct_binary_compatibility") is False:
                _require(rule.get("adapter_required") is True, "non-compatible ABIs must require an adapter")
        capacity = data.get("capacity_audit", {})
        _require(isinstance(capacity.get("hardware_and_abi_facts"), list), "hardware facts must be an array")
        _require(isinstance(capacity.get("implementation_limits_on_pinned_main"), list), "implementation limits must be an array")
        for fact in capacity["hardware_and_abi_facts"]:
            _require(bool(fact.get("id")) and ("value" in fact or "minimum" in fact), "hardware fact must identify a measured architectural value")
        for limit in capacity["implementation_limits_on_pinned_main"]:
            _require(limit.get("is_isa_limit") is False, f"{limit.get('id')}: implementation cap must not masquerade as ISA limit")
            _require(bool(limit.get("expansion_gate")), f"{limit.get('id')}: implementation cap needs an expansion gate")
        pending = capacity.get("pending_expansion", {})
        _require(pending.get("repository") == "pytyliki", "capacity expansion owner must be Pytyliki")
        _require(pending.get("status") == "proposed_not_yet_merged", "unmerged capacity changes must not be marked complete")

        repro = data.get("reproducibility_profiles", [])
        _require(isinstance(repro, list) and repro, "reproducibility profiles are required")
        for item in repro:
            _require(item.get("repository") in by_id, "reproducibility profile references unknown repository")
            _require(REPO_PATH.fullmatch(item.get("fixture", "")) is not None, "unsafe reproducibility fixture path")
    except ContractError as exc:
        errors.append(str(exc))
    return errors


def _read_peer_roots(path: Path | None) -> dict[str, Path]:
    roots: dict[str, Path] = {}
    if path is None:
        return roots
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        project_id, value = line.split("\t", 1)
        roots[project_id] = Path(value)
    return roots


def validate_workspace(
    data: dict[str, Any],
    self_root: Path,
    peer_roots: dict[str, Path],
    verify_revisions: bool = False,
) -> list[str]:
    errors: list[str] = []
    for project in data["repositories"]:
        project_id = project["id"]
        root = self_root if project_id == "reaper" else peer_roots.get(project_id)
        if root is None:
            errors.append(f"{project_id}: peer checkout is missing")
            continue
        if not root.is_dir():
            errors.append(f"{project_id}: checkout directory does not exist: {root}")
            continue
        if verify_revisions:
            try:
                result = subprocess.run(
                    ["git", "-C", str(root), "rev-parse", "HEAD"],
                    check=True,
                    capture_output=True,
                    text=True,
                )
            except (OSError, subprocess.CalledProcessError) as exc:
                errors.append(f"{project_id}: cannot read Git revision: {exc}")
            else:
                if project_id != "reaper" and result.stdout.strip() != project["source_revision"]:
                    errors.append(
                        f"{project_id}: pinned revision mismatch; expected {project['source_revision']}, "
                        f"observed {result.stdout.strip()}"
                    )
                if project_id != "reaper":
                    fmt = subprocess.run(
                        ["git", "-C", str(root), "rev-parse", "--show-object-format"],
                        check=True,
                        capture_output=True,
                        text=True,
                    ).stdout.strip()
                    if fmt != project["object_format"]:
                        errors.append(f"{project_id}: object format mismatch ({fmt})")
        for rel in project["contract_artifacts"] + project["independent_gates"]:
            target = root / rel
            if not target.is_file():
                errors.append(f"{project_id}: required contract artifact is missing: {rel}")
    for interface in data.get("interfaces", []):
        for artifact in interface.get("artifacts", []):
            project_id = artifact["repository"]
            root = self_root if project_id == "reaper" else peer_roots.get(project_id)
            if root is None:
                continue
            target = root / artifact["path"]
            if not target.is_file():
                errors.append(f"{interface['id']}: missing {project_id} artifact: {artifact['path']}")
    for profile in data.get("abi_profiles", []):
        project_id = profile["owner"]
        root = self_root if project_id == "reaper" else peer_roots.get(project_id)
        if root is not None and not (root / profile["contract_path"]).is_file():
            errors.append(f"{profile['id']}: ABI contract file is missing: {profile['contract_path']}")
    return errors


def print_checkouts(data: dict[str, Any]) -> None:
    for project in data["repositories"]:
        if project["id"] == "reaper":
            continue
        print(
            "\t".join(
                (
                    project["id"],
                    project["repository"],
                    project["default_branch"],
                    project["source_revision"],
                )
            )
        )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--matrix", type=Path, default=MATRIX_PATH)
    parser.add_argument("--self-root", type=Path, default=ROOT)
    parser.add_argument("--peer-roots-file", type=Path)
    parser.add_argument("--verify-revisions", action="store_true")
    parser.add_argument("--print-checkouts", action="store_true")
    args = parser.parse_args()

    try:
        data = load_matrix(args.matrix)
        errors = validate_matrix(data)
        if errors:
            raise ContractError("; ".join(errors))
        if args.print_checkouts:
            print_checkouts(data)
            return 0
        peer_roots = _read_peer_roots(args.peer_roots_file)
        workspace_errors = validate_workspace(
            data, args.self_root, peer_roots, verify_revisions=args.verify_revisions
        )
        if workspace_errors:
            raise ContractError("; ".join(workspace_errors))
    except (ContractError, OSError, ValueError) as exc:
        print(f"ECOSYSTEM_CONTRACT_MATRIX:FAIL: {exc}", file=sys.stderr)
        return 1

    print(
        "ECOSYSTEM_CONTRACT_MATRIX:PASS "
        f"repositories={len(data['repositories'])} "
        f"abi_profiles={len(data['abi_profiles'])} "
        f"interfaces={len(data['interfaces'])} "
        f"peer_snapshots={len(data['repositories']) - 1}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
