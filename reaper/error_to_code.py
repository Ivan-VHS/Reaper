"""Turn typed Reaper runtime failures into safe, reviewable repair artifacts.

This module never edits source files or applies generated code. Retry is available
only for explicitly idempotent operations that fail with a retryable transient
(glitch) diagnostic.
"""
from __future__ import annotations

import hashlib
import json
import math
import re
import time
from collections.abc import Callable
from typing import Any, TypeVar

from .diagnostic_catalog import diagnose_exception, explain_diagnostic
from .errors import FAILURE_KINDS, ReaperRuntimeError

SCHEMA = "reaper.runtime-error-to-code.v1"
_OPERATION_ID = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._:-]{0,127}$")
_SHA256 = re.compile(r"^[0-9a-f]{64}$")
_SAFE_ACTION = re.compile(r"^[a-z][a-z0-9._:-]{0,63}$")
_SAFE_STAGE = re.compile(r"^[a-z][a-z0-9_-]{0,31}$")
T = TypeVar("T")


def _validate_inputs(operation_id: str, input_fingerprint: str | None) -> None:
    if not isinstance(operation_id, str) or not _OPERATION_ID.fullmatch(operation_id):
        raise ValueError("operation_id must be 1-128 safe ASCII identifier characters")
    if input_fingerprint is not None and (
        not isinstance(input_fingerprint, str) or not _SHA256.fullmatch(input_fingerprint)
    ):
        raise ValueError("input_fingerprint must be a lowercase SHA-256 hex digest")


def _retry_settings(
    *,
    attempts: int,
    base_delay_seconds: float,
    max_delay_seconds: float,
    sleeper: Callable[[float], Any],
) -> tuple[int, float, float]:
    if isinstance(attempts, bool) or not isinstance(attempts, int) or not 1 <= attempts <= 5:
        raise ValueError("attempts must be an integer between 1 and 5")
    if not callable(sleeper):
        raise ValueError("sleeper must be callable")
    try:
        base_delay = float(base_delay_seconds)
        max_delay = float(max_delay_seconds)
    except (TypeError, ValueError, OverflowError) as error:
        raise ValueError("retry delays must be finite numbers") from error
    if (
        not math.isfinite(base_delay)
        or not math.isfinite(max_delay)
        or base_delay < 0
        or max_delay < base_delay
        or max_delay > 2.0
    ):
        raise ValueError("retry delays must satisfy 0 <= base <= max <= 2 seconds")
    return attempts, base_delay, max_delay


def _handler_code() -> str:
    return (
        "from reaper.error_to_code import execute_with_amplification\n\n"
        "def run_with_recovery(operation):\n"
        "    return execute_with_amplification(\n"
        "        operation,\n"
        '        operation_id="replace-with-stable-operation-id",\n'
        "        idempotent=True,\n"
        "        attempts=3,\n"
        "    )\n"
    )


def _test_scaffold(kind: str, code: str) -> str:
    return (
        "import unittest\n"
        "from reaper.diagnostic_catalog import diagnose_exception\n"
        "from reaper.errors import ReaperRuntimeError\n\n"
        "class RuntimeFailureContractTests(unittest.TestCase):\n"
        "    def test_failure_keeps_its_stable_diagnostic(self):\n"
        f"        error = ReaperRuntimeError('fixture failure', kind={kind!r})\n"
        "        diagnostic = diagnose_exception(error)\n"
        f"        self.assertEqual(diagnostic.code, {code!r})\n"
        f"        self.assertEqual(error.kind, {kind!r})\n"
        "\n"
        "if __name__ == '__main__':\n"
        "    unittest.main()\n"
    )


