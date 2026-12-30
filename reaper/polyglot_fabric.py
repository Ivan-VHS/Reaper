"""VHS Polyglot Fabric: explicit mixed-language source bundles and parallel task DAGs.

This module schedules existing toolchains; it does not compile or interpret languages
it does not own. Every task uses a fixed argv vector and shell=False.
"""
from __future__ import annotations

import argparse
import concurrent.futures
import json
import re
import shutil
import subprocess
import sys
import time
from dataclasses import dataclass, replace
from pathlib import Path, PurePosixPath
from typing import Callable, Iterable, Sequence


PROJECT_SCHEMA = "vhs.polyglot-project.v1"
LOOM_HEADER = "#!vhs-loom/1"
MAX_MANIFEST_BYTES = 2_000_000
MAX_LOOM_BYTES = 2_000_000
MAX_LOOM_UNITS = 64
MAX_WORKERS = 32

LANGUAGE_EXTENSIONS: dict[str, frozenset[str]] = {
    "reaper": frozenset({".rpr", ".ka"}),
    "c11": frozenset({".c", ".h"}),
    "c17": frozenset({".c", ".h"}),
    "cpp": frozenset({".cc", ".cpp", ".cxx", ".hh", ".hpp", ".hxx"}),
    "python": frozenset({".py", ".pyi"}),
    "rust": frozenset({".rs"}),
    "javascript": frozenset({".js", ".jsx", ".mjs", ".cjs"}),
    "typescript": frozenset({".ts", ".tsx"}),
    "go": frozenset({".go"}),
    "csharp": frozenset({".cs"}),
    "java": frozenset({".java"}),
    "kotlin": frozenset({".kt", ".kts"}),
    "swift": frozenset({".swift"}),
    "php": frozenset({".php"}),
    "lua": frozenset({".lua"}),
    "erlang": frozenset({".erl", ".hrl"}),
    "haskell": frozenset({".hs", ".lhs"}),
    "zig": frozenset({".zig"}),
    "sql": frozenset({".sql"}),
    "bash": frozenset({".sh", ".bash"}),
    "assembly": frozenset({".s", ".S", ".asm"}),
    "html": frozenset({".html", ".htm"}),
    "css": frozenset({".css"}),
    "json": frozenset({".json"}),
    "yaml": frozenset({".yaml", ".yml"}),
    "markdown": frozenset({".md", ".markdown"}),
    "opl": frozenset({".opl", ".oplag"}),
    "ptl": frozenset({".ptl"}),
    "slint": frozenset({".slint"}),
    "malbolge": frozenset({".mb"}),
    "glsl": frozenset({".glsl", ".vert", ".frag"}),
}


class FabricError(ValueError):
    """A malformed project contract, task graph or source bundle."""


@dataclass(frozen=True)
class SourceUnit:
    unit_id: str
    language: str
    path: str
    source: str
    start_line: int


@dataclass(frozen=True)
class FabricTask:
    task_id: str
    language: str
    argv: tuple[str, ...]
    cwd: Path
    depends_on: tuple[str, ...]
    outputs: tuple[str, ...]
    timeout_seconds: int


@dataclass(frozen=True)
class TaskResult:
    task_id: str
    status: str
    returncode: int | None = None
    detail: str = ""
    stdout: str = ""
    stderr: str = ""
    duration_seconds: float = 0.0


def _safe_relative_path(value: object, label: str, *, allow_dot: bool = False) -> PurePosixPath:
    if not isinstance(value, str) or not value or "\\" in value or "\x00" in value or ":" in value:
        raise FabricError(f"{label} must be a non-empty relative POSIX path")
    path = PurePosixPath(value)
    if path.is_absolute() or any(part in {"", ".", ".."} for part in path.parts):
        if allow_dot and value == ".":
            return path
        raise FabricError(f"{label} must not be absolute or contain dot segments")
    if path.as_posix() != value:
        raise FabricError(f"{label} is not normalized")
    return path


