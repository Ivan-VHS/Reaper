"""Run capability-restricted Reaper tasks that propose verified .rpr changes.

The Reaper task language owns the improvement logic.  This Python module is a
local host adapter: it supplies a bounded source snapshot, runs one task in a
restricted reference interpreter, validates its proposal and optionally
materializes the verified result on a non-main Git branch.

This is not an operating-system sandbox and must only run trusted local task
files.  Reaper tasks receive no filesystem, process, network, FFI or import
capabilities from this host.
"""
from __future__ import annotations

import argparse
import fnmatch
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import time
from dataclasses import asdict, dataclass
from pathlib import Path, PurePosixPath, PureWindowsPath
from typing import Any, Iterable

from .lexer import Token
from .parser import parse
from .runtime import Interpreter
from .typecheck import TypeChecker

PROPOSAL_SCHEMA = "reaper.rpr-evolution-proposal.v1"
TASK_ENTRYPOINT = "evolve"
SELF_TEST_ENTRYPOINT = "self_test"
MAX_TASK_BYTES = 256 * 1024
MAX_SOURCE_BYTES = 1024 * 1024
MAX_PATCH_BYTES = 4 * 1024 * 1024
MAX_CHANGES = 32
MAX_CHECKS = 64
MAX_TASKS_PER_CYCLE = 128
DEFAULT_MAX_FILES = 256
DEFAULT_MAX_CONTEXT_BYTES = 8 * 1024 * 1024
DEFAULT_STEPS = 200_000
DEFAULT_INTERVAL = 30

# Evolution is intentionally limited to existing canonical Reaper source files.
ALLOWED_ROOTS = frozenset({
    "applications", "domains", "examples", "federation", "frameworks",
    "games", "language", "modules", "native", "reaper", "selfhost",
    "stdlib", "tests",
})
ALLOWED_ROOT_FILES = frozenset({"main.rpr", "checks.rpr"})
EXCLUDED_PARTS = frozenset({
    ".git", ".hg", ".svn", ".venv", "venv", "__pycache__", "node_modules",
    "vendor", "third_party", "build", "dist", "target", "out", "coverage",
})
ID_PATTERN = re.compile(r"^[a-z0-9][a-z0-9._-]{2,95}$")
SHA256_PATTERN = re.compile(r"^[0-9a-f]{64}$")

# Only deterministic, in-memory helpers survive in the task interpreter.
# Anything capable of I/O, host dispatch, prompting, FFI or persistent mutation
# is removed before the first line of task code is executed.
PURE_BUILTINS = frozenset({
    "assert", "size", "len", "text", "to_str", "number", "to_int", "kind",
    "keys", "values", "entries", "get", "has_key", "put", "merge", "pick",
    "omit", "from_entries", "filter_entries", "range", "push", "concat",
    "extend", "first", "rest", "sum", "sorted", "sort_by", "map", "keep",
    "filter", "fold", "reduce", "map_new", "map_alter", "map_values",
    "is_finite", "to_float", "try_int", "try_float", "max_or", "chunk",
    "take", "drop", "flatten", "reverse", "unique", "split", "trim",
    "lower", "upper", "replace", "contains", "starts_with", "ends_with",
    "slice_text", "join", "ok", "err", "is_ok", "is_err", "result_is_ok",
    "result_is_err", "result_value", "result_error", "result_context",
    "result_map", "result_bind", "result_and_then", "result_recover",
    "result_or", "unwrap", "unwrap_or", "recover", "try_call", "map_ok",
    "map_err", "zip_ok", "zip3_ok", "request_context", "context_get",
    "context_with", "context_to_map", "option_is_some", "option_is_none",
    "option_value", "option_or", "some", "none", "is_some", "is_none",
    "some_value", "coalesce", "divmod_euclidean", "euclidean_divmod",
    "quotient", "remainder", "is_divisible", "partition", "distribute",
    "proportional_split", "is_divisible", "is_finite", "analysis_empty",
})


class EvolutionAgentError(ValueError):
    """A task, proposal, path or evolution transaction violates its contract."""


@dataclass(frozen=True, slots=True)
class SourceSnapshot:
    path: str
    sha256: str
    source: str
    size_bytes: int

    def as_context(self) -> dict[str, Any]:
        return {
            "path": self.path,
            "sha256": self.sha256,
            "source": self.source,
            "size_bytes": self.size_bytes,
        }


