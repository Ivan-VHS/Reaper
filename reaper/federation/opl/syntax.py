"""Immutable OPL v1 source syntax tree."""
from __future__ import annotations

from dataclasses import dataclass
from typing import TypeAlias

from .diagnostics import SourceSpan


@dataclass(frozen=True, slots=True)
class LiteralExpr:
    value: object
    span: SourceSpan


@dataclass(frozen=True, slots=True)
class FieldExpr:
    alias: str
    field: str
    span: SourceSpan


@dataclass(frozen=True, slots=True)
class ArrayExpr:
    items: tuple[Expr, ...]
    span: SourceSpan

@dataclass(frozen=True, slots=True)
class ConfigValueExpr:
    alias: str
    accessor: str
    key: str
    span: SourceSpan


@dataclass(frozen=True, slots=True)
class UnaryExpr:
    operator: str
    operand: Expr
    span: SourceSpan


@dataclass(frozen=True, slots=True)
class BinaryExpr:
    left: Expr
    operator: str
    right: Expr
    span: SourceSpan


Expr: TypeAlias = LiteralExpr | FieldExpr | ConfigValueExpr | ArrayExpr | UnaryExpr | BinaryExpr


@dataclass(frozen=True, slots=True)
class WorkspaceDecl:
    name: str
    root: str = "."
    max_files: int = 128
    max_file_bytes: int = 512 * 1024 * 1024
    span: SourceSpan | None = None


@dataclass(frozen=True, slots=True)
class PolicyDecl:
    name: str
    mode: str = "read_only"
    allowed_architectures: tuple[str, ...] = ()
    require_signature: bool = False
    span: SourceSpan | None = None


@dataclass(frozen=True, slots=True)
class InspectStmt:
    kind: str
    path: str
    alias: str
    span: SourceSpan


@dataclass(frozen=True, slots=True)
class RequireStmt:
    expression: Expr
    message: str | None
    span: SourceSpan


@dataclass(frozen=True, slots=True)
class ReportStmt:
    format: str
    span: SourceSpan


Statement: TypeAlias = InspectStmt | RequireStmt | ReportStmt


@dataclass(frozen=True, slots=True)
class Program:
    version: int
    workspace: WorkspaceDecl | None
    policy: PolicyDecl | None
    statements: tuple[Statement, ...]
    span: SourceSpan