def _workspace_path(root: Path, relative: str, *, must_exist: bool) -> Path:
    root = root.expanduser().resolve()
    if relative == ".":
        candidate = root
        parts: tuple[str, ...] = ()
    else:
        safe = _safe_relative_path(relative, "workspace path")
        parts = safe.parts
        candidate = root.joinpath(*parts)
    cursor = root
    for part in parts:
        cursor = cursor / part
        if cursor.is_symlink():
            raise FabricError(f"workspace path crosses a symlink: {relative}")
    resolved = candidate.resolve(strict=must_exist)
    try:
        resolved.relative_to(root)
    except ValueError as error:
        raise FabricError(f"workspace path escapes the selected root: {relative}") from error
    if must_exist and not resolved.exists():
        raise FabricError(f"workspace path does not exist: {relative}")
    return resolved


def parse_loom(text: str) -> tuple[SourceUnit, ...]:
    """Parse a .loom container. Each unit is routed to its declared native language."""
    if not isinstance(text, str):
        raise FabricError("loom input must be UTF-8 text")
    if len(text.encode("utf-8")) > MAX_LOOM_BYTES:
        raise FabricError("loom source exceeds the size limit")
    lines = text.split("\n")
    if not lines or lines[0].removesuffix("\r") != LOOM_HEADER:
        raise FabricError(f"loom file must begin with {LOOM_HEADER}")

    units: list[SourceUnit] = []
    current: dict[str, object] | None = None
    body: list[str] = []
    seen_ids: set[str] = set()
    seen_paths: set[str] = set()

    for line_number, raw_line in enumerate(lines[1:], start=2):
        line = raw_line.removesuffix("\r")
        if current is None:
            if not line.strip() or line.startswith("#"):
                continue
            marker = "%%vhs:unit "
            if not line.startswith(marker):
                raise FabricError(f"unexpected content outside a unit at line {line_number}")
            if len(units) >= MAX_LOOM_UNITS:
                raise FabricError("loom file contains too many units")
            try:
                header = json.loads(line[len(marker):])
            except json.JSONDecodeError as error:
                raise FabricError(f"invalid unit header at line {line_number}: {error.msg}") from error
            if not isinstance(header, dict) or set(header) != {"id", "language", "path"}:
                raise FabricError("unit header must contain exactly id, language and path")
            unit_id, language, path = header["id"], header["language"], header["path"]
            if not isinstance(unit_id, str) or not re.fullmatch(r"[a-z][a-z0-9_.-]{0,63}", unit_id):
                raise FabricError("unit id must be a lowercase identifier")
            if not isinstance(language, str) or language not in LANGUAGE_EXTENSIONS:
                raise FabricError(f"unsupported loom language: {language!r}")
            safe_path = _safe_relative_path(path, f"path for unit {unit_id}")
            extension = Path(safe_path.name).suffix.lower()
            if extension not in {item.lower() for item in LANGUAGE_EXTENSIONS[language]}:
                raise FabricError(f"extension {extension!r} does not match language {language!r}")
            path_key = safe_path.as_posix().casefold()
            if unit_id in seen_ids:
                raise FabricError(f"duplicate loom unit id: {unit_id}")
            if path_key in seen_paths:
                raise FabricError(f"duplicate or case-colliding loom output path: {path}")
            seen_ids.add(unit_id)
            seen_paths.add(path_key)
            current = {"id": unit_id, "language": language, "path": safe_path.as_posix(),
                       "start_line": line_number + 1}
            body = []
            continue

        if line == "%%vhs:end":
            source = "\n".join(body)
            if not source.strip():
                raise FabricError(f"loom unit {current['id']} is empty")
            units.append(SourceUnit(
                unit_id=str(current["id"]),
                language=str(current["language"]),
                path=str(current["path"]),
                source=source,
                start_line=int(current["start_line"]),
            ))
            current = None
            body = []
        elif line.startswith("\\%%vhs:"):
            body.append(line[1:])
        elif line.startswith("%%vhs:"):
            raise FabricError(f"nested or unknown loom marker at line {line_number}")
        else:
            body.append(line)

    if current is not None:
        raise FabricError(f"loom unit {current['id']} has no %%vhs:end marker")
    if not units:
        raise FabricError("loom file must contain at least one source unit")
    return tuple(units)