@dataclass(frozen=True, slots=True)
class Change:
    path: str
    expected_sha256: str
    source: str
    new_sha256: str

    def as_dict(self) -> dict[str, str]:
        return asdict(self)


@dataclass(frozen=True, slots=True)
class Proposal:
    proposal_id: str
    summary: str
    changes: tuple[Change, ...]
    checks: tuple[str, ...]

    def as_dict(self) -> dict[str, Any]:
        return {
            "schema": PROPOSAL_SCHEMA,
            "proposal_id": self.proposal_id,
            "summary": self.summary,
            "changes": [item.as_dict() for item in self.changes],
            "checks": list(self.checks),
        }


@dataclass(frozen=True, slots=True)
class CycleReport:
    cycle: int
    source_files: int
    source_bytes: int
    truncated: bool
    tasks_seen: int
    proposals: int
    proposal_ids: tuple[str, ...]
    proposal_summaries: tuple[str, ...]
    proposed_changes: tuple[str, ...]
    applied: int
    blocked: tuple[str, ...]
    changes: tuple[str, ...]

    def to_json(self) -> str:
        return json.dumps(asdict(self), ensure_ascii=False, sort_keys=True)


def sha256_text(value: str) -> str:
    return hashlib.sha256(value.encode("utf-8")).hexdigest()


def _is_within(path: Path, root: Path) -> bool:
    try:
        path.relative_to(root)
        return True
    except ValueError:
        return False


def validate_relative_rpr_path(value: Any) -> str:
    """Validate the portable path syntax before resolving it against a root."""
    if not isinstance(value, str) or not value or len(value) > 512:
        raise EvolutionAgentError("change path must be non-empty text of at most 512 characters")
    if "\\" in value or "\x00" in value or any(ord(char) < 32 for char in value):
        raise EvolutionAgentError(f"unsafe path: {value!r}")
    posix = PurePosixPath(value)
    windows = PureWindowsPath(value)
    if posix.is_absolute() or windows.is_absolute() or windows.drive:
        raise EvolutionAgentError(f"absolute paths are not allowed: {value}")
    if any(part in {"", ".", ".."} for part in value.split("/")):
        raise EvolutionAgentError(f"path traversal is not allowed: {value}")
    if posix.suffix.casefold() != ".rpr":
        raise EvolutionAgentError(f"only existing .rpr sources may be changed: {value}")
    if posix.parts[0] not in ALLOWED_ROOTS and value not in ALLOWED_ROOT_FILES:
        raise EvolutionAgentError(f"path is outside the Reaper source roots: {value}")
    return posix.as_posix()


def _require_regular_file(path: Path, root: Path) -> Path:
    current = root
    for part in path.relative_to(root).parts:
        current = current / part
        if current.is_symlink():
            raise EvolutionAgentError(f"symbolic links are not allowed in evolution paths: {current}")
    resolved = path.resolve(strict=True)
    if not _is_within(resolved, root):
        raise EvolutionAgentError(f"path escapes the repository root: {path}")
    if not resolved.is_file():
        raise EvolutionAgentError(f"expected a regular file: {path}")
    return resolved


def _safe_interpreter(filename: str, *, max_steps: int = DEFAULT_STEPS) -> Interpreter:
    interpreter = Interpreter(
        output=lambda _line: None,
        max_steps=max_steps,
        max_call_depth=128,
        max_collection_items=20_000,
        max_text_length=1_000_000,
        allow_native_ffi=False,
        max_heap_bytes=16 * 1024 * 1024,
        max_open_resources=1,
    )
    interpreter.globals.values = {
        name: binding
        for name, binding in interpreter.globals.values.items()
        if name in PURE_BUILTINS
    }

    def deny_import(*_args: Any, **_kwargs: Any) -> dict[str, Any]:
        raise EvolutionAgentError("Reaper evolution tasks cannot import host or project modules")

    interpreter.module_loader.load = deny_import  # type: ignore[method-assign]
    interpreter.maza.attach = deny_import  # type: ignore[method-assign]
    interpreter.filename = filename
    return interpreter


def _function_value(interpreter: Interpreter, name: str) -> Any | None:
    binding = interpreter.globals.values.get(name)
    return None if binding is None else binding.value


