#!/usr/bin/env python3
"""Bounded federation runner for the Reaper, Pytyliki and OPlague toolchains."""
from __future__ import annotations

import argparse
import concurrent.futures
import json
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

SCHEMA = "vhs.federation.report.v1"
MANIFEST_SCHEMA = "vhs.component-toolchain.v1"
PROJECTS = ("reaper", "pytyliki", "oplague")
ROOT_MARKERS = {
    "reaper": ("pyproject.toml", "reaper/__init__.py"),
    "pytyliki": ("CMakeLists.txt", "src/processor.c"),
    "oplague": ("Cargo.toml", "crates/oplague-core/Cargo.toml"),
}


class ToolchainError(Exception):
    """A configuration or workspace error."""


def inside(path: Path, root: Path) -> bool:
    try:
        path.resolve().relative_to(root.resolve())
        return True
    except ValueError:
        return False


def find_workspace(explicit: str | None, env_name: str, fallback: Path | None) -> Path | None:
    candidate = explicit or os.environ.get(env_name)
    if candidate:
        return Path(candidate).expanduser().resolve()
    return fallback.resolve() if fallback is not None and fallback.exists() else None


def validate_root(project_id: str, root: Path) -> None:
    if not root.is_dir():
        raise ToolchainError(f"{project_id}: workspace does not exist: {root}")
    missing = [marker for marker in ROOT_MARKERS[project_id] if not (root / marker).exists()]
    if missing:
        raise ToolchainError(
            f"{project_id}: invalid repository root; missing: {', '.join(missing)}"
        )


def load_manifest(project_id: str, root: Path) -> dict[str, Any]:
    path = root / ".vhs" / "toolchain.json"
    if not path.is_file():
        raise ToolchainError(f"{project_id}: manifest not found: {path}")
    try:
        manifest = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ToolchainError(f"{project_id}: cannot read manifest: {exc}") from exc
    if not isinstance(manifest, dict) or manifest.get("schema") != MANIFEST_SCHEMA:
        raise ToolchainError(f"{project_id}: unsupported manifest schema")
    if manifest.get("id") != project_id:
        raise ToolchainError(f"{project_id}: manifest id mismatch")
    stages = manifest.get("stages")
    if not isinstance(stages, list) or not stages:
        raise ToolchainError(f"{project_id}: at least one stage is required")

    seen: set[str] = set()
    for stage in stages:
        if not isinstance(stage, dict):
            raise ToolchainError(f"{project_id}: each stage must be an object")
        stage_id, argv = stage.get("id"), stage.get("argv")
        if not isinstance(stage_id, str) or not stage_id or stage_id in seen:
            raise ToolchainError(f"{project_id}: stage ids must be unique and non-empty")
        seen.add(stage_id)
        if not isinstance(argv, list) or not argv or not all(
            isinstance(item, str) and item for item in argv
        ):
            raise ToolchainError(f"{project_id}/{stage_id}: argv must be a non-empty string array")
        dependencies = stage.get("depends_on", [])
        if not isinstance(dependencies, list) or not all(
            isinstance(item, str) for item in dependencies
        ):
            raise ToolchainError(f"{project_id}/{stage_id}: depends_on must be an array")
        if stage_id in dependencies:
            raise ToolchainError(f"{project_id}/{stage_id}: self-dependency is invalid")
    for stage in stages:
        unknown = set(stage.get("depends_on", [])) - seen
        if unknown:
            raise ToolchainError(
                f"{project_id}/{stage['id']}: unknown dependencies: {', '.join(sorted(unknown))}"
            )
    return manifest


def expand_argv(argv: list[str], root: Path, python: str) -> list[str]:
    values = {
        "root": str(root),
        "python": python,
        "build_dir": str(root / "build" / "vhs-toolchain"),
    }
    result: list[str] = []
    for item in argv:
        try:
            result.append(item.format_map(values))
        except KeyError as exc:
            raise ToolchainError(f"unknown command placeholder: {exc.args[0]}") from exc
    return result


