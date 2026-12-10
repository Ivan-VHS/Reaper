"""Typed AST v2 projection with deterministic IDs, bindings and byte spans."""

from __future__ import annotations

from dataclasses import dataclass
import math
from typing import Any

from ..parser import Node
from ..typecheck import BUILTIN_ARITY
from .effects import EFFECTS, EffectReport
from .types import TypeParseError, TypeRef, TypeSystem, parse_type


_BUILTIN_NAMES = frozenset(BUILTIN_ARITY) | frozenset({
    "ok", "err", "some", "none", "result_is_ok", "result_is_err",
    "result_value", "result_error", "option_is_some", "option_is_none",
    "option_value", "option_or", "len", "min", "max", "first", "last",
    "has_key", "get", "contains", "starts_with", "ends_with",
})


@dataclass(frozen=True, slots=True)
class TypedAstDiagnostic:
    code: str
    message: str
    line: int
    column: int
    severity: str = "warning"

    def as_dict(self) -> dict[str, object]:
        return {
            "code": self.code,
            "message": self.message,
            "line": self.line,
            "column": self.column,
            "severity": self.severity,
        }


@dataclass(frozen=True, slots=True)
class TypedAstResult:
    document: dict[str, Any]
    diagnostics: tuple[TypedAstDiagnostic, ...]

    @property
    def ok(self) -> bool:
        return not any(item.severity == "error" for item in self.diagnostics)


def _safe_value(value: Any) -> Any:
    if value is None or isinstance(value, (str, bool, int)):
        return value
    if isinstance(value, float):
        return value if math.isfinite(value) else repr(value)
    if isinstance(value, (tuple, list)):
        return [_safe_value(item) for item in value]
    if isinstance(value, dict):
        return {str(key): _safe_value(item) for key, item in value.items()}
    return repr(value)


def _node_span(node: Node) -> list[int]:
    start_token = getattr(node, "token", None)
    end_token = getattr(node, "end_token", None) or start_token
    start_span = getattr(start_token, "span", None)
    end_span = getattr(end_token, "span", None)
    if start_span is None:
        return [0, 0]
    start = int(getattr(start_span, "byte_start", 0))
    end = int(getattr(end_span, "byte_end", getattr(start_span, "byte_end", start)))
    return [start, max(start, end)]


def _node_location(node: Node) -> tuple[int, int]:
    token = getattr(node, "token", None)
    return (
        int(getattr(token, "line", 1)),
        int(getattr(token, "column", 1)),
    )


class _Resolver:
    def __init__(self, root: Node, types_by_node: dict[int, str]) -> None:
        self.types_by_node = types_by_node
        self.scopes: list[dict[str, dict[str, str]]] = [{}]
        self.symbols: list[dict[str, str]] = []
        self.binding_by_node: dict[int, str] = {}
        self.diagnostics: list[TypedAstDiagnostic] = []
        self._next_binding = 1
        for statement in root.children or []:
            if statement.kind == "function":
                name = statement.value[0]
                self._define(name, "function", statement, "Function")
        self._visit(root)

    def _define(self, name: str, kind: str, node: Node, type_name: str) -> str | None:
        if name in self.scopes[-1]:
            line, column = _node_location(node)
            self.diagnostics.append(TypedAstDiagnostic(
                "RPR-V2-0002",
                f"duplicate binding '{name}' in the same scope",
                line, column, "error",
            ))
            return self.scopes[-1][name]["id"]
        binding_id = f"b{self._next_binding:06d}"
        self._next_binding += 1
        record = {
            "id": binding_id,
            "name": name,
            "kind": kind,
            "type": type_name,
        }
        self.scopes[-1][name] = record
        self.symbols.append(record)
        return binding_id

    def _lookup(self, name: str) -> dict[str, str] | None:
        for scope in reversed(self.scopes):
            found = scope.get(name)
            if found is not None:
                return found
        return None

    def _visit_block_contents(self, block: Node, new_scope: bool = True) -> None:
        if new_scope:
            self.scopes.append({})
        for child in block.children or []:
            self._visit(child)
        if new_scope:
            self.scopes.pop()

    def _visit(self, node: Node) -> None:
        kind = node.kind
        children = node.children or []

        if kind == "program":
            for child in children:
                self._visit(child)
            return

        if kind == "function":
            name, parameters = node.value
            binding = self._lookup(name)
            if binding is not None:
                self.binding_by_node[id(node)] = binding["id"]
            self.scopes.append({})
            metadata = node.metadata or {}
            parameter_types = tuple(metadata.get("parameter_types", ()))
            for index, parameter in enumerate(parameters):
                declared = parameter_types[index] if index < len(parameter_types) else None
                self._define(parameter, "parameter", node, declared or "Any")
            if children:
                self._visit_block_contents(children[0], new_scope=False)
            self.scopes.pop()
            return

        if kind in {"declare", "register"}:
            if children:
                self._visit(children[0])
            if kind == "declare":
                name, mutable = node.value[:2]
                declared = (node.metadata or {}).get("declared_type")
                inferred = self.types_by_node.get(id(children[0]), "Any") if children else "Any"
                symbol_type = declared or inferred
                binding_id = self._define(name, "variable" if mutable else "constant", node, symbol_type)
            else:
                binding_id = self._define(node.value, "register", node, "Number")
            if binding_id is not None:
                self.binding_by_node[id(node)] = binding_id
            return

        if kind == "change":
            binding = self._lookup(node.value)
            if binding is not None:
                self.binding_by_node[id(node)] = binding["id"]
            else:
                line, column = _node_location(node)
                self.diagnostics.append(TypedAstDiagnostic(
                    "RPR-V2-W001",
                    f"assignment target '{node.value}' is unresolved at the typed-AST boundary",
                    line, column,
                ))
            for child in children:
                self._visit(child)
            return

        if kind == "name":
            binding = self._lookup(node.value)
            if binding is not None:
                self.binding_by_node[id(node)] = binding["id"]
            elif node.value not in _BUILTIN_NAMES:
                line, column = _node_location(node)
                self.diagnostics.append(TypedAstDiagnostic(
                    "RPR-V2-W001",
                    f"name '{node.value}' remains an Any host/import boundary",
                    line, column,
                ))
            return

        if kind == "each":
            if children:
                self._visit(children[0])
            self.scopes.append({})
            self._define(node.value, "iteration", node, "Any")
            if len(children) > 1:
                self._visit_block_contents(children[1], new_scope=False)
            self.scopes.pop()
            return

        if kind in {"when", "while"}:
            if children:
                self._visit(children[0])
            for branch in children[1:]:
                self._visit_block_contents(branch)
            return

        if kind == "block":
            self._visit_block_contents(node)
            return

        if kind == "import":
            _specifier, alias = node.value
            if alias:
                binding_id = self._define(alias, "module", node, "Module")
                if binding_id is not None:
                    self.binding_by_node[id(node)] = binding_id
            return

        if kind == "maza":
            _specifier, alias = node.value
            binding_id = self._define(alias, "module", node, "Module")
            if binding_id is not None:
                self.binding_by_node[id(node)] = binding_id
            return

        if kind == "export":
            if children:
                self._visit(children[0])
            elif isinstance(node.value, str) and self._lookup(node.value) is None:
                line, column = _node_location(node)
                self.diagnostics.append(TypedAstDiagnostic(
                    "RPR-V2-W001",
                    f"export '{node.value}' has no statically resolved local binding",
                    line, column,
                ))
            return

        for child in children:
            self._visit(child)


