"""Semantic validation and lowering from OPL AST to typed IR."""
from __future__ import annotations

from .diagnostics import OplDiagnostic
from .ir import (
    IRExpression,
    InspectInstruction,
    PolicyIR,
    ProgramIR,
    ReportInstruction,
    RequireInstruction,
    WorkspaceIR,
)
from .syntax import (
    ArrayExpr,
    BinaryExpr,
    ConfigValueExpr,
    Expr,
    FieldExpr,
    InspectStmt,
    LiteralExpr,
    Program,
    RequireStmt,
    UnaryExpr,
)

COMMON_FIELDS = {
    "path": "string",
    "kind": "string",
    "size_bytes": "int",
    "sha256": "string",
}
BINARY_FIELDS = {
    "machine": "string",
    "architecture": "string",
    "subsystem": "string",
    "pe_format": "string",
    "section_count": "int",
    "is_dll": "bool",
    "is_executable_image": "bool",
    "driver_candidate": "bool",
    "warnings": "string[]",
    "import_libraries": "string[]",
    "imports": "string[]",
    "exports": "string[]",
    "authenticode_status": "string",
}
ARTIFACT_FIELDS = {
    "inf": {
        **COMMON_FIELDS,
        "provider": "string",
        "class": "string",
        "class_guid": "string",
        "driver_version": "string",
        "catalog_file": "string",
        "hardware_ids": "string[]",
        "architectures": "string[]",
        "target_verdict": "string",
    },
    "udrv": {
        **COMMON_FIELDS,
        "package_id": "string",
        "version": "string",
        "files_verified": "int",
        "total_bytes": "int",
        "container": "string",
        "manifest_sha256": "string",
    },
    "pe": {**COMMON_FIELDS, **BINARY_FIELDS},
    "driver": {**COMMON_FIELDS, **BINARY_FIELDS},
    "dll": {**COMMON_FIELDS, **BINARY_FIELDS},
    "config": {
        **COMMON_FIELDS,
        "format": "string",
        "keys": "string[]",
        "section_count": "int",
        "value_count": "int",
    },
}
_BINARY_KINDS = {"pe", "driver", "dll"}
_ARCHITECTURE_KINDS = _BINARY_KINDS | {"inf"}


def _error(message: str, span) -> OplDiagnostic:
    return OplDiagnostic("OPL-E201", message, span)


def _validate_relative_path(value: str, label: str, span) -> None:
    if (
        not value
        or "\x00" in value
        or "\\" in value
        or value.startswith("/")
        or (len(value) >= 2 and value[1] == ":")
    ):
        raise _error(f"{label} must be a relative POSIX path", span)
    parts = value.split("/")
    if any(part in {"", ".."} for part in parts):
        raise _error(f"{label} cannot contain empty or parent path components", span)
    if label == "artifact path" and any(part == "." for part in parts):
        raise _error("artifact path cannot contain current-directory components", span)
    if label == "workspace root" and value != "." and any(part == "." for part in parts):
        raise _error("workspace root cannot contain current-directory components", span)