def extract_loom(source_path: Path | str, destination: Path | str, *, overwrite: bool = False) -> tuple[Path, ...]:
    source_file = Path(source_path).expanduser().resolve()
    try:
        text = source_file.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as error:
        raise FabricError(f"cannot read loom source: {error}") from error
    units = parse_loom(text)
    destination_root = Path(destination).expanduser().resolve()
    destination_root.mkdir(parents=True, exist_ok=True)

    targets: list[tuple[SourceUnit, Path]] = []
    for unit in units:
        target = _workspace_path(destination_root, unit.path, must_exist=False)
        if target.exists() and not overwrite:
            raise FabricError(f"refusing to overwrite existing source: {unit.path}")
        targets.append((unit, target))

    for unit, target in targets:
        target.parent.mkdir(parents=True, exist_ok=True)
        resolved_parent = target.parent.resolve()
        try:
            resolved_parent.relative_to(destination_root)
        except ValueError as error:
            raise FabricError(f"output path escapes destination: {unit.path}") from error
        if target.parent.is_symlink() or target.is_symlink():
            raise FabricError(f"output path crosses a symlink: {unit.path}")
        target.write_text(unit.source, encoding="utf-8", newline="\n")
    return tuple(target for _, target in targets)


def _validate_dag(tasks: Sequence[FabricTask]) -> None:
    task_map = {task.task_id: task for task in tasks}
    if len(task_map) != len(tasks):
        raise FabricError("task ids must be unique")
    for task in tasks:
        unknown = set(task.depends_on) - set(task_map)
        if unknown:
            raise FabricError(f"task {task.task_id} references unknown dependencies: {sorted(unknown)}")
        if task.task_id in task.depends_on:
            raise FabricError(f"task {task.task_id} cannot depend on itself")

    visiting: set[str] = set()
    visited: set[str] = set()

    def visit(task_id: str) -> None:
        if task_id in visiting:
            raise FabricError(f"task graph contains a dependency cycle at {task_id}")
        if task_id in visited:
            return
        visiting.add(task_id)
        for dependency in task_map[task_id].depends_on:
            visit(dependency)
        visiting.remove(task_id)
        visited.add(task_id)

    for task_id in sorted(task_map):
        visit(task_id)