def run_reaper_task(
    task_path: Path,
    context: dict[str, Any],
    *,
    max_steps: int = DEFAULT_STEPS,
) -> tuple[Any, bool]:
    """Run 'evolve(context)' in the capability-restricted Reaper interpreter.

    Returns the task result and whether its optional 'self_test()' passed.
    """
    if task_path.is_symlink() or not task_path.is_file():
        raise EvolutionAgentError(f"task must be a regular, non-symlink file: {task_path}")
    raw = task_path.read_bytes()
    if len(raw) > MAX_TASK_BYTES:
        raise EvolutionAgentError(f"task exceeds {MAX_TASK_BYTES} bytes: {task_path}")
    try:
        source = raw.decode("utf-8")
    except UnicodeDecodeError as error:
        raise EvolutionAgentError(f"task is not valid UTF-8: {task_path}") from error

    interpreter = _safe_interpreter(str(task_path), max_steps=max_steps)
    try:
        interpreter.run(source, filename=str(task_path), engine="treewalk")
        self_test = _function_value(interpreter, SELF_TEST_ENTRYPOINT)
        self_test_passed = True
        if self_test is not None:
            result = interpreter._call(self_test, [], Token("BUILTIN", SELF_TEST_ENTRYPOINT, 1, 1))
            if result is not True:
                raise EvolutionAgentError(f"{task_path}: self_test() must return true")
        entry = _function_value(interpreter, TASK_ENTRYPOINT)
        if entry is None:
            raise EvolutionAgentError(f"{task_path}: missing craft {TASK_ENTRYPOINT}(context)")
        proposal = interpreter._call(entry, [context], Token("BUILTIN", TASK_ENTRYPOINT, 1, 1))
        return proposal, self_test_passed
    except EvolutionAgentError:
        raise
    except Exception as error:
        raise EvolutionAgentError(f"{task_path}: Reaper task failed: {type(error).__name__}: {error}") from error


