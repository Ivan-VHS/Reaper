"""Source-positioned diagnostics for the OPlague Language."""
from __future__ import annotations

from dataclasses import dataclass


@dataclass(frozen=True, slots=True)
class SourceSpan:
    offset: int
    length: int
    line: int
    column: int


class OplDiagnostic(ValueError):
    """A stable, user-facing OPL diagnostic."""

    def __init__(self, code: str, message: str, span: SourceSpan | None = None) -> None:
        self.code = code
        self.message = message
        self.span = span
        location = f" at {span.line}:{span.column}" if span is not None else ""
        super().__init__(f"{code}{location}: {message}")


def diagnostic(code: str, message: str, span: SourceSpan | None = None) -> OplDiagnostic:
    return OplDiagnostic(code, message, span)
