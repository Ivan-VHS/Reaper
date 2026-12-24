"""Versioned, immutable OPL intermediate representation."""
from __future__ import annotations

from dataclasses import dataclass
from typing import TypeAlias

from .diagnostics import SourceSpan


@dataclass(frozen=True, slots=True)
class WorkspaceIR:
    name: str
    root: str
    max_files: int
    max_file_bytes: int


@dataclass(frozen=True, slots=True)
class PolicyIR:
    name: str
    allowed_architectures: tuple[str, ...]
    require_signature: bool


@dataclass(frozen=True, slots=True)
class IRExpression:
    op: str
    value_type: str
    span: SourceSpan
    value: object = None
    alias: str | None = None
    field: str | None = None
    operator: str | None = None
    left: IRExpression | None = None
    right: IRExpression | None = None
    items: tuple[IRExpression, ...] = ()


@dataclass(frozen=True, slots=True)
class InspectInstruction:
    kind: str
    path: str
    alias: str
    span: SourceSpan


@dataclass(frozen=True, slots=True)
class RequireInstruction:
    expression: IRExpression
    message: str | None
    span: SourceSpan


@dataclass(frozen=True, slots=True)
class ReportInstruction:
    format: str
    span: SourceSpan


Instruction: TypeAlias = InspectInstruction | RequireInstruction | ReportInstruction


@dataclass(frozen=True, slots=True)
class ProgramIR:
    version: int
    workspace: WorkspaceIR
    policy: PolicyIR
    instructions: tuple[Instruction, ...]
    ir_schema: str = "opl.ir.v1"