class RprEvolutionAgent:
    """Repeatedly execute '.rpr' tasks against bounded source snapshots."""

    def __init__(
        self,
        root: str | Path,
        *,
        task_dir: str | Path | None = None,
        include: Iterable[str] | None = None,
        max_files: int = DEFAULT_MAX_FILES,
        max_context_bytes: int = DEFAULT_MAX_CONTEXT_BYTES,
        max_steps: int = DEFAULT_STEPS,
    ) -> None:
        self.root = Path(root).expanduser().resolve()
        if not self.root.is_dir():
            raise EvolutionAgentError(f"repository root is not a directory: {self.root}")
        raw_task_dir = Path(task_dir) if task_dir is not None else Path("evolution/tasks")
        if not raw_task_dir.is_absolute():
            raw_task_dir = self.root / raw_task_dir
        raw_task_dir = Path(os.path.abspath(raw_task_dir))
        if not _is_within(raw_task_dir, self.root):
            raise EvolutionAgentError("task directory must be inside the repository root")
        current = self.root
        for part in raw_task_dir.relative_to(self.root).parts:
            current = current / part
            if current.exists() and current.is_symlink():
                raise EvolutionAgentError(f"task directory cannot traverse a symlink: {current}")
        self.task_dir = raw_task_dir
        self.include = tuple(include or ("*.rpr", "**/*.rpr"))
        if not 1 <= max_files <= 2_000:
            raise EvolutionAgentError("max_files must be between 1 and 2000")
        if not 1024 <= max_context_bytes <= 32 * 1024 * 1024:
            raise EvolutionAgentError("max_context_bytes must be between 1 KiB and 32 MiB")
        if not 1_000 <= max_steps <= 2_000_000:
            raise EvolutionAgentError("max_steps must be between 1000 and 2000000")
        self.max_files = max_files
        self.max_context_bytes = max_context_bytes
        self.max_steps = max_steps
        self._seen_proposals: set[str] = set()
        self._contract_interpreter = self._load_rpr_contract()

    def _load_rpr_contract(self) -> Interpreter:
        contract_path = self._safe_path("selfhost/reaper_evolution_agent.rpr")
        raw = contract_path.read_bytes()
        if len(raw) > MAX_TASK_BYTES:
            raise EvolutionAgentError("the Reaper evolution contract exceeds the task source limit")
        try:
            source = raw.decode("utf-8")
        except UnicodeDecodeError as error:
            raise EvolutionAgentError("the Reaper evolution contract is not valid UTF-8") from error
        interpreter = _safe_interpreter(str(contract_path), max_steps=self.max_steps)
        try:
            interpreter.run(source, filename=str(contract_path), engine="treewalk")
            self_test = _function_value(interpreter, SELF_TEST_ENTRYPOINT)
            validate = _function_value(interpreter, "evolution_agent_proposal_valid")
            if self_test is None or validate is None:
                raise EvolutionAgentError("the Reaper evolution contract must export self_test and evolution_agent_proposal_valid")
            test_result = interpreter._call(
                self_test, [], Token("BUILTIN", SELF_TEST_ENTRYPOINT, 1, 1)
            )
            if test_result is not True:
                raise EvolutionAgentError("the Reaper-native proposal contract self-test did not pass")
            return interpreter
        except EvolutionAgentError:
            raise
        except Exception as error:
            raise EvolutionAgentError(
                f"the Reaper-native proposal contract failed: {type(error).__name__}: {error}"
            ) from error

    def _rpr_contract_accepts(self, proposal: Any) -> bool:
        validator = _function_value(self._contract_interpreter, "evolution_agent_proposal_valid")
        if validator is None:
            raise EvolutionAgentError("Reaper-native proposal validator is not loaded")
        try:
            self._contract_interpreter.steps = 0
            result = self._contract_interpreter._call(
                validator, [proposal], Token("BUILTIN", "evolution_agent_proposal_valid", 1, 1)
            )
        except Exception as error:
            raise EvolutionAgentError(
                f"Reaper-native proposal validation failed: {type(error).__name__}: {error}"
            ) from error
        return result is True

    def _safe_path(self, relative: str, *, must_exist: bool = True) -> Path:
        normalized = validate_relative_rpr_path(relative)
        candidate = self.root.joinpath(*PurePosixPath(normalized).parts)
        if must_exist:
            return _require_regular_file(candidate, self.root)
        parent = candidate.parent.resolve(strict=True)
        if not _is_within(parent, self.root) or candidate.parent.is_symlink():
            raise EvolutionAgentError(f"unsafe destination path: {relative}")
        return candidate

    def _task_files(self) -> list[Path]:
        if not self.task_dir.exists():
            return []
        if self.task_dir.is_symlink() or not self.task_dir.is_dir():
            raise EvolutionAgentError("task directory must be a real directory, not a symlink")
        tasks: list[Path] = []
        for candidate in sorted(self.task_dir.glob("*.rpr")):
            if candidate.is_symlink() or not candidate.is_file():
                raise EvolutionAgentError(f"task directory contains a non-regular task: {candidate}")
            tasks.append(candidate)
        if len(tasks) > MAX_TASKS_PER_CYCLE:
            raise EvolutionAgentError(f"task directory exceeds the {MAX_TASKS_PER_CYCLE}-task cycle limit")
        return tasks

    def _matches_include(self, relative: str) -> bool:
        return any(fnmatch.fnmatchcase(relative, pattern) for pattern in self.include)

    def snapshot(self, target: str | None = None, *, cycle: int = 1) -> tuple[list[SourceSnapshot], int, bool]:
        paths: list[Path] = []
        for candidate in self.root.rglob("*.rpr"):
            try:
                relative = candidate.relative_to(self.root).as_posix()
            except ValueError:
                continue
            parts = PurePosixPath(relative).parts
            if any(part in EXCLUDED_PARTS for part in parts):
                continue
            if parts[0] not in ALLOWED_ROOTS and relative not in ALLOWED_ROOT_FILES:
                continue
            if relative == self.task_dir.relative_to(self.root).as_posix() or relative.startswith(
                self.task_dir.relative_to(self.root).as_posix().rstrip("/") + "/"
            ):
                continue
            if not self._matches_include(relative):
                continue
            if target is not None and relative != target:
                continue
            if candidate.is_symlink():
                continue
            paths.append(candidate)

        paths.sort()
        truncated = len(paths) > self.max_files
        if truncated and target is None:
            # Rotate the bounded window between cycles so large repositories are
            # eventually inspected instead of starving files after the first page.
            offset = ((max(1, cycle) - 1) * self.max_files) % len(paths)
            paths = (paths[offset:] + paths[:offset])[:self.max_files]
        else:
            paths = paths[:self.max_files]

        snapshots: list[SourceSnapshot] = []
        total_bytes = 0
        for candidate in paths:
            try:
                resolved = _require_regular_file(candidate, self.root)
                raw = resolved.read_bytes()
            except (OSError, EvolutionAgentError):
                continue
            if len(raw) > MAX_SOURCE_BYTES:
                continue
            if total_bytes + len(raw) > self.max_context_bytes:
                truncated = True
                break
            try:
                source = raw.decode("utf-8")
            except UnicodeDecodeError:
                continue
            relative = resolved.relative_to(self.root).as_posix()
            snapshots.append(SourceSnapshot(relative, hashlib.sha256(raw).hexdigest(), source, len(raw)))
            total_bytes += len(raw)
        if target is not None and not snapshots:
            raise EvolutionAgentError(f"target .rpr source was not found in the selected snapshot: {target}")
        return snapshots, total_bytes, truncated

    def _task_context(
        self,
        cycle: int,
        snapshots: list[SourceSnapshot],
        total_bytes: int,
        truncated: bool,
        target: str | None,
    ) -> dict[str, Any]:
        return {
            "schema": "reaper.rpr-evolution-context.v1",
            "repository": self.root.name,
            "cycle": cycle,
            "target": target or "",
            "files": [item.as_context() for item in snapshots],
            "source_count": len(snapshots),
            "source_bytes": total_bytes,
            "truncated": truncated,
            "policy": {
                "source_extension": ".rpr",
                "writes_enabled": False,
                "network_enabled": False,
                "process_enabled": False,
                "imports_enabled": False,
            },
        }

    def _verify_source(self, relative: str, source: str) -> None:
        if len(source.encode("utf-8")) > MAX_SOURCE_BYTES:
            raise EvolutionAgentError(f"replacement source exceeds {MAX_SOURCE_BYTES} bytes: {relative}")
        if "\x00" in source:
            raise EvolutionAgentError(f"replacement source contains NUL: {relative}")
        tree = parse(source, relative)
        checked = TypeChecker(relative).check(tree)
        errors = [item for item in checked.diagnostics if getattr(item, "severity", None) == "error"]
        if errors:
            details = "; ".join(
                str(getattr(item, "message", item))[:256] for item in errors[:8]
            )
            raise EvolutionAgentError(f"type checking failed for {relative}: {details}")

    def _validate_proposal(self, raw: Any) -> Proposal:
        if not self._rpr_contract_accepts(raw):
            raise EvolutionAgentError("proposal failed the Reaper-native evolution contract")
        if not isinstance(raw, (list, tuple)) or len(raw) != 5:
            raise EvolutionAgentError("proposal must be [schema, id, summary, changes, checks]")
        schema, proposal_id, summary, raw_changes, raw_checks = raw
        if schema != PROPOSAL_SCHEMA:
            raise EvolutionAgentError(f"unsupported proposal schema: {schema!r}")
        if not isinstance(proposal_id, str) or not ID_PATTERN.fullmatch(proposal_id):
            raise EvolutionAgentError("proposal id must match [a-z0-9][a-z0-9._-]{2,95}")
        if not isinstance(summary, str) or not 12 <= len(summary.strip()) <= 1024:
            raise EvolutionAgentError("proposal summary must contain 12..1024 characters")
        if not isinstance(raw_changes, list) or not 1 <= len(raw_changes) <= MAX_CHANGES:
            raise EvolutionAgentError(f"proposal must contain 1..{MAX_CHANGES} source changes")
        if not isinstance(raw_checks, list) or len(raw_checks) > MAX_CHECKS:
            raise EvolutionAgentError(f"checks must be a list of at most {MAX_CHECKS} paths")

        changes: list[Change] = []
        seen_paths: set[str] = set()
        total_patch_bytes = 0
        for index, item in enumerate(raw_changes):
            if not isinstance(item, (list, tuple)) or len(item) != 3:
                raise EvolutionAgentError(f"changes[{index}] must be [path, expected_sha256, new_source]")
            relative, expected_sha, source = item
            relative = validate_relative_rpr_path(relative)
            if relative in seen_paths:
                raise EvolutionAgentError(f"duplicate change path: {relative}")
            seen_paths.add(relative)
            if not isinstance(expected_sha, str) or not SHA256_PATTERN.fullmatch(expected_sha):
                raise EvolutionAgentError(f"changes[{index}] has an invalid SHA-256")
            if not isinstance(source, str):
                raise EvolutionAgentError(f"changes[{index}] replacement must be text")
            encoded = source.encode("utf-8")
            total_patch_bytes += len(encoded)
            if total_patch_bytes > MAX_PATCH_BYTES:
                raise EvolutionAgentError(f"proposal exceeds the {MAX_PATCH_BYTES}-byte patch limit")
            path = self._safe_path(relative)
            current = path.read_bytes()
            current_sha = hashlib.sha256(current).hexdigest()
            if current_sha != expected_sha:
                raise EvolutionAgentError(
                    f"stale source for {relative}: expected {expected_sha}, found {current_sha}"
                )
            if current == encoded:
                raise EvolutionAgentError(f"proposal is a no-op for {relative}")
            self._verify_source(relative, source)
            changes.append(Change(relative, expected_sha, source, hashlib.sha256(encoded).hexdigest()))

        checks: list[str] = []
        for raw_path in raw_checks:
            relative = validate_relative_rpr_path(raw_path)
            if relative in checks:
                raise EvolutionAgentError(f"duplicate check path: {relative}")
            self._safe_path(relative)
            checks.append(relative)
        return Proposal(proposal_id, summary.strip(), tuple(changes), tuple(checks))

    def _run_check_file(self, relative: str) -> None:
        path = self._safe_path(relative)
        raw = path.read_bytes()
        if len(raw) > MAX_TASK_BYTES:
            raise EvolutionAgentError(f"check file exceeds {MAX_TASK_BYTES} bytes: {relative}")
        try:
            source = raw.decode("utf-8")
        except UnicodeDecodeError as error:
            raise EvolutionAgentError(f"check file is not valid UTF-8: {relative}") from error
        interpreter = _safe_interpreter(str(path), max_steps=self.max_steps)
        try:
            interpreter.run(source, filename=str(path), engine="treewalk")
        except Exception as error:
            raise EvolutionAgentError(f"Reaper check failed ({relative}): {type(error).__name__}: {error}") from error

    def _run_checks(self, proposal: Proposal) -> None:
        for relative in proposal.checks:
            self._run_check_file(relative)

    def _git_preflight(self) -> str:
        try:
            top = subprocess.run(
                ["git", "rev-parse", "--show-toplevel"], cwd=self.root,
                capture_output=True, text=True, timeout=10, check=False,
            )
            if top.returncode != 0:
                raise EvolutionAgentError("--apply requires a Git working tree")
            repository = Path(top.stdout.strip()).resolve()
            if repository != self.root:
                raise EvolutionAgentError("root must be the top-level Git working tree")
            branch = subprocess.run(
                ["git", "branch", "--show-current"], cwd=self.root,
                capture_output=True, text=True, timeout=10, check=False,
            )
            if branch.returncode != 0 or not branch.stdout.strip():
                raise EvolutionAgentError("could not determine the current Git branch")
            name = branch.stdout.strip()
            if name in {"main", "master"}:
                raise EvolutionAgentError("--apply refuses to modify protected main/master; use a topic branch")
            status = subprocess.run(
                ["git", "status", "--porcelain"], cwd=self.root,
                capture_output=True, text=True, timeout=10, check=False,
            )
            if status.returncode != 0:
                raise EvolutionAgentError("could not inspect Git working-tree status")
            if status.stdout.strip():
                raise EvolutionAgentError("--apply requires a clean working tree before the agent starts")
            return name
        except subprocess.TimeoutExpired as error:
            raise EvolutionAgentError("Git preflight exceeded its 10-second limit") from error
        except FileNotFoundError as error:
            raise EvolutionAgentError("Git executable was not found; --apply requires Git") from error

    def _apply_changes(self, proposal: Proposal) -> tuple[str, ...]:
        staged: list[tuple[Path, Path, bytes, int]] = []
        replaced: list[tuple[Path, bytes, int]] = []
        try:
            # Stage every replacement before mutating any tracked source file.
            for change in proposal.changes:
                path = self._safe_path(change.path)
                original = path.read_bytes()
                if hashlib.sha256(original).hexdigest() != change.expected_sha256:
                    raise EvolutionAgentError(f"source changed during apply preflight: {change.path}")
                mode = path.stat().st_mode & 0o777
                descriptor, temporary_name = tempfile.mkstemp(
                    prefix=f".{path.name}.rpr-evolution-", suffix=".tmp", dir=path.parent
                )
                temporary = Path(temporary_name)
                staged.append((path, temporary, original, mode))
                with os.fdopen(descriptor, "wb") as handle:
                    handle.write(change.source.encode("utf-8"))
                    handle.flush()
                    os.fsync(handle.fileno())
                os.chmod(temporary, mode)

            for path, temporary, original, mode in staged:
                # Recheck immediately before replacement to catch concurrent edits.
                current = path.read_bytes()
                expected = next(item.expected_sha256 for item in proposal.changes if item.path == path.relative_to(self.root).as_posix())
                if hashlib.sha256(current).hexdigest() != expected:
                    raise EvolutionAgentError(f"source changed during transaction: {path.relative_to(self.root)}")
                os.replace(temporary, path)
                replaced.append((path, original, mode))

            # Verify the materialized bytes, syntax and semantic checks before success.
            for change in proposal.changes:
                path = self._safe_path(change.path)
                materialized = path.read_bytes()
                if hashlib.sha256(materialized).hexdigest() != change.new_sha256:
                    raise EvolutionAgentError(f"post-write digest mismatch: {change.path}")
                self._verify_source(change.path, materialized.decode("utf-8"))
            self._run_checks(proposal)
            return tuple(change.path for change in proposal.changes)
        except Exception as error:
            rollback_errors: list[str] = []
            for path, original, mode in reversed(replaced):
                try:
                    descriptor, temporary_name = tempfile.mkstemp(
                        prefix=f".{path.name}.rpr-rollback-", suffix=".tmp", dir=path.parent
                    )
                    temporary = Path(temporary_name)
                    with os.fdopen(descriptor, "wb") as handle:
                        handle.write(original)
                        handle.flush()
                        os.fsync(handle.fileno())
                    os.chmod(temporary, mode)
                    os.replace(temporary, path)
                except OSError as rollback_error:
                    rollback_errors.append(f"{path}: {rollback_error}")
            detail = f"apply transaction failed and was rolled back: {error}"
            if rollback_errors:
                detail += "; rollback errors: " + "; ".join(rollback_errors)
            if isinstance(error, EvolutionAgentError):
                raise EvolutionAgentError(detail) from error
            raise EvolutionAgentError(detail) from error
        finally:
            for _path, temporary, _original, _mode in staged:
                try:
                    temporary.unlink(missing_ok=True)
                except OSError:
                    pass

    def run_cycle(
        self,
        cycle: int,
        *,
        target: str | None = None,
        apply: bool = False,
    ) -> CycleReport:
        snapshots, total_bytes, truncated = self.snapshot(target, cycle=cycle)
        tasks = self._task_files()
        context = self._task_context(cycle, snapshots, total_bytes, truncated, target)
        proposals = 0
        proposal_ids: list[str] = []
        proposal_summaries: list[str] = []
        proposed_paths: list[str] = []
        applied = 0
        blocked: list[str] = []
        changed_paths: list[str] = []
        for task_path in tasks:
            try:
                raw, _self_test = run_reaper_task(task_path, context, max_steps=self.max_steps)
                if raw is None:
                    continue
                proposal = self._validate_proposal(raw)
                fingerprint = hashlib.sha256(
                    json.dumps(proposal.as_dict(), ensure_ascii=False, sort_keys=True).encode("utf-8")
                ).hexdigest()
                if fingerprint in self._seen_proposals:
                    continue
                self._seen_proposals.add(fingerprint)
                self._run_checks(proposal)
                proposals += 1
                proposal_ids.append(proposal.proposal_id)
                proposal_summaries.append(proposal.summary)
                proposed_paths.extend(change.path for change in proposal.changes)
                if apply:
                    paths = self._apply_changes(proposal)
                    applied += 1
                    changed_paths.extend(paths)
                    # Rebuild the context after each accepted patch so the next
                    # task in the same cycle sees current source and fresh hashes.
                    snapshots, total_bytes, truncated = self.snapshot(target, cycle=cycle)
                    context = self._task_context(cycle, snapshots, total_bytes, truncated, target)
            except Exception as error:
                blocked.append(f"{task_path.name}: {type(error).__name__}: {error}")
        return CycleReport(
            cycle=cycle,
            source_files=len(snapshots),
            source_bytes=total_bytes,
            truncated=truncated,
            tasks_seen=len(tasks),
            proposals=proposals,
            proposal_ids=tuple(proposal_ids),
            proposal_summaries=tuple(proposal_summaries),
            proposed_changes=tuple(proposed_paths),
            applied=applied,
            blocked=tuple(blocked),
            changes=tuple(changed_paths),
        )

    def run(
        self,
        *,
        cycles: int = 1,
        interval: int = DEFAULT_INTERVAL,
        target: str | None = None,
        apply: bool = False,
        stop_file: str | Path | None = None,
        journal: str | Path | None = None,
    ) -> int:
        if cycles < 0:
            raise EvolutionAgentError("cycles must be zero (continuous) or a positive integer")
        if interval < 1 or interval > 86_400:
            raise EvolutionAgentError("interval must be between 1 and 86400 seconds")
        if target is not None:
            target = validate_relative_rpr_path(target)
        if apply:
            branch = self._git_preflight()
            print(f"evolution-agent: apply enabled on topic branch {branch}", file=sys.stderr)

        journal_path: Path | None = None
        if journal is not None:
            journal_path = Path(journal).expanduser()
            if not journal_path.is_absolute():
                journal_path = self.root / journal_path
            journal_path = journal_path.resolve()
            if not _is_within(journal_path, self.root) or journal_path.is_symlink():
                raise EvolutionAgentError("journal path must remain inside the repository and cannot be a symlink")
            if journal_path.suffix.casefold() not in {".jsonl", ".log"}:
                raise EvolutionAgentError("journal path must end in .jsonl or .log")

        stop_path = Path(stop_file).expanduser() if stop_file else None
        if stop_path is not None and not stop_path.is_absolute():
            stop_path = self.root / stop_path
        cycle = 0
        while cycles == 0 or cycle < cycles:
            cycle += 1
            report = self.run_cycle(cycle, target=target, apply=apply)
            print(report.to_json(), flush=True)
            if journal_path is not None:
                journal_path.parent.mkdir(parents=True, exist_ok=True)
                with journal_path.open("a", encoding="utf-8", newline="\n") as handle:
                    handle.write(report.to_json() + "\n")
                    handle.flush()
                    os.fsync(handle.fileno())
            if cycles != 0 and cycle >= cycles:
                break
            if stop_path is not None and stop_path.exists():
                break
            time.sleep(interval)
        return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper-evolve-agent",
        description="Execute bounded .rpr tasks that propose verified .rpr source improvements.",
    )
    parser.add_argument("root", nargs="?", default=".", help="Reaper repository root")
    parser.add_argument("--task-dir", default="evolution/tasks", help="directory containing trusted .rpr task files")
    parser.add_argument("--include", action="append", default=None, help="source glob; repeat to add patterns (default: **/*.rpr)")
    parser.add_argument("--target", help="restrict the task context to one repository-relative .rpr file")
    parser.add_argument("--max-files", type=int, default=DEFAULT_MAX_FILES, help="maximum source files in each task snapshot")
    parser.add_argument("--max-context-bytes", type=int, default=DEFAULT_MAX_CONTEXT_BYTES, help="maximum total source bytes passed to tasks")
    parser.add_argument("--steps", type=int, default=DEFAULT_STEPS, help="maximum Reaper execution steps per task")
    parser.add_argument("--cycles", type=int, default=1, help="number of cycles; 0 runs until stopped")
    parser.add_argument("--interval", type=int, default=DEFAULT_INTERVAL, help="seconds between continuous cycles")
    parser.add_argument("--stop-file", help="stop after the current cycle when this file exists")
    parser.add_argument("--journal", help="optional JSONL cycle journal path")
    parser.add_argument("--apply", action="store_true", help="apply verified proposals; default is dry-run")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        agent = RprEvolutionAgent(
            args.root,
            task_dir=args.task_dir,
            include=args.include,
            max_files=args.max_files,
            max_context_bytes=args.max_context_bytes,
            max_steps=args.steps,
        )
        return agent.run(
            cycles=args.cycles,
            interval=args.interval,
            target=args.target,
            apply=args.apply,
            stop_file=args.stop_file,
            journal=args.journal,
        )
    except (EvolutionAgentError, OSError, UnicodeError) as error:
        print(f"reaper-evolve-agent: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
