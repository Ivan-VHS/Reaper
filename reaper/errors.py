"""Typed compiler, parser, and runtime errors with optional source context."""
from __future__ import annotations

from typing import Any

from .source import Span


# Stable language-level failure taxonomy. The action field is guidance for callers;
# it never performs an implicit retry or changes program control flow.
FAILURE_KINDS: dict[str, dict[str, Any]] = {
    "error": {"code": "RPR-R0100", "retryable": False, "severity": "error", "action": "inspect"},
    "bug": {"code": "RPR-B0100", "retryable": False, "severity": "error", "action": "inspect-source"},
    "glitch": {"code": "RPR-G0100", "retryable": True, "severity": "warning", "action": "retry-with-bounded-backoff"},
    "mistake": {"code": "RPR-M0100", "retryable": False, "severity": "error", "action": "correct-input"},
    "fault": {"code": "RPR-F0100", "retryable": True, "severity": "error", "action": "restore-resource-or-environment"},
    "flaw": {"code": "RPR-L0100", "retryable": False, "severity": "error", "action": "review-invariant-or-design"},
    "defect": {"code": "RPR-D0100", "retryable": False, "severity": "error", "action": "repair-component-contract"},
    "blunder": {"code": "RPR-U0100", "retryable": False, "severity": "error", "action": "correct-call-sequence"},
    "screwup": {"code": "RPR-S0100", "retryable": False, "severity": "error", "action": "correct-procedure"},
    "issue": {"code": "RPR-I0100", "retryable": False, "severity": "warning", "action": "triage-condition"},
}


class FailureContext(str):
    """String-compatible caught failure carrying stable typed metadata."""

    def __new__(
        cls,
        message: str,
        *,
        kind: str,
        code: str,
        retryable: bool,
        severity: str,
        action: str,
    ) -> "FailureContext":
        value = super().__new__(cls, message)
        value.kind = kind
        value.code = code
        value.retryable = retryable
        value.severity = severity
        value.action = action
        return value


class ReaperError(Exception):
    """Base class for user-facing Reaper errors.

    The text representation stays backwards-compatible. Structured fields allow
    CLI, Studio, LSP, and runtime adapters to share one diagnostic contract.
    """

    def __init__(
        self,
        message: str,
        *,
        code: str | None = None,
        stage: str | None = None,
        span: Span | None = None,
        syntax_mode: str | None = None,
        details: dict[str, Any] | None = None,
    ) -> None:
        super().__init__(message)
        self.code = code
        self.stage = stage
        self.span = span
        self.syntax_mode = syntax_mode or getattr(span, "syntax_mode", None)
        self.details = dict(details or {})


class LexError(ReaperError):
    """Raised when source text cannot be tokenized."""

    def __init__(
        self,
        message: str,
        span: object | None = None,
        syntax_mode: str | None = None,
        locale: str | None = None,
    ) -> None:
        super().__init__(message)
        self.message = message
        self.span = span
        self.syntax_mode = syntax_mode
        self.locale = locale


class ParseError(ReaperError):
    """Raised when tokens do not form a valid Reaper program."""

    def __init__(
        self,
        message: str,
        span: object | None = None,
        syntax_mode: str | None = None,
        locale: str | None = None,
    ) -> None:
        super().__init__(message)
        self.message = message
        self.span = span
        self.syntax_mode = syntax_mode
        self.locale = locale


class ReaperRuntimeError(ReaperError):
    """Raised for invalid operations while a Reaper program is running."""

    def __init__(
        self,
        message: str,
        *,
        kind: str = "error",
        retryable: bool = False,
        severity: str = "error",
        action: str = "inspect",
        **kwargs: Any,
    ) -> None:
        self.kind = kind
        self.retryable = bool(retryable)
        self.severity = severity
        self.action = action
        details = dict(kwargs.pop("details", {}) or {})
        details.setdefault("failure", {
            "kind": kind,
            "retryable": self.retryable,
            "severity": severity,
            "action": action,
        })
        super().__init__(message, details=details, **kwargs)

    def as_failure_context(self) -> FailureContext:
        return FailureContext(
            str(self),
            kind=self.kind,
            code=self.code or "RPR-R0001",
            retryable=self.retryable,
            severity=self.severity,
            action=self.action,
        )


class ExecutionLimitError(ReaperRuntimeError):
    """Raised when a program exceeds its configured instruction budget."""