def build_typed_ast(
    source: str,
    source_id: str,
    root: Node,
    types_by_node: dict[int, str],
    effects: EffectReport,
) -> TypedAstResult:
    """Build the canonical v2 typed tree from the shared parser AST."""
    resolver = _Resolver(root, types_by_node)
    source_bytes = len(source.encode("utf-8"))
    type_system = TypeSystem()

    def check_annotation(annotation: str | None, node: Node, parameters: tuple[str, ...] = ()) -> None:
        if not annotation:
            return
        try:
            errors = type_system.validate(annotation, parameters)
        except TypeParseError as error:
            errors = (str(error),)
        for message in errors:
            line, column = _node_location(node)
            resolver.diagnostics.append(TypedAstDiagnostic(
                "RPR-V2-0010", message, line, column, "error"
            ))

    def inspect_types(node: Node) -> None:
        if node.kind == "declare":
            check_annotation((node.metadata or {}).get("declared_type"), node)
        elif node.kind == "function":
            metadata = node.metadata or {}
            parameters = tuple(metadata.get("type_parameters", ()))
            for annotation in metadata.get("parameter_types", ()):
                check_annotation(annotation, node, parameters)
            check_annotation(metadata.get("return_type"), node, parameters)
            for bounds in (metadata.get("trait_bounds", {}) or {}).values():
                for trait in bounds:
                    if trait not in {"Numeric", "Copy", "Clone", "Eq", "Ord", "Display"}:
                        line, column = _node_location(node)
                        resolver.diagnostics.append(TypedAstDiagnostic(
                            "RPR-V2-0011", f"unknown trait bound {trait}", line, column, "error"
                        ))
        for child in node.children or []:
            inspect_types(child)

    inspect_types(root)

    def encode(node: Node, ordinal: list[int]) -> dict[str, Any]:
        ordinal[0] += 1
        kind = node.kind
        if kind == "program" or kind == "block":
            inferred = "Unit"
        elif kind == "function":
            inferred = "Function"
        elif kind in {"declare", "register"}:
            inferred = resolver.types_by_node.get(
                id((node.children or [None])[0]), "Any"
            ) if node.children else "Any"
            declared = (node.metadata or {}).get("declared_type")
            if declared:
                inferred = declared
        else:
            inferred = types_by_node.get(id(node), "Unit")
        try:
            type_value = parse_type(inferred).as_dict()
        except (TypeParseError, TypeError):
            type_value = TypeRef("Any").as_dict()
        span = _node_span(node)
        if kind == "program":
            span = [0, source_bytes]
        data: dict[str, Any] = {
            "id": f"n{ordinal[0]:08d}",
            "kind": kind,
            "type": type_value,
            "effects": sorted(effects.node_effects.get(id(node), ())),
            "span": span,
            "value": _safe_value(node.value),
            "children": [encode(child, ordinal) for child in (node.children or [])],
        }
        binding_id = resolver.binding_by_node.get(id(node))
        if binding_id is not None:
            data["binding"] = binding_id
        metadata = node.metadata or {}
        if kind == "function":
            data["signature"] = {
                "type_parameters": list(metadata.get("type_parameters", ())),
                "trait_bounds": {
                    key: list(value)
                    for key, value in (metadata.get("trait_bounds", {}) or {}).items()
                },
                "parameter_types": list(metadata.get("parameter_types", ())),
                "return_type": metadata.get("return_type"),
                "declared_effects": (
                    None if metadata.get("effects") is None
                    else list(metadata.get("effects") or ())
                ),
            }
        return data

    document = {
        "schema": "reaper.typed-ast.v2",
        "source_id": source_id,
        "source_bytes": source_bytes,
        "bindings": sorted(resolver.symbols, key=lambda item: item["id"]),
        "root": encode(root, [0]),
    }
    diagnostics = tuple(resolver.diagnostics)
    structural = validate_typed_ast(document)
    if structural:
        diagnostics += tuple(structural)
    return TypedAstResult(document, diagnostics)