def parse_project_manifest(document: object, workspace: Path | str) -> tuple[FabricTask, ...]:
    if not isinstance(document, dict) or document.get("schema") != PROJECT_SCHEMA:
        raise FabricError(f"project manifest schema must be {PROJECT_SCHEMA}")
    root = Path(workspace).expanduser().resolve()
    if not root.is_dir():
        raise FabricError("workspace root must be an existing directory")

    raw_languages = document.get("languages")
    if not isinstance(raw_languages, list):
        raise FabricError("project manifest languages must be an array")
    language_ids: set[str] = set()
    for item in raw_languages:
        if not isinstance(item, dict) or not isinstance(item.get("id"), str):
            raise FabricError("each language surface must declare an id")
        language_id = item["id"]
        if not re.fullmatch(r"[a-z][a-z0-9_.-]{0,63}", language_id) or language_id in language_ids:
            raise FabricError(f"invalid or duplicate language id: {language_id}")
        language_ids.add(language_id)

    raw_tasks = document.get("tasks", [])
    if not isinstance(raw_tasks, list):
        raise FabricError("project manifest tasks must be an array")
    tasks: list[FabricTask] = []
    seen_ids: set[str] = set()
    for item in raw_tasks:
        if not isinstance(item, dict):
            raise FabricError("each task must be an object")
        task_id = item.get("id")
        language = item.get("language")
        argv = item.get("argv")
        if not isinstance(task_id, str) or not re.fullmatch(r"[a-z][a-z0-9_.-]{0,63}", task_id):
            raise FabricError("task id must be a lowercase identifier")
        if task_id in seen_ids:
            raise FabricError(f"duplicate task id: {task_id}")
        seen_ids.add(task_id)
        if not isinstance(language, str) or language not in language_ids:
            raise FabricError(f"task {task_id} uses an undeclared language")
        if not isinstance(argv, list) or not argv or any(not isinstance(arg, str) or not arg for arg in argv):
            raise FabricError(f"task {task_id} argv must be a non-empty string array")
        shell_names = {"sh", "bash", "dash", "zsh", "cmd", "cmd.exe",
                       "powershell", "powershell.exe", "pwsh", "pwsh.exe"}
        shell_flags = {"-c", "-lc", "-cl", "/c", "-command", "-encodedcommand"}
        def executable_name(value: str) -> str:
            return value.replace("\\", "/").rsplit("/", 1)[-1].casefold()
        command_index = 0
        command_name = executable_name(argv[0])
        if command_name in {"env", "env.exe", "sudo", "sudo.exe", "command"}:
            for index, argument in enumerate(argv[1:], start=1):
                if argument.startswith("-") or "=" in argument:
                    continue
                command_index = index
                command_name = executable_name(argument)
                break
        if command_name in shell_names and any(
            argument.casefold() in shell_flags for argument in argv[command_index + 1:]
        ):
            raise FabricError(f"task {task_id} must not pass a shell command string")
        cwd_value = item.get("cwd", ".")
        if not isinstance(cwd_value, str):
            raise FabricError(f"task {task_id} cwd must be a relative path")
        cwd_path = _workspace_path(root, cwd_value, must_exist=True)
        if not cwd_path.is_dir():
            raise FabricError(f"task {task_id} cwd must be a directory")
        raw_deps = item.get("depends_on", [])
        if not isinstance(raw_deps, list) or any(not isinstance(dep, str) for dep in raw_deps):
            raise FabricError(f"task {task_id} depends_on must be a string array")
        if len(raw_deps) != len(set(raw_deps)):
            raise FabricError(f"task {task_id} contains duplicate dependencies")
        raw_outputs = item.get("outputs", [])
        if not isinstance(raw_outputs, list):
            raise FabricError(f"task {task_id} outputs must be an array")
        output_paths: list[str] = []
        for value in raw_outputs:
            safe_output = _safe_relative_path(value, f"output of task {task_id}").as_posix()
            _workspace_path(root, safe_output, must_exist=False)
            output_paths.append(safe_output)
        outputs = tuple(output_paths)
        timeout = item.get("timeout_seconds", 300)
        if isinstance(timeout, bool) or not isinstance(timeout, int) or not 1 <= timeout <= 7200:
            raise FabricError(f"task {task_id} timeout_seconds must be between 1 and 7200")
        expanded_argv = tuple(arg.replace("{workspace}", str(root)).replace("{cwd}", str(cwd_path)) for arg in argv)
        tasks.append(FabricTask(task_id, language, expanded_argv, cwd_path,
                                tuple(raw_deps), outputs, timeout))
    _validate_dag(tasks)
    return tuple(tasks)


def _outputs_conflict(left: FabricTask, right: FabricTask) -> bool:
    if not left.outputs or not right.outputs:
        # A task with undeclared outputs is conservatively exclusive.
        return True
    for left_output in left.outputs:
        left_parts = PurePosixPath(left_output).parts
        for right_output in right.outputs:
            right_parts = PurePosixPath(right_output).parts
            shared = min(len(left_parts), len(right_parts))
            left_prefix = tuple(part.casefold() for part in left_parts[:shared])
            right_prefix = tuple(part.casefold() for part in right_parts[:shared])
            if left_prefix == right_prefix and (len(left_parts) == shared or len(right_parts) == shared):
                return True
    return False


