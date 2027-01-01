#!/usr/bin/env python3
"""OmniRepo: plan one task into mandatory repository-native work packages."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_MANIFEST = ROOT / "ecosystem" / "github_fleet.v1.json"
TASK_ID_RE = re.compile(r"^[a-z0-9][a-z0-9._-]{2,63}$")
SHA_RE = re.compile(r"^[0-9a-f]{40,64}$")


def load_json(path: Path) -> Any:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except OSError as exc:
        raise ValueError(f"cannot read {path}: {exc}") from exc
    except json.JSONDecodeError as exc:
        raise ValueError(f"invalid JSON in {path}:{exc.lineno}:{exc.colno}: {exc.msg}") from exc


def non_empty(value: Any) -> bool:
    return isinstance(value, str) and bool(value.strip())


def validate_portfolio(manifest: Any) -> list[str]:
    errors: list[str] = []
    if not isinstance(manifest, dict):
        return ["fleet manifest root must be an object"]
    contract = manifest.get("omni_repo")
    if not isinstance(contract, dict):
        return ["omni_repo contract is missing"]
    if contract.get("schema") != "ivhs.omni-repo-program.v1":
        errors.append("unsupported OmniRepo program schema")
    if contract.get("version") != "1.0.0":
        errors.append("OmniRepo program version must be 1.0.0")
    roster_size = contract.get("roster_size")
    if isinstance(roster_size, bool) or not isinstance(roster_size, int) or roster_size != 13:
        errors.append("OmniRepo roster_size must be exactly 13")
        roster_size = 13
    if contract.get("participation_mode") != "mandatory_all_repositories":
        errors.append("participation_mode must be mandatory_all_repositories")
    if contract.get("every_task_requires_local_contribution") is not True:
        errors.append("every task must require a local contribution in every repository")
    forbidden = contract.get("exclusion_outcomes_forbidden")
    if not isinstance(forbidden, list) or not {"not_applicable", "skip", "out_of_scope"}.issubset(set(forbidden)):
        errors.append("exclusion outcomes must forbid not_applicable, skip and out_of_scope")
    for field in ("planner", "dispatch_actuator", "plan_schema", "task_package_schema", "completion_receipt_schema", "enforcement"):
        if not non_empty(contract.get(field)):
            errors.append(f"omni_repo.{field} must be non-empty")
    outputs = contract.get("minimum_deliverables")
    if not isinstance(outputs, list) or len(outputs) < 5 or any(not non_empty(item) for item in outputs):
        errors.append("omni_repo.minimum_deliverables must contain at least five concrete outputs")

    repositories = manifest.get("repositories")
    if not isinstance(repositories, list) or not repositories:
        return errors + ["repositories must be a non-empty array"]
    if len(repositories) != roster_size:
        errors.append(f"roster mismatch: contract says {roster_size}, manifest contains {len(repositories)}")
    seen_ids: set[str] = set()
    seen_names: set[str] = set()
    for index, item in enumerate(repositories):
        label = f"repositories[{index}]"
        if not isinstance(item, dict):
            errors.append(f"{label} must be an object")
            continue
        repo_id = item.get("id")
        full_name = item.get("repository")
        if not non_empty(repo_id):
            errors.append(f"{label}.id must be non-empty")
        elif repo_id in seen_ids:
            errors.append(f"duplicate repository id: {repo_id}")
        else:
            seen_ids.add(repo_id)
        if not non_empty(full_name) or "/" not in full_name:
            errors.append(f"{label}.repository must use owner/name form")
        elif full_name.casefold() in seen_names:
            errors.append(f"duplicate repository name: {full_name}")
        else:
            seen_names.add(full_name.casefold())
            if not full_name.startswith("Ivan-VHS/"):
                errors.append(f"{label}.repository must belong to Ivan-VHS")
        if item.get("default_branch") != "main":
            errors.append(f"{label}.default_branch must be main")
        if not non_empty(item.get("name")) or not non_empty(item.get("role")) or not non_empty(item.get("native_authority")):
            errors.append(f"{label} requires name, role and native_authority")
        if not non_empty(item.get("head_sha")) or not SHA_RE.fullmatch(item.get("head_sha", "")):
            errors.append(f"{label}.head_sha must be a 40-64 character lowercase Git object id")
        adapter = item.get("task_adapter")
        if not isinstance(adapter, dict):
            errors.append(f"{label}.task_adapter is required")
            continue
        for field in ("role", "task_translation"):
            if not non_empty(adapter.get(field)):
                errors.append(f"{label}.task_adapter.{field} must be non-empty")
        for field in ("owned_capabilities", "expected_outputs"):
            values = adapter.get(field)
            if not isinstance(values, list) or not values or any(not non_empty(value) for value in values):
                errors.append(f"{label}.task_adapter.{field} must be a non-empty string array")
        if isinstance(adapter.get("expected_outputs"), list) and len(adapter["expected_outputs"]) < 5:
            errors.append(f"{label}.task_adapter.expected_outputs must contain at least five outputs")
    if "reaper" not in seen_ids or "sam" not in seen_ids:
        errors.append("the portfolio must include both Reaper planner and SAM dispatch actuator")
    return errors


def normalize_acceptance(values: list[str]) -> list[str]:
    criteria = [line.strip().lstrip("-* ").strip() for value in values for line in value.splitlines() if line.strip()]
    baseline = [
        "This repository delivers a substantive local contribution through its registered workstream.",
        "The local contribution is connected to the task through a versioned contract or explicit interface.",
        "Automated or reproducible verification and an evidence record accompany the contribution.",
    ]
    for item in baseline:
        if item not in criteria:
            criteria.append(item)
    return criteria


def derive_task_id(title: str, summary: str) -> str:
    slug = re.sub(r"[^a-z0-9]+", "-", title.lower()).strip("-")[:28] or "portfolio-task"
    digest = hashlib.sha256((title + "\n" + summary).encode("utf-8")).hexdigest()[:12]
    return f"{slug}-{digest}"


def build_plan(manifest: dict[str, Any], *, task_id: str | None, title: str, summary: str, acceptance: list[str]) -> dict[str, Any]:
    errors = validate_portfolio(manifest)
    if errors:
        raise ValueError("portfolio validation failed:\n- " + "\n- ".join(errors))
    if not non_empty(title) or not non_empty(summary):
        raise ValueError("task title and summary are required")
    resolved_id = task_id or derive_task_id(title, summary)
    if not TASK_ID_RE.fullmatch(resolved_id):
        raise ValueError("task_id must be 3-64 lowercase letters, digits, dots, underscores or hyphens")
    criteria = normalize_acceptance(acceptance)
    contract = manifest["omni_repo"]
    packages: list[dict[str, Any]] = []
    for item in manifest["repositories"]:
        adapter = item["task_adapter"]
        packages.append({
            "schema": contract["task_package_schema"],
            "task_id": resolved_id,
            "repository": item["repository"],
            "portfolio_count": contract["roster_size"],
            "role": adapter["role"],
            "task_translation": adapter["task_translation"],
            "owned_capabilities": adapter["owned_capabilities"],
            "deliverables": adapter["expected_outputs"],
            "task": {
                "title": title.strip(),
                "summary": summary.strip(),
                "acceptance_criteria": criteria,
            },
        })
    if len(packages) != contract["roster_size"]:
        raise ValueError("planner produced an incomplete portfolio; refusing to emit a partial plan")
    return {
        "schema": contract["plan_schema"],
        "program": "OmniRepo",
        "version": contract["version"],
        "task_id": resolved_id,
        "portfolio_count": contract["roster_size"],
        "participation_required": True,
        "exclusion_outcomes_forbidden": contract["exclusion_outcomes_forbidden"],
        "task": {
            "title": title.strip(),
            "summary": summary.strip(),
            "acceptance_criteria": criteria,
        },
        "work_packages": packages,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Validate the full portfolio and produce one task package per repository.")
    sub = parser.add_subparsers(dest="command", required=True)
    validate_parser = sub.add_parser("validate", help="validate the 13-repository OmniRepo contract")
    validate_parser.add_argument("--manifest", type=Path, default=DEFAULT_MANIFEST)
    plan_parser = sub.add_parser("plan", help="generate a complete 13-repository task plan")
    plan_parser.add_argument("--manifest", type=Path, default=DEFAULT_MANIFEST)
    plan_parser.add_argument("--task-id")
    plan_parser.add_argument("--title", required=True)
    plan_parser.add_argument("--summary", required=True)
    plan_parser.add_argument("--acceptance", action="append", default=[])
    plan_parser.add_argument("--output", type=Path, default=Path("omni_repo_task_plan.json"))
    args = parser.parse_args(argv)
    try:
        manifest = load_json(args.manifest)
        errors = validate_portfolio(manifest)
        if errors:
            for error in errors:
                print(f"ERROR: {error}")
            print(f"OMNIREPO: FAIL ({len(errors)} error(s))")
            return 1
        if args.command == "validate":
            print("OMNIREPO: PASS | repositories=13 | participation=mandatory | exclusion=forbidden")
            return 0
        plan = build_plan(
            manifest,
            task_id=args.task_id,
            title=args.title,
            summary=args.summary,
            acceptance=args.acceptance,
        )
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(plan, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        print(f"OMNIREPO: PLAN CREATED | task={plan['task_id']} | work_packages={len(plan['work_packages'])} | output={args.output}")
        return 0
    except (OSError, ValueError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