def resolve_cwd(stage: dict[str, Any], root: Path) -> Path:
    relative = stage.get("cwd", ".")
    if not isinstance(relative, str):
        raise ToolchainError("stage cwd must be a relative path")
    candidate = (root / relative).resolve()
    if not inside(candidate, root):
        raise ToolchainError(f"stage cwd escapes repository root: {relative}")
    if not candidate.is_dir():
        raise ToolchainError(f"stage cwd does not exist: {candidate}")
    return candidate


def tail_output(stdout: str, stderr: str, limit: int = 7000) -> str:
    combined = "".join((stdout or "", "\n" if stdout and stderr else "", stderr or ""))
    return combined if len(combined) <= limit else "…[truncated]…\n" + combined[-limit:]


def run_stage(
    project_id: str,
    stage: dict[str, Any],
    root: Path,
    python: str,
    timeout_cap: int,
    dry_run: bool,
    prior: dict[str, dict[str, Any]],
) -> dict[str, Any]:
    stage_id = stage["id"]
    blocked = [
        dep for dep in stage.get("depends_on", [])
        if prior.get(dep, {}).get("status") not in ("passed", "planned")
    ]
    if blocked:
        return {
            "id": stage_id,
            "status": "skipped",
            "reason": f"dependency not passed: {', '.join(blocked)}",
            "duration_seconds": 0.0,
        }

    argv = expand_argv(stage["argv"], root, python)
    cwd = resolve_cwd(stage, root)
    timeout = int(stage.get("timeout_seconds", 600))
    if timeout <= 0:
        raise ToolchainError(f"{project_id}/{stage_id}: timeout must be positive")
    timeout = min(timeout, timeout_cap)
    record: dict[str, Any] = {
        "id": stage_id, "command": argv, "cwd": str(cwd), "timeout_seconds": timeout
    }
    if dry_run:
        record.update(status="planned", duration_seconds=0.0)
        return record

    executable = argv[0]
    available = (
        Path(executable).is_file()
        if os.path.sep in executable or (os.path.altsep and os.path.altsep in executable)
        else shutil.which(executable)
    )
    if not available:
        record.update(
            status="failed", exit_code=127, duration_seconds=0.0,
            output=f"Required executable not found: {executable}",
        )
        return record

    environment = os.environ.copy()
    configured_env = stage.get("env", {})
    if not isinstance(configured_env, dict) or not all(
        isinstance(key, str) and isinstance(value, str)
        for key, value in configured_env.items()
    ):
        raise ToolchainError(f"{project_id}/{stage_id}: env must be string-to-string")
    environment.update(configured_env)
    started = time.perf_counter()
    try:
        completed = subprocess.run(
            argv, cwd=cwd, env=environment, text=True, encoding="utf-8",
            errors="replace", stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            timeout=timeout, check=False, shell=False,
        )
        record.update(
            status="passed" if completed.returncode == 0 else "failed",
            exit_code=completed.returncode,
            duration_seconds=round(time.perf_counter() - started, 3),
            output=tail_output(completed.stdout, completed.stderr),
        )
    except subprocess.TimeoutExpired as exc:
        stdout = exc.stdout.decode("utf-8", "replace") if isinstance(exc.stdout, bytes) else (exc.stdout or "")
        stderr = exc.stderr.decode("utf-8", "replace") if isinstance(exc.stderr, bytes) else (exc.stderr or "")
        record.update(
            status="failed", exit_code=124,
            duration_seconds=round(time.perf_counter() - started, 3),
            output=tail_output(stdout, stderr), reason=f"timed out after {timeout}s",
        )
    except OSError as exc:
        record.update(
            status="failed", exit_code=126,
            duration_seconds=round(time.perf_counter() - started, 3), output=str(exc),
        )
    return record


