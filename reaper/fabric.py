"""Concurrent, manifest-driven execution for the VHS Polyglot Fabric."""
from __future__ import annotations

import argparse
import concurrent.futures
import json
import os
import re
import shutil
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

SCHEMA = "vhs.polyglot-fabric.v1"
TASK_ID = re.compile(r"^[a-z0-9][a-z0-9._-]{0,63}$")
RUNTIMES = {"native", "python", "node", "rust", "dotnet", "swift", "php", "erlang", "haskell", "kotlin", "zig", "shell"}


class FabricError(ValueError):
    """Invalid manifest or task request."""


def now() -> str:
    return datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z")


def inside(root: Path, value: str) -> Path:
    path = Path(value)
    if path.is_absolute():
        raise FabricError(f"path must be relative: {value}")
    resolved = (root / path).resolve()
    try:
        resolved.relative_to(root.resolve())
    except ValueError as error:
        raise FabricError(f"path escapes repository root: {value}") from error
    return resolved


def load_manifest(path: str) -> tuple[dict[str, Any], Path]:
    manifest_path = Path(path).expanduser().resolve()
    try:
        data = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise FabricError(f"cannot read manifest: {error}") from error
    if not isinstance(data, dict) or data.get("schema") != SCHEMA:
        raise FabricError(f"manifest schema must be {SCHEMA}")
    if not isinstance(data.get("project"), str) or not data["project"].strip():
        raise FabricError("project must be a non-empty string")
    tasks = data.get("tasks")
    if not isinstance(tasks, list) or not tasks:
        raise FabricError("tasks must be a non-empty array")
    parallelism = data.get("parallelism", {})
    if not isinstance(parallelism, dict):
        raise FabricError("parallelism must be an object")
    workers = parallelism.get("max_local_workers", 0)
    if not isinstance(workers, int) or isinstance(workers, bool) or not 0 <= workers <= 64:
        raise FabricError("parallelism.max_local_workers must be between 0 and 64")
    if not isinstance(parallelism.get("fail_fast", False), bool):
        raise FabricError("parallelism.fail_fast must be boolean")

    root = manifest_path.parent.resolve()
    ids: set[str] = set()
    for index, task in enumerate(tasks):
        prefix = f"tasks[{index}]"
        if not isinstance(task, dict):
            raise FabricError(f"{prefix} must be an object")
        task_id = task.get("id")
        if not isinstance(task_id, str) or not TASK_ID.fullmatch(task_id) or task_id in ids:
            raise FabricError(f"{prefix}.id must be unique and use lowercase slug characters")
        ids.add(task_id)
        for field in ("label", "language"):
            if not isinstance(task.get(field), str) or not task[field].strip():
                raise FabricError(f"{prefix}.{field} must be non-empty text")
        if task.get("runtime") not in RUNTIMES:
            raise FabricError(f"{prefix}.runtime is unsupported")
        runner = task.get("runner", "ubuntu-latest")
        if not isinstance(runner, str) or not runner.strip():
            raise FabricError(f"{prefix}.runner must be non-empty text")
        timeout = task.get("timeout_minutes", 20)
        if not isinstance(timeout, int) or isinstance(timeout, bool) or not 1 <= timeout <= 120:
            raise FabricError(f"{prefix}.timeout_minutes must be from 1 to 120")
        workdir = task.get("working_directory", ".")
        if not isinstance(workdir, str):
            raise FabricError(f"{prefix}.working_directory must be text")
        inside(root, workdir)
        commands = task.get("commands")
        if not isinstance(commands, list) or not commands:
            raise FabricError(f"{prefix}.commands must be a non-empty array")
        for command in commands:
            if not isinstance(command, list) or not command or any(
                not isinstance(arg, str) or chr(0) in arg for arg in command
            ):
                raise FabricError(f"{prefix}.commands entries must be argv arrays of strings")
        requires = task.get("requires", [])
        if not isinstance(requires, list) or any(not isinstance(x, str) or not x for x in requires):
            raise FabricError(f"{prefix}.requires must be an executable-name array")
        env = task.get("env", {})
        if not isinstance(env, dict) or any(
            not isinstance(k, str) or not isinstance(v, str) or chr(0) in k + v for k, v in env.items()
        ):
            raise FabricError(f"{prefix}.env must contain string keys and values")
        if not isinstance(task.get("optional", False), bool):
            raise FabricError(f"{prefix}.optional must be boolean")
    return data, root


def run_task(task: dict[str, Any], root: Path, report_dir: Path) -> dict[str, Any]:
    started = time.monotonic()
    started_at = now()
    task_id = task["id"]
    status, code, reason = "passed", 0, ""
    output: list[str] = []
    cwd = inside(root, task.get("working_directory", "."))
    missing = [name for name in task.get("requires", []) if shutil.which(name) is None]
    if missing:
        status, code = ("skipped" if task.get("optional", False) else "blocked"), None
        reason = "missing executables: " + ", ".join(missing)
    else:
        env = os.environ.copy()
        env.update(task.get("env", {}))
        timeout = task.get("timeout_minutes", 20) * 60
        deadline = started + timeout
        for index, command in enumerate(task["commands"], 1):
            try:
                result = subprocess.run(
                    command, cwd=cwd, env=env, stdin=subprocess.DEVNULL,
                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                    text=True, encoding="utf-8", errors="replace",
                    timeout=max(0.1, deadline - time.monotonic()), check=False,
                )
                output.append("$ " + " ".join(command) + "\n" + result.stdout)
                if result.returncode:
                    status, code = "failed", result.returncode
                    reason = f"command {index} exited with status {result.returncode}"
                    break
            except subprocess.TimeoutExpired as error:
                partial = error.stdout or ""
                if isinstance(partial, bytes):
                    partial = partial.decode("utf-8", errors="replace")
                output.append(str(partial) + "\n[timeout]")
                status, code, reason = "failed", 124, f"task exceeded {timeout} seconds"
                break
            except OSError as error:
                status, code, reason = "failed", 127, str(error)
                break

    result = {
        "schema": SCHEMA, "task_id": task_id, "label": task["label"],
        "language": task["language"], "runtime": task["runtime"],
        "status": status, "exit_code": code, "reason": reason,
        "started_at": started_at, "finished_at": now(),
        "duration_ms": round((time.monotonic() - started) * 1000),
        "output": "\n".join(output),
    }
    report_dir.mkdir(parents=True, exist_ok=True)
    (report_dir / f"{task_id}.json").write_text(
        json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
    )
    (report_dir / f"{task_id}.log").write_text(result["output"], encoding="utf-8")
    return result