def _run_subprocess(task: FabricTask) -> TaskResult:
    command = task.argv[0]
    resolved = shutil.which(command)
    if resolved is None:
        return TaskResult(task.task_id, "blocked", detail=f"toolchain executable is unavailable: {command}")
    argv = (resolved, *task.argv[1:])
    started = time.monotonic()
    try:
        result = subprocess.run(
            list(argv),
            cwd=task.cwd,
            shell=False,
            capture_output=True,
            text=True,
            errors="replace",
            timeout=task.timeout_seconds,
            check=False,
        )
    except subprocess.TimeoutExpired as error:
        stdout = error.stdout.decode("utf-8", "replace") if isinstance(error.stdout, bytes) else (error.stdout or "")
        stderr = error.stderr.decode("utf-8", "replace") if isinstance(error.stderr, bytes) else (error.stderr or "")
        return TaskResult(task.task_id, "failed", detail="task exceeded its wall-time budget",
                          stdout=stdout, stderr=stderr, duration_seconds=time.monotonic() - started)
    except OSError as error:
        return TaskResult(task.task_id, "failed", detail=f"could not start task: {error}",
                          duration_seconds=time.monotonic() - started)
    return TaskResult(
        task.task_id,
        "passed" if result.returncode == 0 else "failed",
        returncode=result.returncode,
        detail="completed" if result.returncode == 0 else f"process exited with code {result.returncode}",
        stdout=result.stdout,
        stderr=result.stderr,
        duration_seconds=time.monotonic() - started,
    )


def execute_graph(
    tasks: Sequence[FabricTask],
    *,
    max_workers: int = 4,
    execute: Callable[[FabricTask], TaskResult] | None = None,
) -> tuple[TaskResult, ...]:
    """Run independent DAG nodes concurrently; block dependants after any failed node."""
    if isinstance(max_workers, bool) or not isinstance(max_workers, int) or not 1 <= max_workers <= MAX_WORKERS:
        raise FabricError(f"max_workers must be between 1 and {MAX_WORKERS}")
    _validate_dag(tasks)
    runner = execute or _run_subprocess
    pending = {task.task_id: task for task in tasks}
    completed: dict[str, TaskResult] = {}
    running: dict[concurrent.futures.Future[TaskResult], FabricTask] = {}

    with concurrent.futures.ThreadPoolExecutor(max_workers=max_workers,
                                               thread_name_prefix="vhs-polyglot") as pool:
        while pending or running:
            launched = False
            for task_id in sorted(tuple(pending)):
                task = pending[task_id]
                dependency_results = [completed.get(dep) for dep in task.depends_on]
                if any(result is not None and result.status != "passed" for result in dependency_results):
                    completed[task_id] = TaskResult(
                        task_id, "skipped", detail="one or more dependencies did not pass"
                    )
                    del pending[task_id]
                    launched = True
                    continue
                if not all(result is not None for result in dependency_results):
                    continue
                if len(running) >= max_workers:
                    continue
                if any(_outputs_conflict(task, active) for active in running.values()):
                    continue
                running[pool.submit(runner, task)] = task
                del pending[task_id]
                launched = True

            if running:
                done, _ = concurrent.futures.wait(
                    tuple(running), return_when=concurrent.futures.FIRST_COMPLETED
                )
                for future in done:
                    task = running.pop(future)
                    try:
                        result = future.result()
                    except Exception as error:  # keep independent branches alive
                        result = TaskResult(task.task_id, "failed", detail=f"task runner raised: {error}")
                    if result.task_id != task.task_id:
                        result = TaskResult(task.task_id, "failed", detail="task runner returned a mismatched id")
                    completed[task.task_id] = result
            elif pending and not launched:
                raise FabricError("task graph cannot make progress; check dependencies and resource locks")

    return tuple(completed[task_id] for task_id in sorted(completed))