def run_project(
    project_id: str, root: Path, python: str, timeout_cap: int, dry_run: bool
) -> dict[str, Any]:
    started = time.perf_counter()
    try:
        validate_root(project_id, root)
        manifest = load_manifest(project_id, root)
        results: list[dict[str, Any]] = []
        prior: dict[str, dict[str, Any]] = {}
        for stage in manifest["stages"]:
            item = run_stage(project_id, stage, root, python, timeout_cap, dry_run, prior)
            results.append(item)
            prior[item["id"]] = item
        statuses = {item["status"] for item in results}
        if dry_run:
            status = "planned" if statuses <= {"planned"} else "failed"
        elif "failed" in statuses:
            status = "failed"
        elif "passed" in statuses and statuses <= {"passed", "skipped"}:
            status = "passed"
        else:
            status = "failed"
        return {
            "id": project_id, "name": manifest.get("name", project_id),
            "root": str(root), "status": status,
            "duration_seconds": round(time.perf_counter() - started, 3),
            "stages": results,
        }
    except ToolchainError as exc:
        return {
            "id": project_id, "root": str(root), "status": "failed",
            "duration_seconds": round(time.perf_counter() - started, 3),
            "error": str(exc), "stages": [],
        }


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Federated Reaper / Pytyliki / OPlague verification toolchain"
    )
    parser.add_argument("--reaper", help="path to Reaper repository")
    parser.add_argument("--pytyliki", help="path to Pytyliki repository")
    parser.add_argument("--oplague", help="path to OPlague repository")
    parser.add_argument("--jobs", type=int, default=2, help="maximum concurrent projects (1..3)")
    parser.add_argument("--timeout", type=int, default=1800, help="maximum seconds per stage")
    parser.add_argument("--dry-run", action="store_true", help="validate and print the execution plan")
    parser.add_argument("--json", action="store_true", help="emit the versioned JSON report")
    parser.add_argument("--project", choices=PROJECTS, action="append", help="limit to selected project(s)")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    if not 1 <= args.jobs <= 3:
        raise SystemExit("--jobs must be between 1 and 3")
    if args.timeout <= 0:
        raise SystemExit("--timeout must be positive")

    own_root = Path(__file__).resolve().parents[1]
    roots = {
        "reaper": find_workspace(args.reaper, "REAPER_ROOT", own_root),
        "pytyliki": find_workspace(args.pytyliki, "PYTYLIKI_ROOT", own_root.parent / "Pytyliki"),
        "oplague": find_workspace(args.oplague, "OPLAGUE_ROOT", own_root.parent / "OPlague"),
    }
    selected = args.project or list(PROJECTS)
    report: dict[str, Any] = {
        "schema": SCHEMA, "tool": "VHS Federated Toolchain", "tool_version": "1.0.0",
        "mode": "plan" if args.dry_run else "verify",
        "started_at_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "python": sys.version.split()[0], "parallel_projects": args.jobs, "projects": [],
    }

    def execute(project_id: str) -> dict[str, Any]:
        root = roots[project_id]
        if root is None:
            return {
                "id": project_id, "status": "failed", "duration_seconds": 0.0,
                "error": (
                    f"workspace not supplied; pass --{project_id} or set "
                    f"{project_id.upper()}_ROOT"
                ),
                "stages": [],
            }
        return run_project(project_id, root, sys.executable, args.timeout, args.dry_run)

    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as executor:
        futures = {project: executor.submit(execute, project) for project in selected}
        for project in selected:
            report["projects"].append(futures[project].result())

    statuses = {project["status"] for project in report["projects"]}
    report["status"] = (
        "planned" if args.dry_run
        else ("passed" if statuses == {"passed"} else "failed")
    )
    report["duration_seconds"] = round(
        sum(project.get("duration_seconds", 0.0) for project in report["projects"]), 3
    )

    if args.json:
        print(json.dumps(report, ensure_ascii=False, indent=2))
    else:
        print(f"{report['tool']} {report['tool_version']} — {report['mode']}")
        for project in report["projects"]:
            print(f"\n[{project['status'].upper()}] {project['id']} ({project.get('duration_seconds', 0):.3f}s)")
            if project.get("error"):
                print(f"  {project['error']}")
            for stage in project.get("stages", []):
                print(f"  {stage['status'].upper():8} {stage['id']} ({stage.get('duration_seconds', 0):.3f}s)")
                if stage.get("reason"):
                    print(f"           {stage['reason']}")
                if stage.get("status") == "failed" and stage.get("output"):
                    print(stage["output"])
        print(f"\nOVERALL: {report['status'].upper()}")
    return 0 if report["status"] in ("passed", "planned") else 1


if __name__ == "__main__":
    raise SystemExit(main())
