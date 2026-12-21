"""Approved workspace verification using fixed toolchain presets.

This app executes project build/test code as the current local user. It uses
argv lists (never a shell string), a reduced environment and bounded runtime,
but it is NOT an OS sandbox: child processes retain the user's filesystem and
network permissions. Run only against a workspace the operator trusts.
"""
from __future__ import annotations

import os
import subprocess
import sys
import threading
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Callable

from .common import ApplicationInputError, require_object, require_text

_MAX_RUNTIME_SECONDS = 120
_MAX_OUTPUT_BYTES = 32 * 1024
_PRESETS: dict[str, tuple[tuple[str, ...], ...]] = {
    "python-unittest": ((sys.executable, "-m", "unittest", "discover", "-s", "tests", "-v"),),
    "python-pytest": ((sys.executable, "-m", "pytest", "-q"),),
    "cargo-test": (("cargo", "test", "--workspace", "--locked"),),
    "cmake-build-ctest": (
        ("cmake", "-S", ".", "-B", "build", "-DBUILD_TESTING=ON"),
        ("cmake", "--build", "build", "--parallel", "2"),
        ("ctest", "--test-dir", "build", "--output-on-failure"),
    ),
    "node-npm-test": (("npm", "test"),),
}
_ENV_KEYS = ("PATH", "HOME", "TMPDIR", "TEMP", "TMP", "SYSTEMROOT", "WINDIR", "LANG", "LC_ALL")


def _timestamp(value: Any) -> str:
    raw = require_text(value, "approval.approved_at_utc")
    try:
        parsed = datetime.fromisoformat(raw[:-1] + "+00:00" if raw.endswith("Z") else raw)
    except ValueError as error:
        raise ApplicationInputError("approval.approved_at_utc must be ISO-8601") from error
    if parsed.tzinfo is None or parsed.utcoffset() is None:
        raise ApplicationInputError("approval.approved_at_utc must include a timezone")
    return parsed.astimezone(timezone.utc).isoformat().replace("+00:00", "Z")


def _capture(pipe: Any, state: dict[str, Any], key: str) -> None:
    kept = bytearray()
    truncated = False
    while True:
        chunk = pipe.read(8192)
        if not chunk:
            break
        remaining = _MAX_OUTPUT_BYTES - len(kept)
        if remaining > 0:
            kept.extend(chunk[:remaining])
        if len(chunk) > remaining:
            truncated = True
    state[key] = bytes(kept).decode("utf-8", errors="replace")
    state[key + "_truncated"] = truncated


def _run_one(
    command: tuple[str, ...],
    root: Path,
    process_factory: Callable[..., Any],
) -> dict[str, Any]:
    environment = {key: os.environ[key] for key in _ENV_KEYS if key in os.environ}
    environment.update({"CI": "1", "PYTHONNOUSERSITE": "1", "PIP_NO_INPUT": "1"})
    started = datetime.now(timezone.utc)
    try:
        process = process_factory(
            list(command),
            cwd=str(root),
            env=environment,
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            shell=False,
            close_fds=True,
        )
    except OSError as error:
        return {
            "argv": list(command), "status": "launch_error", "return_code": None,
            "stdout": "", "stderr": str(error)[:2048],
            "stdout_truncated": False, "stderr_truncated": False,
        }

    capture: dict[str, Any] = {}
    stdout_thread = threading.Thread(target=_capture, args=(process.stdout, capture, "stdout"), daemon=True)
    stderr_thread = threading.Thread(target=_capture, args=(process.stderr, capture, "stderr"), daemon=True)
    stdout_thread.start()
    stderr_thread.start()
    timed_out = False
    try:
        return_code = process.wait(timeout=_MAX_RUNTIME_SECONDS)
    except subprocess.TimeoutExpired:
        timed_out = True
        process.kill()
        return_code = process.wait()
    stdout_thread.join(timeout=5)
    stderr_thread.join(timeout=5)
    ended = datetime.now(timezone.utc)
    return {
        "argv": list(command),
        "status": "timed_out" if timed_out else ("passed" if return_code == 0 else "failed"),
        "return_code": return_code,
        "started_at_utc": started.isoformat().replace("+00:00", "Z"),
        "ended_at_utc": ended.isoformat().replace("+00:00", "Z"),
        "stdout": capture.get("stdout", ""),
        "stderr": capture.get("stderr", ""),
        "stdout_truncated": capture.get("stdout_truncated", False),
        "stderr_truncated": capture.get("stderr_truncated", False),
    }


def run(
    payload: dict[str, Any],
    *,
    process_factory: Callable[..., Any] = subprocess.Popen,
) -> dict[str, Any]:
    """Execute one allow-listed preset after plan-bound, explicit risk approval."""
    data = require_object(payload)
    if set(data) != {"workspace_root", "scaffold", "approval", "preset"}:
        raise ApplicationInputError("workspace_verify requires exactly workspace_root, scaffold, approval and preset")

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
    plan = require_object(scaffold.get("plan"), "scaffold.plan")
    plan_id = require_text(plan.get("plan_id"), "scaffold.plan.plan_id")
    approval = require_object(data["approval"], "approval")
    required = {
        "approved", "plan_id", "approved_by", "approved_at_utc",
        "scope", "acknowledged_execution_risk", "trusted_local_workspace",
    }
    if set(approval) != required:
        raise ApplicationInputError("approval record has missing or unknown fields")
    if approval["approved"] is not True or approval["acknowledged_execution_risk"] is not True:
        raise ApplicationInputError("explicit approval and execution-risk acknowledgement are required")
    if approval["trusted_local_workspace"] is not True:
        raise ApplicationInputError("operator must explicitly mark this as a trusted local workspace")
    if approval["scope"] != "execute-approved-test-preset":
        raise ApplicationInputError("approval scope must be execute-approved-test-preset")
    if approval["plan_id"] != plan_id:
        raise ApplicationInputError("approval plan_id does not match the scaffold plan")
    approved_by = require_text(approval["approved_by"], "approval.approved_by")
    approved_at = _timestamp(approval["approved_at_utc"])
    preset = data["preset"]
    if not isinstance(preset, str) or preset not in _PRESETS:
        raise ApplicationInputError(f"preset must be one of: {', '.join(sorted(_PRESETS))}")

    steps = []
    for command in _PRESETS[preset]:
        result = _run_one(command, root, process_factory)
        steps.append(result)
        if result["status"] != "passed":
            break

    status = "PASS" if len(steps) == len(_PRESETS[preset]) and all(
        step["status"] == "passed" for step in steps
    ) else "FAIL"
    return {
        "schema": "reaper.application-forge.workspace-verification.v1",
        "plan_id": plan_id,
        "preset": preset,
        "status": status,
        "step_count": len(steps),
        "steps": steps,
        "approval": {
            "approved_by": approved_by,
            "approved_at_utc": approved_at,
            "scope": approval["scope"],
            "identity_cryptographically_verified": False,
        },
        "execution_policy": {
            "shell": False,
            "command_allowlist_enforced": True,
            "environment_mode": "reduced-inherited-environment",
            "runtime_limit_seconds_per_step": _MAX_RUNTIME_SECONDS,
            "captured_output_limit_bytes_per_stream": _MAX_OUTPUT_BYTES,
            "network_isolated": False,
            "filesystem_isolated": False,
            "runs_as_current_user": True,
            "project_code_executed": True,
            "not_a_sandbox": True,
        },
    }