def load_fleet_tasks(
    workspace: Path | str,
    fleet_manifest: Path | str | None = None,
) -> tuple[tuple[FabricTask, ...], tuple[tuple[str, str], ...]]:
    """Load every local project's declared task graph into one namespaced DAG."""
    workspace_root = Path(workspace).expanduser().resolve()
    if not workspace_root.is_dir():
        raise FabricError("fleet workspace root must be an existing directory")
    if fleet_manifest is None:
        manifest_path = Path(__file__).resolve().parents[1] / "polyglot" / "fleet.v1.json"
    else:
        manifest_path = Path(fleet_manifest).expanduser()
        if not manifest_path.is_absolute():
            manifest_path = workspace_root / manifest_path
    try:
        if manifest_path.stat().st_size > MAX_MANIFEST_BYTES:
            raise FabricError("fleet manifest exceeds the size limit")
        fleet = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise FabricError(f"cannot read fleet manifest: {error}") from error
    if not isinstance(fleet, dict) or fleet.get("schema") != "vhs.polyglot-fleet.v1":
        raise FabricError("fleet manifest schema must be vhs.polyglot-fleet.v1")
    repositories = fleet.get("repositories")
    if not isinstance(repositories, list):
        raise FabricError("fleet manifest repositories must be an array")

    tasks: list[FabricTask] = []
    skipped: list[tuple[str, str]] = []
    seen_ids: set[str] = set()
    seen_paths: set[str] = set()
    for item in repositories:
        if not isinstance(item, dict):
            raise FabricError("each fleet repository must be an object")
        repo_id, repo_path = item.get("id"), item.get("path")
        if not isinstance(repo_id, str) or not re.fullmatch(r"[a-z][a-z0-9_.-]{0,63}", repo_id):
            raise FabricError("fleet repository id must be a lowercase identifier")
        safe_repo_path = _safe_relative_path(repo_path, f"path for fleet repository {repo_id}")
        if repo_id in seen_ids or safe_repo_path.as_posix().casefold() in seen_paths:
            raise FabricError(f"duplicate fleet repository id or path: {repo_id}")
        seen_ids.add(repo_id)
        seen_paths.add(safe_repo_path.as_posix().casefold())

        repo_root = _workspace_path(workspace_root, safe_repo_path.as_posix(), must_exist=False)
        if not repo_root.is_dir():
            skipped.append((repo_id, "checkout directory is missing"))
            continue
        if repo_root.is_symlink() or (repo_root / ".git").is_symlink():
            skipped.append((repo_id, "checkout path or .git metadata is a symlink"))
            continue
        if not (repo_root / ".git").exists():
            skipped.append((repo_id, "directory is not a Git checkout"))
            continue
        project_path = _workspace_path(repo_root, "polyglot/project.v1.json", must_exist=False)
        if not project_path.is_file():
            skipped.append((repo_id, "polyglot/project.v1.json is missing"))
            continue
        project = load_project_manifest(project_path)
        project_tasks = parse_project_manifest(project, repo_root)
        for task in project_tasks:
            namespaced_id = f"{repo_id}.{task.task_id}"
            namespaced_dependencies = tuple(f"{repo_id}.{dependency}" for dependency in task.depends_on)
            namespaced_outputs = tuple(
                PurePosixPath(safe_repo_path.as_posix(), output).as_posix()
                for output in task.outputs
            )
            tasks.append(replace(
                task,
                task_id=namespaced_id,
                depends_on=namespaced_dependencies,
                outputs=namespaced_outputs,
            ))
    _validate_dag(tasks)
    return tuple(tasks), tuple(skipped)


def load_project_manifest(path: Path | str) -> dict[str, object]:
    manifest_path = Path(path).expanduser().resolve()
    try:
        if manifest_path.stat().st_size > MAX_MANIFEST_BYTES:
            raise FabricError("project manifest exceeds the size limit")
        document = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise FabricError(f"cannot read project manifest: {error}") from error
    if not isinstance(document, dict) or document.get("schema") != PROJECT_SCHEMA:
        raise FabricError(f"project manifest schema must be {PROJECT_SCHEMA}")
    return document