def amplify_runtime_error(
    error: ReaperRuntimeError,
    *,
    operation_id: str,
    idempotent: bool = False,
    input_fingerprint: str | None = None,
) -> dict[str, Any]:
    """Build a deterministic report without copying user messages or payloads."""
    if not isinstance(error, ReaperRuntimeError):
        raise TypeError("error must be a ReaperRuntimeError")
    if not isinstance(idempotent, bool):
        raise TypeError("idempotent must be an explicit boolean")
    _validate_inputs(operation_id, input_fingerprint)
    diagnostic = diagnose_exception(error)
    definition = explain_diagnostic(diagnostic.code) or {}
    raw_kind = getattr(error, "kind", "error")
    kind = raw_kind if isinstance(raw_kind, str) and raw_kind in FAILURE_KINDS else "unclassified"
    spec = FAILURE_KINDS.get(kind, {})
    raw_action = getattr(error, "action", spec.get("action", "inspect"))
    action = raw_action if isinstance(raw_action, str) and _SAFE_ACTION.fullmatch(raw_action) else spec.get("action", "inspect")
    raw_stage = getattr(error, "stage", None) or "runtime"
    stage = raw_stage if isinstance(raw_stage, str) and _SAFE_STAGE.fullmatch(raw_stage) else "runtime"
    raw_severity = getattr(error, "severity", "error")
    severity = raw_severity if isinstance(raw_severity, str) and raw_severity in {"error", "warning", "info"} else "error"
    retry_eligible = bool(
        idempotent and kind == "glitch" and getattr(error, "retryable", False)
    )
    report_identity = {
        "schema": SCHEMA,
        "operation_id": operation_id,
        "kind": kind,
        "code": diagnostic.code,
        "idempotent": bool(idempotent),
        "input_fingerprint": input_fingerprint,
    }
    report_id = hashlib.sha256(
        json.dumps(report_identity, sort_keys=True, separators=(",", ":")).encode("utf-8")
    ).hexdigest()

    handler = {
        "state": "generated" if retry_eligible else "not-generated",
        "language": "python",
        "code": _handler_code() if retry_eligible else None,
        "reason": (
            "Explicitly idempotent transient operation; handler remains opt-in."
            if retry_eligible else
            "No automatic handler: inspect the root cause and author a targeted repair."
        ),
    }
    return {
        "schema": SCHEMA,
        "report_id": report_id,
        "operation_id": operation_id,
        "input_fingerprint": input_fingerprint,
        "diagnostic": {
            "code": diagnostic.code,
            "kind": kind,
            "severity": severity,
            "stage": stage,
            "retryable": bool(getattr(error, "retryable", False)),
            "recommended_action": action,
        },
        "root_cause": {
            "summary": definition.get("summary", "No specific diagnostic summary is available."),
            "likely_causes": definition.get("causes", "Inspect the owning subsystem and its contract."),
        },
        "repair": {
            "state": "review-required",
            "action": action,
            "automatic_execution": False,
            "human_review_required": True,
        },
        "handler": handler,
        "regression_test": {
            "state": "scaffold",
            "language": "python",
            "code": _test_scaffold(kind, diagnostic.code),
            "verification_note": (
                "This scaffold verifies diagnostic classification only. Add a reproduction "
                "of the original root cause and the corrected behavior before marking the defect fixed."
            ),
        },
        "retry": {
            "eligible": retry_eligible,
            "max_attempts": 3 if retry_eligible else 1,
            "policy": (
                "Retry only RPR-G transient glitches after explicit idempotency opt-in."
                if retry_eligible else
                "No automatic retry. Restore or repair the owning component, then verify its state."
            ),
        },
    }


def run_with_bounded_retry(
    operation: Callable[[], T],
    *,
    idempotent: bool,
    attempts: int = 3,
    base_delay_seconds: float = 0.05,
    max_delay_seconds: float = 0.5,
    sleeper: Callable[[float], Any] = time.sleep,
    retryable: Callable[[Exception], bool] | None = None,
) -> T:
    """Run an idempotent operation with a small, explicit transient retry budget."""
    if not callable(operation):
        raise ValueError("operation must be callable")
    if idempotent is not True:
        raise ValueError("bounded retry requires idempotent=True")
    if retryable is not None and not callable(retryable):
        raise ValueError("retryable must be callable when provided")
    attempts, base_delay, max_delay = _retry_settings(
        attempts=attempts,
        base_delay_seconds=base_delay_seconds,
        max_delay_seconds=max_delay_seconds,
        sleeper=sleeper,
    )

    def is_retryable(error: Exception) -> bool:
        typed_transient = (
            isinstance(error, ReaperRuntimeError)
            and error.kind == "glitch"
            and error.retryable
        )
        return typed_transient and (retryable(error) if retryable is not None else True)

    for attempt in range(attempts):
        try:
            return operation()
        except Exception as error:
            if attempt + 1 >= attempts or not is_retryable(error):
                raise
            delay = min(base_delay * (2 ** attempt), max_delay)
            if delay > 0:
                sleeper(delay)
    raise RuntimeError("bounded retry exited without a result")


def execute_with_amplification(
    operation: Callable[[], T],
    *,
    operation_id: str,
    idempotent: bool = False,
    attempts: int = 3,
    base_delay_seconds: float = 0.05,
    max_delay_seconds: float = 0.5,
    sleeper: Callable[[float], Any] = time.sleep,
    input_fingerprint: str | None = None,
    retryable: Callable[[Exception], bool] | None = None,
) -> T:
    """Execute once or retry only a typed, idempotent transient operation.

    On a typed Reaper failure, attach a sanitized amplification report to the
    exception and re-raise the original exception with its traceback intact.
    """
    if not callable(operation):
        raise ValueError("operation must be callable")
    if not isinstance(idempotent, bool):
        raise TypeError("idempotent must be an explicit boolean")
    if retryable is not None and not callable(retryable):
        raise ValueError("retryable must be callable when provided")
    _validate_inputs(operation_id, input_fingerprint)
    _retry_settings(
        attempts=attempts,
        base_delay_seconds=base_delay_seconds,
        max_delay_seconds=max_delay_seconds,
        sleeper=sleeper,
    )

    try:
        if idempotent:
            return run_with_bounded_retry(
                operation,
                idempotent=True,
                attempts=attempts,
                base_delay_seconds=base_delay_seconds,
                max_delay_seconds=max_delay_seconds,
                sleeper=sleeper,
                retryable=retryable,
            )
        return operation()
    except ReaperRuntimeError as error:
        error.amplification = amplify_runtime_error(
            error,
            operation_id=operation_id,
            idempotent=idempotent,
            input_fingerprint=input_fingerprint,
        )
        raise