def validate_typed_ast(document: dict[str, Any]) -> tuple[TypedAstDiagnostic, ...]:
    """Validate identity, span, node-kind, effect and binding invariants."""
    diagnostics: list[TypedAstDiagnostic] = []
    if not isinstance(document, dict) or document.get("schema") != "reaper.typed-ast.v2":
        return (TypedAstDiagnostic(
            "RPR-V2-1000", "unsupported typed-AST schema", 1, 1, "error"
        ),)
    source_bytes = document.get("source_bytes")
    if type(source_bytes) is not int or source_bytes < 0:
        return (TypedAstDiagnostic(
            "RPR-V2-1001", "source_bytes must be a non-negative integer", 1, 1, "error"
        ),)
    bindings = document.get("bindings")
    if not isinstance(bindings, list):
        return (TypedAstDiagnostic(
            "RPR-V2-1002", "bindings must be an array", 1, 1, "error"
        ),)
    known_bindings = {
        item.get("id")
        for item in bindings
        if isinstance(item, dict) and isinstance(item.get("id"), str)
    }
    seen: set[str] = set()

    def visit(node: Any) -> None:
        if not isinstance(node, dict):
            diagnostics.append(TypedAstDiagnostic(
                "RPR-V2-1003", "AST node must be an object", 1, 1, "error"
            ))
            return
        node_id = node.get("id")
        if not isinstance(node_id, str) or not node_id:
            diagnostics.append(TypedAstDiagnostic(
                "RPR-V2-1004", "AST node id must be non-empty text", 1, 1, "error"
            ))
        elif node_id in seen:
            diagnostics.append(TypedAstDiagnostic(
                "RPR-V2-1005", f"duplicate AST node id {node_id}", 1, 1, "error"
            ))
        else:
            seen.add(node_id)
        span = node.get("span")
        if (
            not isinstance(span, list) or len(span) != 2
            or any(type(value) is not int for value in span)
            or span[0] < 0 or span[1] < span[0] or span[1] > source_bytes
        ):
            diagnostics.append(TypedAstDiagnostic(
                "RPR-V2-1006", "AST span must be an in-range UTF-8 byte interval", 1, 1, "error"
            ))
        node_effects = node.get("effects")
        if (
            not isinstance(node_effects, list)
            or any(item not in EFFECTS for item in node_effects)
            or len(node_effects) != len(set(node_effects))
        ):
            diagnostics.append(TypedAstDiagnostic(
                "RPR-V2-1007", "AST node contains an invalid or duplicate effect", 1, 1, "error"
            ))
        binding = node.get("binding")
        if binding is not None and binding not in known_bindings:
            diagnostics.append(TypedAstDiagnostic(
                "RPR-V2-1008", f"AST node refers to unknown binding {binding}", 1, 1, "error"
            ))
        children = node.get("children")
        if not isinstance(children, list):
            diagnostics.append(TypedAstDiagnostic(
                "RPR-V2-1009", "AST node children must be an array", 1, 1, "error"
            ))
            return
        for child in children:
            visit(child)

    if not isinstance(document.get("source_id"), str) or not document["source_id"]:
        diagnostics.append(TypedAstDiagnostic(
            "RPR-V2-1010", "source_id must be non-empty text", 1, 1, "error"
        ))
    root = document.get("root")
    if not isinstance(root, dict) or root.get("kind") != "program":
        diagnostics.append(TypedAstDiagnostic(
            "RPR-V2-1011", "typed-AST root must be a program node", 1, 1, "error"
        ))
    else:
        visit(root)
    return tuple(diagnostics)