def _result_json(result: TaskResult) -> dict[str, object]:
    return {
        "task": result.task_id,
        "status": result.status,
        "returncode": result.returncode,
        "detail": result.detail,
        "duration_seconds": round(result.duration_seconds, 4),
        "stdout": result.stdout,
        "stderr": result.stderr,
    }


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="VHS Polyglot Fabric task graph and .loom source bundle tools")
    subparsers = parser.add_subparsers(dest="command", required=True)

    for name in ("plan", "run"):
        command = subparsers.add_parser(name)
        command.add_argument("--root", default=".", help="project workspace root")
        command.add_argument("--manifest", default="polyglot/project.v1.json")
        if name == "run":
            command.add_argument("--max-workers", type=int, default=None)

    for name in ("fleet-plan", "fleet-run"):
        command = subparsers.add_parser(name)
        command.add_argument("--workspace-root", default=".", help="parent directory containing repository checkouts")
        command.add_argument("--fleet-manifest", default=None)
        if name == "fleet-run":
            command.add_argument("--max-workers", type=int, default=None)

    extract = subparsers.add_parser("extract")
    extract.add_argument("source")
    extract.add_argument("destination")
    extract.add_argument("--overwrite", action="store_true")

    args = parser.parse_args(argv)
    try:
        if args.command == "extract":
            paths = extract_loom(args.source, args.destination, overwrite=args.overwrite)
            print(json.dumps({"status": "extracted", "files": [str(path) for path in paths]}, indent=2))
            return 0

        if args.command.startswith("fleet-"):
            workspace = Path(args.workspace_root).expanduser().resolve()
            tasks, skipped = load_fleet_tasks(workspace, args.fleet_manifest)
            if args.command == "fleet-plan":
                print(json.dumps({
                    "schema": "vhs.fleet-task-graph-plan.v1",
                    "workspace": str(workspace),
                    "task_count": len(tasks),
                    "skipped_repositories": [{"id": name, "reason": reason} for name, reason in skipped],
                    "tasks": [{
                        "id": task.task_id,
                        "language": task.language,
                        "argv": list(task.argv),
                        "cwd": str(task.cwd),
                        "depends_on": list(task.depends_on),
                        "outputs": list(task.outputs),
                        "timeout_seconds": task.timeout_seconds,
                    } for task in tasks],
                }, indent=2))
                return 0

            workers = args.max_workers
            if workers is None:
                workers = 8
            results = execute_graph(tasks, max_workers=workers)
            print(json.dumps({
                "schema": "vhs.fleet-task-graph-result.v1",
                "workspace": str(workspace),
                "task_count": len(tasks),
                "passed": sum(item.status == "passed" for item in results),
                "failed": sum(item.status == "failed" for item in results),
                "blocked": sum(item.status == "blocked" for item in results),
                "skipped_tasks": sum(item.status == "skipped" for item in results),
                "skipped_repositories": [{"id": name, "reason": reason} for name, reason in skipped],
                "results": [_result_json(item) for item in results],
            }, indent=2))
            if not tasks:
                return 0
            return 0 if not skipped and all(item.status == "passed" for item in results) else 1

        root = Path(args.root).expanduser().resolve()
        manifest_path = Path(args.manifest)
        if not manifest_path.is_absolute():
            manifest_path = root / manifest_path
        document = load_project_manifest(manifest_path)
        tasks = parse_project_manifest(document, root)
        if args.command == "plan":
            payload = {
                "schema": "vhs.task-graph-plan.v1",
                "workspace": str(root),
                "task_count": len(tasks),
                "tasks": [{
                    "id": task.task_id,
                    "language": task.language,
                    "argv": list(task.argv),
                    "cwd": str(task.cwd),
                    "depends_on": list(task.depends_on),
                    "outputs": list(task.outputs),
                    "timeout_seconds": task.timeout_seconds,
                } for task in tasks],
            }
            print(json.dumps(payload, indent=2))
            return 0

        workers = args.max_workers
        if workers is None:
            runtime = document.get("runtime", {})
            workers = runtime.get("max_parallel_tasks", 4) if isinstance(runtime, dict) else 4
        results = execute_graph(tasks, max_workers=workers)
        print(json.dumps({
            "schema": "vhs.task-graph-result.v1",
            "workspace": str(root),
            "passed": sum(item.status == "passed" for item in results),
            "failed": sum(item.status == "failed" for item in results),
            "blocked": sum(item.status == "blocked" for item in results),
            "skipped": sum(item.status == "skipped" for item in results),
            "results": [_result_json(item) for item in results],
        }, indent=2))
        return 0 if all(item.status == "passed" for item in results) else 1
    except (FabricError, OSError, ValueError) as error:
        parser.exit(2, f"polyglot-fabric: {error}\n")
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
