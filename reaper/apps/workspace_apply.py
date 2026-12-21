"""Explicit, create-only materialization of Application Forge scaffold artifacts.

This app performs bounded file writes only after a caller supplies a
plan-bound approval record. It does not execute build tools, scripts, tests,
installers, network requests or arbitrary commands.
"""
from __future__ import annotations

import hashlib
import os
import re
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath
from typing import Any

from .common import ApplicationInputError, require_object, require_text

_MAX_FILES = 64
_MAX_FILE_BYTES = 2 * 1024 * 1024
_MAX_TOTAL_BYTES = 16 * 1024 * 1024
_PLAN_ID = re.compile(r"^[0-9a-f]{24}$")


def _timestamp(value: Any) -> str:
    raw = require_text(value, "approval.approved_at_utc")
    try:
        parsed = datetime.fromisoformat(raw[:-1] + "+00:00" if raw.endswith("Z") else raw)
    except ValueError as error:
        raise ApplicationInputError("approval.approved_at_utc must be ISO-8601") from error
    if parsed.tzinfo is None or parsed.utcoffset() is None:
        raise ApplicationInputError("approval.approved_at_utc must include a timezone")
    return parsed.astimezone(timezone.utc).isoformat().replace("+00:00", "Z")


def _safe_path(value: Any) -> str:
    raw = require_text(value, "artifact.path", allow_empty=False)
    if len(raw) > 240 or "\\" in raw or raw.startswith("/"):
        raise ApplicationInputError("artifact.path must be a bounded relative POSIX path")
    path = PurePosixPath(raw)
    if not path.parts or any(part in {"", ".", ".."} for part in path.parts):
        raise ApplicationInputError("artifact.path contains an unsafe path segment")
    if path.parts[0].lower() in {".git", ".hg", ".svn"}:
        raise ApplicationInputError("repository metadata paths are never writable")
    return path.as_posix()


def _validate_parent_chain(root: Path, parent: Path) -> None:
    try:
        relative = parent.relative_to(root)
    except ValueError as error:
        raise ApplicationInputError("artifact parent escapes the approved workspace") from error
    current = root
    for part in relative.parts:
        current = current / part
        if current.is_symlink():
            raise ApplicationInputError(f"workspace path contains a symbolic link: {current.name}")
        if current.exists() and not current.is_dir():
            raise ApplicationInputError(f"workspace path component is not a directory: {current.name}")
        if current.exists():
            resolved = current.resolve(strict=True)
            if root not in (resolved, *resolved.parents):
                raise ApplicationInputError("workspace path resolves outside the approved root")