def summary_markdown(project: str, results: list[dict[str, Any]]) -> str:
    lines = [
        f"## Polyglot Fabric — {project}", "",
        "| Language lane | Runtime | Status | Duration |", "|---|---|---:|---:|",
    ]
    for item in sorted(results, key=lambda row: row.get("task_id", "")):
        lines.append(
            f"| {item.get('label', item.get('task_id', '?'))} "
            f"| {item.get('runtime', '?')} | **{item.get('status', '?').upper()}** "
            f"| {item.get('duration_ms', 0) / 1000:.1f}s |"
        )
        if item.get("reason"):
            lines.append(f"\n> {item.get('task_id', '?')}: {item['reason']}")
    passed = sum(row.get("status") == "passed" for row in results)
    skipped = sum(row.get("status") == "skipped" for row in results)
    failed = len(results) - passed - skipped
    lines.extend(["", f"Totals: {passed} passed · {failed} blocked/failed · {skipped} optional skipped", ""])
    return "\n".join(lines)


def find_task(data: dict[str, Any], task_id: str) -> dict[str, Any]:
    for task in data["tasks"]:
        if task["id"] == task_id:
            return task
    raise FabricError(f"task not found: {task_id}")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="VHS Polyglot Fabric runner")
    parser.add_argument("--manifest", default=".polyglot-fabric.json")
    subs = parser.add_subparsers(dest="action", required=True)
    subs.add_parser("validate")
    subs.add_parser("matrix")
    run_one = subs.add_parser("run-one")
    run_one.add_argument("--task-id", required=True)
    run_one.add_argument("--report-dir", default=".polyglot-fabric-results")
    run = subs.add_parser("run")
    run.add_argument("--workers", type=int, default=0)
    run.add_argument("--report-dir", default=".polyglot-fabric-results")
    report = subs.add_parser("summary")
    report.add_argument("--report-dir", default=".polyglot-fabric-results")
    report.add_argument("--github-step-summary", action="store_true")
    args = parser.parse_args(argv)

    try:
        data, root = load_manifest(args.manifest)
        if args.action == "validate":
            print(f"Valid manifest: {data['project']} ({len(data['tasks'])} language lanes)")
            return 0
        if args.action == "matrix":
            include = [{
                "id": task["id"], "label": task["label"], "language": task["language"],
                "runtime": task["runtime"], "runner": task.get("runner", "ubuntu-latest"),
                "version": task.get("version", ""), "timeout_minutes": task.get("timeout_minutes", 20),
            } for task in data["tasks"]]
            print("matrix=" + json.dumps({"include": include}, separators=(",", ":")))
            return 0
        report_dir = Path(args.report_dir)
        if not report_dir.is_absolute():
            report_dir = root / report_dir
        if args.action == "run-one":
            result = run_task(find_task(data, args.task_id), root, report_dir)
            print(f"{result['task_id']}: {result['status']}")
            if result["output"]:
                print(result["output"])
            return 0 if result["status"] in {"passed", "skipped"} else 1
        if args.action == "run":
            limit = data.get("parallelism", {}).get("max_local_workers", 0)
            workers = args.workers or limit or (os.cpu_count() or 1)
            workers = max(1, min(workers, len(data["tasks"])))
            results = []
            with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as pool:
                futures = [pool.submit(run_task, task, root, report_dir) for task in data["tasks"]]
                for future in concurrent.futures.as_completed(futures):
                    result = future.result()
                    results.append(result)
                    print(f"[{result['status'].upper()}] {result['label']}", flush=True)
            markdown = summary_markdown(data["project"], results)
            (report_dir / "summary.json").write_text(json.dumps({
                "schema": SCHEMA, "project": data["project"],
                "status": "passed" if all(x["status"] in {"passed", "skipped"} for x in results) else "failed",
                "tasks": results,
            }, indent=2) + "\n", encoding="utf-8")
            print(markdown)
            return 0 if all(x["status"] in {"passed", "skipped"} for x in results) else 1
        if args.action == "summary":
            results = []
            if report_dir.exists():
                for path in sorted(report_dir.glob("*.json")):
                    if path.name == "summary.json":
                        continue
                    try:
                        item = json.loads(path.read_text(encoding="utf-8"))
                    except (OSError, json.JSONDecodeError):
                        continue
                    if item.get("schema") == SCHEMA:
                        results.append(item)
            markdown = summary_markdown(data["project"], results)
            print(markdown)
            if args.github_step_summary and os.environ.get("GITHUB_STEP_SUMMARY"):
                with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as stream:
                    stream.write(markdown + "\n")
            return 0 if results and all(x["status"] in {"passed", "skipped"} for x in results) else 1
    except FabricError as error:
        print(f"polyglot-fabric: {error}", file=sys.stderr)
        return 2
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