def _expression_type(expression: Expr, aliases: dict[str, str]) -> IRExpression:
    if isinstance(expression, LiteralExpr):
        if isinstance(expression.value, bool):
            value_type = "bool"
        elif isinstance(expression.value, int):
            value_type = "int"
        elif isinstance(expression.value, str):
            value_type = "string"
        else:
            raise _error("unsupported literal type", expression.span)
        return IRExpression("literal", value_type, expression.span, value=expression.value)

    if isinstance(expression, FieldExpr):
        kind = aliases.get(expression.alias)
        if kind is None:
            raise _error(f"unknown artifact alias {expression.alias!r}", expression.span)
        field_type = ARTIFACT_FIELDS[kind].get(expression.field)
        if field_type is None:
            raise _error(f"unknown field {expression.field!r} for artifact kind {kind}", expression.span)
        return IRExpression("field", field_type, expression.span, alias=expression.alias, field=expression.field)

    if isinstance(expression, ConfigValueExpr):
        kind = aliases.get(expression.alias)
        if kind is None:
            raise _error(f"unknown artifact alias {expression.alias!r}", expression.span)
        if kind != "config":
            raise _error("typed value accessors are available only on config artifacts", expression.span)
        key_parts = expression.key.split(".")
        if (
            not expression.key
            or "\\" in expression.key
            or "\x00" in expression.key
            or any(not part for part in key_parts)
        ):
            raise _error("config key must be a non-empty dotted path without empty segments", expression.span)
        value_type = {"string": "string", "integer": "int", "boolean": "bool"}[expression.accessor]
        return IRExpression(
            "config_value", value_type, expression.span,
            value=expression.key, alias=expression.alias, field=expression.accessor,
        )

    if isinstance(expression, ArrayExpr):
        if not expression.items:
            raise _error("empty arrays are not supported in expressions", expression.span)
        items = tuple(_expression_type(item, aliases) for item in expression.items)
        if any(item.value_type != "string" for item in items):
            raise _error("OPL v1 expression arrays must contain only strings", expression.span)
        return IRExpression("array", "string[]", expression.span, items=items)

    if isinstance(expression, UnaryExpr):
        operand = _expression_type(expression.operand, aliases)
        if expression.operator == "not" and operand.value_type != "bool":
            raise _error("operator not requires a boolean operand", expression.span)
        return IRExpression("unary", "bool", expression.span, operator=expression.operator, left=operand)

    if isinstance(expression, BinaryExpr):
        left = _expression_type(expression.left, aliases)
        right = _expression_type(expression.right, aliases)
        operator = expression.operator
        if operator in {"and", "or"}:
            if left.value_type != "bool" or right.value_type != "bool":
                raise _error(f"operator {operator} requires boolean operands", expression.span)
            result_type = "bool"
        elif operator in {"==", "!="}:
            if left.value_type != right.value_type or left.value_type.endswith("[]"):
                raise _error("equality operands must have the same scalar type", expression.span)
            result_type = "bool"
        elif operator in {"<", "<=", ">", ">="}:
            if left.value_type != right.value_type or left.value_type not in {"int", "string"}:
                raise _error("ordering requires two integers or two strings", expression.span)
            result_type = "bool"
        elif operator == "in":
            if left.value_type != "string" or right.value_type != "string[]":
                raise _error("operator in requires a string and a string array", expression.span)
            result_type = "bool"
        else:
            raise _error(f"unsupported operator {operator!r}", expression.span)
        return IRExpression(
            "binary", result_type, expression.span, operator=operator, left=left, right=right
        )

    raise _error("unsupported expression node", expression.span)


def compile_program(program: Program) -> ProgramIR:
    """Validate all aliases and expression types, then lower to immutable OPL IR."""
    aliases: dict[str, str] = {}
    inspect_statements = [item for item in program.statements if isinstance(item, InspectStmt)]
    for statement in inspect_statements:
        _validate_relative_path(statement.path, "artifact path", statement.span)
        if statement.alias in aliases:
            raise _error(f"duplicate artifact alias {statement.alias!r}", statement.span)
        aliases[statement.alias] = statement.kind

    policy_decl = program.policy
    allowed_architectures = policy_decl.allowed_architectures if policy_decl else ()
    require_signature = bool(policy_decl.require_signature) if policy_decl else False
    if require_signature and not any(kind in _BINARY_KINDS for kind in aliases.values()):
        raise _error("require_signature needs at least one PE, driver or DLL artifact", policy_decl.span if policy_decl else program.span)
    if allowed_architectures and not any(kind in _ARCHITECTURE_KINDS for kind in aliases.values()):
        raise _error("allowed_architectures needs at least one PE, driver, DLL or INF artifact", policy_decl.span if policy_decl else program.span)

    workspace_decl = program.workspace
    if workspace_decl is not None:
        _validate_relative_path(workspace_decl.root, "workspace root", workspace_decl.span)
    workspace = WorkspaceIR(
        name=workspace_decl.name if workspace_decl else "default",
        root=workspace_decl.root if workspace_decl else ".",
        max_files=workspace_decl.max_files if workspace_decl else 128,
        max_file_bytes=workspace_decl.max_file_bytes if workspace_decl else 512 * 1024 * 1024,
    )
    policy = PolicyIR(
        name=policy_decl.name if policy_decl else "read_only",
        allowed_architectures=tuple(allowed_architectures),
        require_signature=require_signature,
    )

    instructions = []
    for statement in program.statements:
        if isinstance(statement, InspectStmt):
            instructions.append(InspectInstruction(statement.kind, statement.path, statement.alias, statement.span))
        elif isinstance(statement, RequireStmt):
            expression = _expression_type(statement.expression, aliases)
            if expression.value_type != "bool":
                raise _error("require expression must be boolean", statement.expression.span)
            instructions.append(RequireInstruction(expression, statement.message, statement.span))
        else:
            instructions.append(ReportInstruction(statement.format, statement.span))

    if not any(isinstance(item, ReportInstruction) for item in instructions):
        instructions.append(ReportInstruction("json", program.span))
    return ProgramIR(program.version, workspace, policy, tuple(instructions))