def run(payload: dict[str, Any]) -> dict[str, Any]:
    """Apply verified scaffold files to an existing workspace using create-only writes."""
    data = require_object(payload)
    if set(data) != {"workspace_root", "scaffold", "approval"}:
        raise ApplicationInputError("workspace_apply requires exactly workspace_root, scaffold and approval")

    raw_root = Path(require_text(data["workspace_root"], "workspace_root")).expanduser()
    if raw_root.is_symlink():
        raise ApplicationInputError("workspace_root must not be a symbolic link")
    try:
        root = raw_root.resolve(strict=True)
    except OSError as error:
        raise ApplicationInputError(f"workspace_root cannot be resolved: {error}") from error
    if not root.is_dir():
        raise ApplicationInputError("workspace_root must be an existing directory")

    scaffold = require_object(data["scaffold"], "scaffold")
    if scaffold.get("schema") != "reaper.application-forge.scaffold.v1":
        raise ApplicationInputError("unsupported scaffold schema")
    project_id = require_text(scaffold.get("project_id"), "scaffold.project_id")
    plan = require_object(scaffold.get("plan"), "scaffold.plan")
    plan_id = require_text(plan.get("plan_id"), "scaffold.plan.plan_id")
    if not _PLAN_ID.fullmatch(plan_id):
        raise ApplicationInputError("scaffold.plan.plan_id is malformed")
    files = scaffold.get("files")
    if not isinstance(files, list) or not 1 <= len(files) <= _MAX_FILES:
        raise ApplicationInputError(f"scaffold.files must contain 1..{_MAX_FILES} files")
    if scaffold.get("write_policy") != "no-write-performed; host must validate paths and require explicit approval":
        raise ApplicationInputError("scaffold write-policy marker is missing or unsupported")

    approval = require_object(data["approval"], "approval")
    required_approval = {"approved", "plan_id", "approved_by", "approved_at_utc", "scope", "acknowledged_risks"}
    if set(approval) != required_approval:
        raise ApplicationInputError("approval record has missing or unknown fields")
    if approval["approved"] is not True or approval["acknowledged_risks"] is not True:
        raise ApplicationInputError("explicit approval and risk acknowledgement are required")
    if approval["scope"] != "create-only":
        raise ApplicationInputError("approval scope must be create-only")
    if approval["plan_id"] != plan_id:
        raise ApplicationInputError("approval plan_id does not match the scaffold plan")
    approved_by = require_text(approval["approved_by"], "approval.approved_by")
    approved_at = _timestamp(approval["approved_at_utc"])

    normalized: list[tuple[str, bytes, str]] = []
    seen: set[str] = set()
    total_bytes = 0
    for index, raw in enumerate(files):
        item = require_object(raw, f"scaffold.files[{index}]")
        if set(item) != {"path", "content", "sha256"}:
            raise ApplicationInputError(f"scaffold.files[{index}] has missing or unknown fields")
        relative = _safe_path(item["path"])
        if relative in seen:
            raise ApplicationInputError(f"duplicate scaffold artifact path: {relative}")
        seen.add(relative)
        content = item["content"]
        if not isinstance(content, str):
            raise ApplicationInputError(f"scaffold.files[{index}].content must be text")
        encoded = content.encode("utf-8")
        if len(encoded) > _MAX_FILE_BYTES:
            raise ApplicationInputError(f"scaffold artifact exceeds {_MAX_FILE_BYTES} bytes: {relative}")
        expected = item["sha256"]
        actual = hashlib.sha256(encoded).hexdigest()
        if not isinstance(expected, str) or not re.fullmatch(r"[0-9a-f]{64}", expected) or expected != actual:
            raise ApplicationInputError(f"scaffold artifact hash mismatch: {relative}")
        total_bytes += len(encoded)
        if total_bytes > _MAX_TOTAL_BYTES:
            raise ApplicationInputError(f"scaffold exceeds {_MAX_TOTAL_BYTES} total bytes")
        normalized.append((relative, encoded, actual))

    paths = [PurePosixPath(item[0]) for item in normalized]
    for index, path in enumerate(paths):
        if any(path in other.parents for other in paths[index + 1:]) or any(path in other.parents for other in paths[:index]):
            raise ApplicationInputError("scaffold has a file/directory path collision")

    # Preflight every target before creating the first directory or file.
    destinations: list[tuple[str, Path, bytes, str]] = []
    for relative, encoded, digest in normalized:
        target = root.joinpath(*PurePosixPath(relative).parts)
        _validate_parent_chain(root, target.parent)
        if target.is_symlink():
            raise ApplicationInputError(f"refusing symbolic-link destination: {relative}")
        if target.exists():
            raise ApplicationInputError(f"create-only policy refuses existing path: {relative}")
        destinations.append((relative, target, encoded, digest))

    created_files: list[Path] = []
    created_dirs: list[Path] = []
    try:
        for relative, target, encoded, digest in destinations:
            missing: list[Path] = []
            parent = target.parent
            while parent != root and not parent.exists():
                missing.append(parent)
                parent = parent.parent
            target.parent.mkdir(parents=True, exist_ok=True, mode=0o700)
            created_dirs.extend(reversed(missing))
            _validate_parent_chain(root, target.parent)
            flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL
            if hasattr(os, "O_NOFOLLOW"):
                flags |= os.O_NOFOLLOW
            descriptor = os.open(target, flags, 0o600)
            created_files.append(target)
            try:
                with os.fdopen(descriptor, "wb") as output:
                    output.write(encoded)
                    output.flush()
                    os.fsync(output.fileno())
            except Exception:
                target.unlink(missing_ok=True)
                created_files.remove(target)
                raise
            actual = hashlib.sha256(target.read_bytes()).hexdigest()
            if actual != digest:
                raise ApplicationInputError(f"post-write verification failed: {relative}")
    except Exception:
        for path in reversed(created_files):
            path.unlink(missing_ok=True)
        for directory in reversed(created_dirs):
            try:
                directory.rmdir()
            except OSError:
                pass
        raise

    return {
        "schema": "reaper.application-forge.workspace-application.v1",
        "project_id": project_id,
        "plan_id": plan_id,
        "created_file_count": len(created_files),
        "created_total_bytes": total_bytes,
        "files": [{"path": relative, "sha256": digest, "byte_size": len(encoded)}
                  for relative, _target, encoded, digest in destinations],
        "approval": {
            "mode": "caller-asserted-explicit-approval",
            "approved_by": approved_by,
            "approved_at_utc": approved_at,
            "scope": "create-only",
            "cryptographic_identity_verified": False,
        },
        "execution_policy": {
            "files_written": True,
            "existing_files_overwritten": False,
            "processes_started": False,
            "tests_executed": False,
            "network_accessed": False,
            "arbitrary_commands_executed": False,
            "rollback_on_write_failure": True,
        },
    }
