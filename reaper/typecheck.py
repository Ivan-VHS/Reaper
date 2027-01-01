"""Conservative static type analysis for the existing Reaper language.

The checker infers types from the current .rpr grammar. It does not add syntax
or change runtime semantics; unknown values remain Any so modules and explicit
FFI boundaries can be checked without pretending to know their host contracts.
"""
from __future__ import annotations

import argparse
import json
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from .errors import ReaperError
from .effects import CALLBACK_ARGUMENTS, SUPPORTED_EFFECTS
from .parser import Node, parse
from .fixed_width import fixed_integer_fits, is_fixed_integer_type
from .shellfish_taxonomy import SHELLFISH_FUNCTION_NAMES

def _integer_literal_value(node: Node) -> int | None:
    if node.kind == "literal" and isinstance(node.value, int) and not isinstance(node.value, bool):
        return node.value
    if node.kind == "unary" and node.value == "-" and len(node.children or []) == 1:
        child = (node.children or [])[0]
        value = _integer_literal_value(child)
        return -value if value is not None else None
    return None



ANY = "Any"
NOTHING = "Nothing"
NUMERIC = {"Int", "Float", "Number", "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64", "isize", "usize"}

SUPPORTED_EFFECTS = frozenset({
    "io", "mmio", "irq", "dma", "clock", "process", "network",
    "unsafe", "alloc", "panic",
})
SUPPORTED_TRAITS = frozenset({"Numeric", "Copy", "Clone", "Eq", "Ord", "Display"})
BUILTIN_EFFECTS: dict[str, str] = {
    "say": "io", "ask": "io",
    "file_open": "io", "file_read": "io", "file_write": "io",
    "file_close": "io", "with_file": "io",
    "read_json": "io", "write_json": "io",
    "app_run": "process",
    "ffi_open": "unsafe", "ffi_bind": "unsafe", "ffi_close": "unsafe",
    "pytyliki_open": "unsafe",
    "heap_collect": "alloc", "region_begin": "alloc", "region_end": "alloc",
    "range": "alloc", "push": "alloc", "map": "alloc", "keep": "alloc",
    "filter": "alloc", "partition": "alloc", "distribute": "alloc",
    "proportional_split": "alloc", "chunk": "alloc", "take": "alloc",
    "drop": "alloc", "flatten": "alloc", "reverse": "alloc", "unique": "alloc",
    "sorted": "alloc", "sort_by": "alloc", "split": "alloc", "join": "alloc",
    "replace": "alloc", "trim": "alloc", "lower": "alloc", "upper": "alloc",
    "maza_status": "network", "maza_links": "network",
    "maza_refresh": "network", "maza_detach": "network",
}

BUILTIN_ARITY: dict[str, tuple[int, int | None]] = {
    "ok": (1, 2), "err": (1, 4), "some": (1, 1), "none": (0, 0),
    "result_is_ok": (1, 1), "result_is_err": (1, 1),
    "result_value": (1, 1), "result_error": (1, 1),
    "option_is_some": (1, 1), "option_is_none": (1, 1),
    "option_value": (1, 1), "option_or": (2, 2),
    "map_ok": (2, 2), "map_err": (2, 2), "zip_ok": (2, 2), "zip3_ok": (3, 3),
    "divmod_euclidean": (2, 2), "euclidean_divmod": (2, 2),
    "quotient": (2, 2), "remainder": (2, 2), "is_divisible": (2, 2),
    "partition": (2, 2), "distribute": (2, 2), "proportional_split": (2, 2),
    "size": (1, 1), "len": (1, 1), "text": (1, 1), "to_str": (1, 1),
    "number": (1, 1), "to_int": (1, 2), "kind": (1, 1),
    "is_finite": (1, 1), "try_int": (1, 1), "try_float": (1, 1),
    "try_rfc3339": (1, 1), "parse_rfc3339": (1, 1), "json_encode": (1, 1), "json_decode": (1, 1),
    "absolute_path": (1, 1), "path_join": (1, None), "path_name": (1, 1),
    "path_stem": (1, 1), "path_suffix": (1, 1), "path_exists": (1, 1),
    "path_is_file": (1, 1), "path_is_dir": (1, 1), "program_args": (0, 0),
    "max_or": (2, 2), "split_limit": (3, 3), "extend": (2, 2),
    "result_map": (2, 2), "result_bind": (2, 2), "result_and_then": (2, 2),
    "result_recover": (2, 2), "result_or": (2, 2), "unwrap_or": (2, 2),
    "coalesce": (2, 2),
    "sha256_text": (1, 1), "hmac_sha256_text": (2, 2),
    "constant_time_text_equal": (2, 2), "secure_random_hex": (1, 1),
    "secure_random_int": (2, 2), "secure_random_token": (0, 1),
    "unix_time_ns": (0, 0), "monotonic_time_ns": (0, 0),
    "sleep_ms": (1, 1), "utc_now_rfc3339": (0, 0),
    "has_key": (2, 2), "get": (2, 3),
    "range": (1, 3), "push": (2, 2), "first": (1, 1), "rest": (1, 1),
    "sum": (1, 1), "min": (1, 1), "max": (1, 1),
    "filter_entries": (2, 2),
    "abs": (1, 1), "floor": (1, 1), "sqrt": (1, 1),
    "sorted": (1, 3), "sort": (1, 3), "sort_by": (2, 3),
    "program_args": (0, 0), "args": (0, 0),
    "json_encode": (1, 1), "json_decode": (1, 1),
    "json_text": (1, 1), "json_parse": (1, 1),
    "map": (2, 2), "keep": (2, 2), "filter": (2, 2), "fold": (3, 3),
    "reduce": (3, 3), "chunk": (2, 2), "take": (2, 2), "drop": (2, 2),
    "flatten": (1, 1), "reverse": (1, 1), "unique": (1, 1),
    "split": (2, 2), "join": (2, 2), "trim": (1, 1), "lower": (1, 1),
    "upper": (1, 1), "replace": (3, 4), "contains": (2, 2),
    "starts_with": (2, 2), "ends_with": (2, 2), "say": (1, None),
    "ask": (1, 1), "assert": (1, 2), "token_catalog": (0, 1),
    "token_info": (1, 1), "token_is_reserved": (1, 1),
    "consent_check": (4, 4), "consent_revoke": (1, 1),
    "file_open": (1, 2), "file_read": (1, 1), "file_write": (2, 2),
    "file_format": (1, 1), "file_kind": (1, 1), "file_backend": (1, 1),
    "file_is_text": (1, 1), "file_is_generated": (1, 1), "file_is_artifact": (1, 1),
    "file_is_secret": (1, 1), "file_format_registry": (0, 0),
    "file_is_test": (1, 1),
    "file_close": (1, 1), "with_file": (3, 3), "resource_stats": (0, 0),
    "heap_stats": (0, 0), "heap_collect": (0, 0), "region_begin": (0, 0),
    "read_json": (1, 1), "write_json": (2, 2), "app_run": (2, 2),
    "region_end": (1, 1), "ffi_open": (1, 1), "ffi_bind": (3, 4),
    "ffi_close": (1, 1), "pytyliki_open": (1, 1),
    "maza_status": (1, 1), "maza_links": (0, 0),
    "maza_refresh": (1, 1), "maza_detach": (1, 1),
    "functionalitet": (1, 1), "functionalitet_register": (1, 1),
    "functionalitet_enable": (1, 1), "functionalitet_disable": (1, 1),
    "functionalitet_get": (1, 1), "functionalitet_list": (0, 0),
    "functionalitet_supports": (2, 2), "functionalitet_extend": (2, 2),
    "functionalitet_kinds": (0, 0),
}

BUILTIN_RETURN: dict[str, str] = {
    "divmod_euclidean": "List[Int]", "euclidean_divmod": "List[Int]",
    "quotient": "Int", "remainder": "Int", "is_divisible": "Bool",
    "partition": "List[Any]", "distribute": "List[Int]",
    "proportional_split": "List[Int]", "size": "Int", "text": "Text",
    "number": "Number", "kind": "Text", "range": "Range[Int]",
    "is_finite": "Bool", "try_int": "Result[Int, Text]",
    "try_float": "Result[Float, Text]", "try_rfc3339": "Result[Any, Text]", "parse_rfc3339": ANY,
    "json_encode": "Text", "json_decode": ANY, "absolute_path": "Text",
    "path_join": "Text", "path_name": "Text", "path_stem": "Text",
    "path_suffix": "Text", "path_exists": "Bool", "path_is_file": "Bool",
    "path_is_dir": "Bool", "program_args": "List[Text]",
    "max_or": ANY, "split_limit": "List[Text]", "extend": "List[Any]",
    "result_map": "Result[Any, Any]", "result_bind": "Result[Any, Any]",
    "result_and_then": "Result[Any, Any]", "result_recover": "Result[Any, Any]",
    "result_or": ANY, "unwrap_or": ANY, "coalesce": ANY,
    "sha256_text": "Text", "hmac_sha256_text": "Text",
    "constant_time_text_equal": "Bool", "secure_random_hex": "Text",
    "secure_random_int": "Int", "secure_random_token": "Text",
    "unix_time_ns": "Int", "monotonic_time_ns": "Int",
    "sleep_ms": "Nothing", "utc_now_rfc3339": "Text",
    "push": "List[Any]", "first": ANY, "rest": "List[Any]", "sum": "Number",
    "sorted": "List[Any]", "sort_by": "List[Any]", "map": "List[Any]",
    "keep": "List[Any]", "filter": "List[Any]", "fold": ANY, "reduce": ANY,
    "chunk": "List[Any]", "take": "List[Any]", "drop": "List[Any]",
    "flatten": "List[Any]", "reverse": ANY, "unique": "List[Any]",
    "split": "List[Text]", "join": "Text", "trim": "Text", "lower": "Text",
    "upper": "Text", "replace": "Text", "contains": "Bool",
    "starts_with": "Bool", "ends_with": "Bool", "say": "Nothing",
    "ask": "Text", "assert": "Nothing", "token_catalog": "List[Any]",
    "token_info": "Any", "token_is_reserved": "Bool", "consent_check": "Bool",
    "consent_revoke": "Bool", "file_open": "Resource", "file_read": "Text",
    "file_write": "Nothing", "file_close": "Nothing", "with_file": ANY,
    "resource_stats": "Map", "heap_stats": "Map", "heap_collect": "Int",
    "file_format": "Map", "file_kind": "Text", "file_backend": "Text",
    "file_is_text": "Bool", "file_is_generated": "Bool", "file_is_artifact": "Bool",
    "file_is_secret": "Bool", "file_format_registry": "List[Map]",
    "file_is_test": "Bool",
    "region_begin": "Region", "region_end": "Nothing", "ffi_open": "Library",
    "read_json": ANY, "write_json": "Text", "app_run": "Map",
    "ffi_bind": "Function", "ffi_close": "Nothing", "pytyliki_open": "Bridge",
    "maza_status": "Map", "maza_links": "List[Any]",
    "maza_refresh": "Map", "maza_detach": "Bool",
    "functionalitet": "Map", "functionalitet_register": "Bool",
    "functionalitet_enable": "Bool", "functionalitet_disable": "Bool",
    "functionalitet_get": "Optional[Map]", "functionalitet_list": "List[Map]",
    "functionalitet_supports": "Bool", "functionalitet_extend": "Map",
    "functionalitet_kinds": "List[Map]",
}
BUILTIN_ARITY.update({name: (1, 2) for name in SHELLFISH_FUNCTION_NAMES})
BUILTIN_RETURN.update({name: "Map" for name in SHELLFISH_FUNCTION_NAMES})


@dataclass(frozen=True, slots=True)
class TypeDiagnostic:
    code: str
    message: str
    line: int
    column: int
    severity: str = "error"
    span: SourceSpan | None = None
    syntax_mode: str = "classic"
    locale: str = "en"
    details: dict[str, Any] = field(default_factory=dict)

    def as_dict(self) -> dict[str, Any]:
        result = {
            "code": self.code,
            "message": self.message,
            "line": self.line,
            "column": self.column,
            "severity": self.severity,
            "syntax_mode": self.syntax_mode,
            "locale": self.locale,
        }
        if self.details:
            result["details"] = dict(self.details)
        if self.span is not None:
            result["span"] = {
                "file": self.span.file,
                "line": self.span.line,
                "col": self.span.col,
                "start": self.span.start,
                "end": self.span.end,
            }
        return result


@dataclass(slots=True)
class Binding:
    type_name: str
    mutable: bool


@dataclass(slots=True)
class FunctionInfo:
    name: str
    arity: int
    return_type: str = ANY
    parameter_types: tuple[str | None, ...] = ()
    type_parameters: tuple[str, ...] = ()
    trait_bounds: dict[str, tuple[str, ...]] = field(default_factory=dict)
    declared_return_type: str | None = None
    effects: frozenset[str] | None = None
    direct_effects: set[str] = field(default_factory=set)
    effect_sites: list[tuple[str, str, Node]] = field(default_factory=list)
    call_sites: list[tuple[str, Node]] = field(default_factory=list)


@dataclass(frozen=True, slots=True)
class FunctionEffectSummary:
    name: str
    declared_effects: tuple[str, ...] | None
    inferred_effects: tuple[str, ...]

    def as_dict(self) -> dict[str, Any]:
        return {
            "function": self.name,
            "declared_effects": list(self.declared_effects) if self.declared_effects is not None else None,
            "inferred_effects": list(self.inferred_effects),
        }


@dataclass(frozen=True, slots=True)
class TypeCheckResult:
    filename: str
    diagnostics: tuple[TypeDiagnostic, ...]
    function_effects: tuple[FunctionEffectSummary, ...] = ()

    @property
    def ok(self) -> bool:
        return not any(item.severity == "error" for item in self.diagnostics)

    def as_dict(self) -> dict[str, Any]:
        return {
            "ok": self.ok,
            "file": self.filename,
            "diagnostics": [item.as_dict() for item in self.diagnostics],
            "function_effects": [item.as_dict() for item in self.function_effects],
            "summary": {
                "errors": sum(item.severity == "error" for item in self.diagnostics),
                "warnings": sum(item.severity == "warning" for item in self.diagnostics),
            },
        }


class TypeChecker:
    """Infer a conservative type model without rejecting unknown host values."""

    def __init__(
        self,
        filename: str = "<memory>",
        *,
        effect_profile: str = "source-v1",
    ) -> None:
        if effect_profile == "source-v1":
            supported_effects = SUPPORTED_EFFECTS
            builtin_effects = BUILTIN_EFFECTS
        elif effect_profile == "platform-v2":
            from .platform_v2.effects import EFFECTS, BUILTIN_EFFECTS as PLATFORM_V2_BUILTIN_EFFECTS

            supported_effects = EFFECTS
            builtin_effects = PLATFORM_V2_BUILTIN_EFFECTS
        else:
            raise ValueError(
                "effect_profile must be 'source-v1' or 'platform-v2'"
            )
        self.filename = filename
        self.effect_profile = effect_profile
        self.supported_effects = supported_effects
        self.builtin_effects = builtin_effects
        self.scopes: list[dict[str, Binding]] = [{}]
        self.functions: dict[str, FunctionInfo] = {}
        self.morphs: dict[str, dict[str, tuple[str, Any]]] = {}
        self.diagnostics: list[TypeDiagnostic] = []
        self.return_types: list[list[str]] = []
        self.function_stack: list[FunctionInfo] = []

    @staticmethod
    def _top_level_functions(tree: Node) -> list[Node]:
        return [
            statement for statement in tree.children or []
            if statement.kind == "function"
        ]

    def check(self, tree: Node) -> TypeCheckResult:
        self._collect_functions(tree)
        for statement in tree.children or []:
            if statement.kind == "function":
                self._check_function(statement)
            elif statement.kind == "morph":
                self._check_morph(statement)
        self._visit_block_contents(tree)
        from .ownership import check_ownership
        for item in check_ownership(tree, self.filename):
            self.diagnostics.append(TypeDiagnostic(
                item.code,
                item.message,
                item.span.line,
                item.span.col,
                severity=item.severity,
                span=item.span,
                syntax_mode=getattr(tree.token, "syntax_mode", "classic"),
                locale=getattr(tree.token, "locale", "en"),
                details=dict(item.details or {}),
            ))
        inferred_effects = self._infer_function_effects()
        self._validate_function_effects(inferred_effects)
        summaries = tuple(
            FunctionEffectSummary(
                name,
                tuple(sorted(info.effects)) if info.effects is not None else None,
                tuple(sorted(inferred_effects.get(name, ()))),
            )
            for name, info in sorted(self.functions.items())
        )
        return TypeCheckResult(self.filename, tuple(self.diagnostics), summaries)

    @staticmethod
    def _top_level_functions(tree: Node):
        return (
            statement for statement in tree.children or []
            if statement.kind == "function"
        )

    def _infer_function_effects(self) -> dict[str, frozenset[str]]:
        """Compute a bounded call-graph fixed point for known function effects."""
        inferred = {
            name: set(info.direct_effects)
            for name, info in self.functions.items()
        }
        # The lattice is finite; this converges even for mutually recursive calls.
        for _ in range(max(1, len(self.functions))):
            changed = False
            for name, info in self.functions.items():
                current = inferred[name]
                before = len(current)
                for callee_name, _node in info.call_sites:
                    callee = self.functions.get(callee_name)
                    if callee is None:
                        continue
                    if callee.effects is not None:
                        current.update(callee.effects)
                    else:
                        current.update(inferred.get(callee_name, ()))
                if len(current) != before:
                    changed = True
            if not changed:
                break
        return {name: frozenset(values) for name, values in inferred.items()}

    def _validate_function_effects(
        self, inferred: dict[str, frozenset[str]]
    ) -> None:
        """Check contracts after all function bodies and call edges are known."""
        for name, info in self.functions.items():
            if info.effects is None:
                continue
            for builtin_name, effect, node in info.effect_sites:
                if effect not in info.effects:
                    self._report(
                        node, "RPR-EFF0002",
                        f"call to '{builtin_name}' requires undeclared effect '{effect}'",
                        details={
                            "kind": "missing-effect-contract",
                            "function": name,
                            "missing_effects": [effect],
                        },
                    )
            for callee_name, node in info.call_sites:
                callee = self.functions.get(callee_name)
                if callee is None:
                    continue
                if callee.effects is None:
                    self._report(
                        node, "RPR-EFF0003",
                        f"call to '{callee_name}' has no declared effect contract",
                        details={
                            "kind": "missing-effect-declaration",
                            "function": callee_name,
                            "required_effects": sorted(inferred.get(callee_name, ())),
                        },
                    )
                    continue
                missing = callee.effects - info.effects
                if missing:
                    self._report(
                        node, "RPR-EFF0002",
                        f"call to '{callee_name}' requires undeclared effects: {', '.join(sorted(missing))}",
                        details={
                            "kind": "missing-effect-contract",
                            "function": name,
                            "missing_effects": sorted(missing),
                        },
                    )

    def _collect_functions(self, node: Node) -> None:
        for child in self._top_level_functions(node):
            name, parameters = child.value
            metadata = child.metadata or {}
            parameter_types = tuple(metadata.get("parameter_types", ()))
            if parameter_types and len(parameter_types) != len(parameters):
                self._report(child, "RPR-T0016", "function parameter type metadata does not match its arity")
            effects_value = metadata.get("effects")
            effects = None if effects_value is None else frozenset(effects_value)
            self.functions[name] = FunctionInfo(
                name=name,
                arity=len(parameters),
                return_type=metadata.get("return_type") or ANY,
                parameter_types=parameter_types,
                type_parameters=tuple(metadata.get("type_parameters", ())),
                trait_bounds=dict(metadata.get("trait_bounds", {})),
                declared_return_type=metadata.get("return_type"),
                effects=effects,
            )
            for effect in effects or ():
                if effect not in self.supported_effects:
                    self._report(child, "RPR-EFF0001", f"unknown effect '{effect}'")
            for declared_type in [*(parameter_types or ()), metadata.get("return_type")]:
                if declared_type is not None:
                    self._validate_type_expression(declared_type, child)

        for child in node.children or []:
            if child.kind != "morph":
                continue
            roles: dict[str, tuple[str, Any]] = {}
            for role_node in child.children or []:
                metadata = role_node.metadata or {}
                if metadata.get("role_kind") == "value":
                    roles[role_node.value] = ("value", ANY)
                    continue
                parameters = tuple(metadata.get("parameters", ()))
                parameter_types = tuple(metadata.get("parameter_types", ()))
                effects_value = metadata.get("effects")
                effects = None if effects_value is None else frozenset(effects_value)
                info = FunctionInfo(
                    arity=len(parameters), return_type=metadata.get("return_type") or ANY,
                    parameter_types=parameter_types, type_parameters=(), trait_bounds={},
                    declared_return_type=metadata.get("return_type"), effects=effects,
                )
                if len(parameter_types) != len(parameters):
                    self._report(role_node, "RPR-M004", "morph role parameter metadata does not match its arity")
                for effect in effects or ():
                    if effect not in self.supported_effects:
                        self._report(role_node, "RPR-EFF0001", f"unknown effect '{effect}'")
                for declared_type in [*parameter_types, metadata.get("return_type")]:
                    if declared_type is not None:
                        self._validate_type_expression(declared_type, role_node)
                roles[role_node.value] = ("function", info)
            self.morphs[child.value] = roles
    def _validate_type_expression(self, type_name: str, node: Node) -> None:
        parts = self._generic_parts(type_name)
        if parts is None:
            return
        name, arguments = parts
        expected = {"Option": 1, "Result": 2, "List": 1, "Map": 2, "Stream": 1}
        if name in expected and len(arguments) != expected[name]:
            self._report(node, "RPR-T0017", f"{name} expects {expected[name]} generic type argument(s), got {len(arguments)}")
        for argument in arguments:
            self._validate_type_expression(argument, node)

    def _check_function(self, node: Node) -> None:
        name, parameters = node.value
        info = self.functions[name]
        previous_scope = self.scopes
        self.scopes = [{}]
        for index, parameter in enumerate(parameters):
            parameter_type = info.parameter_types[index] if index < len(info.parameter_types) else None
            self.scopes[-1][parameter] = Binding(parameter_type or ANY, False)
        self.function_stack.append(info)
        self.return_types.append([])
        self._visit_block_contents(node.children[0])
        returned = self.return_types.pop()
        inferred = self._unify_all(returned) if returned else NOTHING
        if info.declared_return_type is not None:
            for actual in returned:
                if not self._assignable(info.declared_return_type, actual):
                    self._report(
                        node, "RPR-T0013",
                        f"function '{name}' declares {info.declared_return_type} but returns {actual}",
                    )
            info.return_type = info.declared_return_type
        else:
            info.return_type = inferred
        self.function_stack.pop()
        self.scopes = previous_scope

    def _check_morph(self, node: Node) -> None:
        """Check callable role bodies and infer the concept value-role types."""
        roles = self.morphs.get(node.value, {})
        previous_scope = self.scopes
        self.scopes = [{node.value: Binding(f"Morph<{node.value}>", False)}]
        try:
            for role_node in node.children or []:
                if (role_node.metadata or {}).get("role_kind") == "value":
                    roles[role_node.value] = ("value", self._expression(role_node.children[0]))
            for role_node in node.children or []:
                metadata = role_node.metadata or {}
                if metadata.get("role_kind") == "value":
                    continue
                entry = roles.get(role_node.value)
                if entry is None or entry[0] != "function":
                    continue
                info: FunctionInfo = entry[1]
                params = tuple(metadata.get("parameters", ()))
                parameter_scope = {}
                for index, parameter in enumerate(params):
                    annotation = info.parameter_types[index] if index < len(info.parameter_types) else None
                    parameter_scope[parameter] = Binding(annotation or ANY, False)
                self.scopes.append(parameter_scope)
                self.function_stack.append(info)
                self.return_types.append([])
                self._visit_block_contents(role_node.children[0])
                returned = self.return_types.pop()
                inferred = self._unify_all(returned) if returned else NOTHING
                if info.declared_return_type is not None:
                    for actual in returned:
                        if not self._assignable(info.declared_return_type, actual):
                            self._report(role_node, "RPR-T0013", f"morph role '{role_node.value}' declares {info.declared_return_type} but returns {actual}")
                    info.return_type = info.declared_return_type
                else:
                    info.return_type = inferred
                self.function_stack.pop()
                self.scopes.pop()
            self.morphs[node.value] = roles
        finally:
            self.scopes = previous_scope
    def _visit_block_contents(self, block: Node) -> None:
        for statement in block.children or []:
            self._statement(statement)

    def _statement(self, node: Node) -> None:
        children = node.children or []
        if node.kind == "morph":
            self.scopes[-1][node.value] = Binding(f"Morph<{node.value}>", False)
            roles = self.morphs.get(node.value, {})
            for role_node in children:
                if (role_node.metadata or {}).get("role_kind") == "value":
                    roles[role_node.value] = ("value", self._expression(role_node.children[0]))
            self.morphs[node.value] = roles
            return
        if node.kind == "function":
            return
        if node.kind == "match":
            subject_type = self._expression(children[0])
            covered_tags: set[str] = set()
            covers_all = False
            covers_true = False
            covers_false = False
            for case in children[1:]:
                case_children = case.children or []
                guarded = len(case_children) == 2
                pattern = case.value
                if not guarded and isinstance(pattern, tuple) and pattern:
                    if pattern[0] in {"wildcard", "bind"}:
                        covers_all = True
                    elif pattern[0] == "variant":
                        covered_tags.add(pattern[1])
                    elif pattern[0] == "literal" and type(pattern[1]) is bool:
                        if pattern[1]:
                            covers_true = True
                        else:
                            covers_false = True

                bindings = self._pattern_types(pattern, subject_type, case)
                self.scopes.append({
                    name: Binding(type_name, False)
                    for name, type_name in bindings.items()
                })
                if guarded:
                    guard, body = case_children
                    guard_type = self._expression(guard)
                    if guard_type not in {"Bool", ANY}:
                        self._report(guard, "RPR-T0019", f"match guard must be Bool, not {guard_type}")
                else:
                    body = case_children[0]
                self._visit_block_contents(body)
                self.scopes.pop()

            if not covers_all:
                parts = self._generic_parts(subject_type)
                required_tags: set[str] = set()
                if parts and parts[0] == "Result" and len(parts[1]) == 2:
                    required_tags = {"Ok", "Err"}
                elif parts and parts[0] == "Option" and len(parts[1]) == 1:
                    required_tags = {"Some", "None"}
                if required_tags and not required_tags.issubset(covered_tags):
                    missing = ", ".join(sorted(required_tags - covered_tags))
                    self._report(node, "RPR-T0021", f"match is not exhaustive; missing {missing}")
                elif subject_type == "Bool" and not (covers_true and covers_false):
                    self._report(node, "RPR-T0021", "match is not exhaustive; missing a boolean case")
            return
        if node.kind == "let_else":
            subject_type = self._expression(children[0])
            bindings = self._pattern_types(node.value, subject_type, node)
            for name, type_name in bindings.items():
                if name in self.scopes[-1]:
                    self._report(node, "RPR-T0020", f"'{name}' is already declared in this scope")
                else:
                    self.scopes[-1][name] = Binding(type_name, False)
            self._nested_block(children[1])
            return
        if node.kind == "attempt":
            recover_name, has_recover, has_finally = node.value
            body = children[0]
            self._nested_block(body)
            index = 1
            if has_recover:
                recover_scope = {recover_name: Binding("Text", False)}
                self.scopes.append(recover_scope)
                self._visit_block_contents(children[index])
                self.scopes.pop()
                index += 1
            if has_finally:
                self._nested_block(children[index])
            return
        if node.kind == "throw":
            if children:
                self._expression(children[0])
            return
        if node.kind == "declare":
            name, mutable = node.value[:2]
            metadata = node.metadata or {}
            declared_type = metadata.get("declared_type")
            if declared_type is None and len(node.value) > 2:
                declared_type = node.value[2]
            value_type = self._expression(children[0])
            if declared_type is not None:
                self._validate_type_expression(declared_type, node)
                if is_fixed_integer_type(declared_type):
                    literal_value = _integer_literal_value(children[0])
                    if literal_value is not None:
                        if fixed_integer_fits(literal_value, declared_type):
                            value_type = declared_type
                        else:
                            self._report(node, "RPR-T0011", f"integer literal is outside the {declared_type} range")
                            value_type = declared_type
                    elif value_type != declared_type:
                        self._report(
                            node, "RPR-T0012",
                            f"cannot initialize {declared_type} with {value_type}; use a value of the same fixed-width type",
                        )
                        value_type = declared_type
                    else:
                        value_type = declared_type
                else:
                    if not self._assignable(declared_type, value_type):
                        self._report(
                            node, "RPR-T0012",
                            f"cannot initialize {declared_type} with {value_type}",
                        )
                    value_type = declared_type
            self.scopes[-1][name] = Binding(value_type, mutable)
            return
        if node.kind == "register":
            value_type = self._expression(children[0])
            if value_type not in {"Int", "Float", "Number", ANY}:
                self._report(node, "RPR-T0004", f"'reg' requires a numeric value, not {value_type}")
            register_type = "Number" if value_type in {"Int", "Float", "Number"} else value_type
            self.scopes[-1][node.value] = Binding(register_type, True)
            return
        if node.kind == "change":
            actual = self._expression(children[0])
            binding = self._find_binding(node.value)
            if binding is None:
                return
            if not binding.mutable:
                self._report(node, "RPR-T0002", f"'{node.value}' is immutable and cannot be reassigned")
            elif is_fixed_integer_type(binding.type_name):
                literal_value = _integer_literal_value(children[0])
                if literal_value is not None:
                    if fixed_integer_fits(literal_value, binding.type_name):
                        actual = binding.type_name
                    else:
                        self._report(node, "RPR-T0011", f"integer literal is outside the {binding.type_name} range")
                        actual = binding.type_name
            if binding.mutable and not self._assignable(binding.type_name, actual):
                self._report(
                    node, "RPR-T0001",
                    f"cannot assign {actual} to '{node.value}' declared as {binding.type_name}",
                )
            return
        if node.kind in {"emit", "expression"}:
            if children:
                self._expression(children[0])
            return
        if node.kind == "yield":
            value_type = self._expression(children[0]) if children else NOTHING
            if self.return_types:
                self.return_types[-1].append(value_type)
            return
        if node.kind == "continue":
            return
        if node.kind == "export":
            if children:
                self._statement(children[0])
            return
        if node.kind == "import":
            return
        if node.kind == "maza":
            _specifier, alias = node.value
            self.scopes[-1][alias] = Binding("Map", False)
            return
        if node.kind == "when":
            self._expression(children[0])
            self._nested_block(children[1])
            if len(children) == 3:
                self._nested_block(children[2])
            return
        if node.kind == "each":
            iterable_type = self._expression(children[0])
            element_type = self._element_type(iterable_type, node)
            self.scopes.append({node.value: Binding(element_type, False)})
            self._visit_block_contents(children[1])
            self.scopes.pop()
            return
        if node.kind == "while":
            self._expression(children[0])
            self._nested_block(children[1])
            return
        if node.kind == "block":
            self._nested_block(node)
            return

    def _pattern_types(self, pattern: Any, subject_type: str, node: Node) -> dict[str, str]:
        """Infer conservative immutable binding types for a parsed pattern."""
        if not isinstance(pattern, tuple) or not pattern:
            return {}
        kind = pattern[0]
        if kind == "bind":
            return {pattern[1]: subject_type}
        if kind in {"wildcard", "literal"}:
            return {}
        if kind == "list":
            element_type = self._element_type(subject_type, node)
            result: dict[str, str] = {}
            for item in pattern[1]:
                result.update(self._pattern_types(item, element_type, node))
            return result
        if kind == "map":
            if subject_type not in {"Map", ANY}:
                self._report(node, "RPR-T0022", f"map pattern cannot match a value of type {subject_type}")
            result = {}
            for _key, item in pattern[1]:
                result.update(self._pattern_types(item, ANY, node))
            return result
        if kind == "variant":
            tag, items = pattern[1], pattern[2]
            parts = self._generic_parts(subject_type)
            if tag in {"Ok", "Err"} and parts and parts[0] == "Result" and len(parts[1]) == 2:
                payload_type = parts[1][0] if tag == "Ok" else parts[1][1]
            elif tag in {"Some", "None"} and parts and parts[0] == "Option" and len(parts[1]) == 1:
                payload_type = parts[1][0]
            elif subject_type == ANY:
                payload_type = ANY
            else:
                self._report(
                    node, "RPR-T0018",
                    f"variant pattern '{tag}' cannot match a value of type {subject_type}",
                )
                payload_type = ANY
            result = {}
            for item in items:
                result.update(self._pattern_types(item, payload_type, node))
            return result
        return {}

    def _nested_block(self, node: Node) -> None:
        self.scopes.append({})
        self._visit_block_contents(node)
        self.scopes.pop()

    def _expression(self, node: Node) -> str:
        children = node.children or []
        if node.kind == "literal":
            if node.value is None:
                return NOTHING
            if isinstance(node.value, bool):
                return "Bool"
            if isinstance(node.value, int):
                return "Int"
            if isinstance(node.value, float):
                return "Float"
            if isinstance(node.value, str):
                return "Text"
            return ANY
        if node.kind == "name":
            binding = self._find_binding(node.value)
            return binding.type_name if binding else ANY
        if node.kind == "list":
            return f"List[{self._unify_all([self._expression(item) for item in children])}]"
        if node.kind == "map":
            if len(children) % 2:
                self._report(node, "RPR-T0008", "map literal must contain key/value pairs")
                return ANY
            for offset in range(0, len(children), 2):
                key_type = self._expression(children[offset])
                self._expression(children[offset + 1])
                if key_type not in {"Text", ANY}:
                    self._report(children[offset], "RPR-T0008", f"map keys must be Text, not {key_type}")
            return "Map"
        if node.kind == "member":
            owner_type = self._expression(children[0])
            parts = self._generic_parts(owner_type)
            field = str(node.value)
            if parts and parts[0] == "Medaled" and len(parts[1]) == 1:
                payload_type = parts[1][0]
                fields = {
                    "value": payload_type, "medal": "Medal",
                    "rank": "Text", "reason": "Text", "medal_id": "Text",
                }
                if field in fields:
                    return fields[field]
                self._report(node, "RPR-T0008", f"Medaled<{payload_type}> has no member '{field}'")
                return ANY
            if parts and parts[0] == "Obscura" and len(parts[1]) == 1:
                payload_type = parts[1][0]
                fields = {
                    "value": payload_type, "receipt": "ObscuraReceipt",
                    "obscura": "ObscuraReceipt", "live": "Bool",
                }
                if field in fields:
                    return fields[field]
                payload_parts = self._generic_parts(payload_type)
                if payload_parts and payload_parts[0] == "Medaled" and len(payload_parts[1]) == 1:
                    if field == "medal":
                        return "Medal"
                    if field in {"rank", "reason", "medal_id"}:
                        return "Text"
                self._report(node, "RPR-T0008", f"Obscura<{payload_type}> has no member '{field}'")
                return ANY
            if field == "length":
                if owner_type == "Text" or owner_type == "List" or (
                    owner_type.startswith("List[") and owner_type.endswith("]")
                ):
                    return "Int"
                if owner_type == "Map":
                    return ANY
            if owner_type == "Medal":
                fields = {"id": "Text", "rank": "Text", "reason": "Text", "source": "Text", "issued_at": "Int"}
                if field in fields:
                    return fields[field]
                self._report(node, "RPR-T0008", f"Medal has no member '{field}'")
                return ANY
            if owner_type == "ObscuraReceipt":
                fields = {
                    "id": "Int", "bytes": "Int", "tag": "Text",
                    "created_at": "Int", "expires_at": "Int",
                    "active": "Bool", "live": "Bool",
                }
                if field in fields:
                    return fields[field]
                self._report(node, "RPR-T0008", f"ObscuraReceipt has no member '{field}'")
                return ANY
            if owner_type in {ANY, "Map"}:
                return ANY
            self._report(node, "RPR-T0008", f"member access is not defined for type {owner_type}")
            return ANY
        if node.kind == "index":
            collection_type = self._expression(children[0])
            index_type = self._expression(children[1])
            if collection_type.startswith("List[") or collection_type == "Text":
                if index_type not in {"Int", ANY}:
                    self._report(node, "RPR-T0003", f"sequence index must be Int, not {index_type}")
            elif collection_type not in {"Map", ANY}:
                self._report(
                    node,
                    "RPR-T0008",
                    f"cannot index a value of type {collection_type}",
                )
                return ANY
            return self._element_type(collection_type, node)
        if node.kind == "unary":
            operand = self._expression(children[0])
            if node.value == "-" and operand not in NUMERIC | {ANY, "Number"} | {"i8", "i16", "i32", "i64"}:
                self._report(node, "RPR-T0004", f"unary '-' requires a number, not {operand}")
                return ANY
            return "Bool" if node.value == "NOT" else operand
        if node.kind == "call":
            return self._call(node)
        if node.kind == "binary":
            operator = node.value
            left = self._expression(children[0])
            if operator in {"AND", "OR"}:
                right = self._expression(children[1])
                return self._unify(left, right)
            if operator == "::":
                if left.startswith("Morph<") and left.endswith(">"):
                    concept_name = left[len("Morph<"):-1]
                    return self._morph_role_type(node, children[1], concept_name)
                return self._flow_type(children[0], children[1], left)
            right = self._expression(children[1])
            if operator == "..":
                if left != "Int" or right != "Int":
                    self._report(node, "RPR-T0004", f"inclusive range requires Int bounds, got {left} and {right}")
                return "Range[Int]"
            if operator in {"+-", "--"}:
                right_literal = _integer_literal_value(children[1])
                left_literal = _integer_literal_value(children[0])
                if is_fixed_integer_type(left) and right == "Int" and right_literal is not None:
                    if fixed_integer_fits(right_literal, left):
                        right = left
                    else:
                        self._report(node, "RPR-T0011", f"integer literal is outside the {left} range")
                        return ANY
                elif is_fixed_integer_type(right) and left == "Int" and left_literal is not None:
                    if fixed_integer_fits(left_literal, right):
                        left = right
                    else:
                        self._report(node, "RPR-T0011", f"integer literal is outside the {right} range")
                        return ANY
                if not self._numeric(left) or not self._numeric(right):
                    self._report(node, "RPR-T0004", f"operator '{operator}' requires numeric operands, got {left} and {right}")
                    return ANY
                if (is_fixed_integer_type(left) or is_fixed_integer_type(right)) and left != right:
                    self._report(node, "RPR-T0012", f"operator '{operator}' requires matching fixed-width types, got {left} and {right}")
                    return ANY
                if ANY in {left, right} or "Number" in {left, right}:
                    return "Number"
                if "Float" in {left, right}:
                    return "Float"
                return left if is_fixed_integer_type(left) else right if is_fixed_integer_type(right) else "Int"
            if operator in {"=+", "=$="}:
                if right not in {"Map", ANY}:
                    self._report(node, "RPR-T0008", f"operator '{operator}' requires a specification map, not {right}")
                    return ANY
                self._validate_zdmo_spec(children[1], operator)
                wrapper = "Medaled" if operator == "=+" else "Obscura"
                return f"{wrapper}<{left}>"
            if operator in {"+", "-", "*", "/", "//", "%", "**"}:
                right_literal = _integer_literal_value(children[1])
                left_literal = _integer_literal_value(children[0])
                if is_fixed_integer_type(left) and right == "Int" and right_literal is not None:
                    if fixed_integer_fits(right_literal, left):
                        right = left
                    else:
                        self._report(node, "RPR-T0011", f"integer literal is outside the {left} range")
                        return ANY
                elif is_fixed_integer_type(right) and left == "Int" and left_literal is not None:
                    if fixed_integer_fits(left_literal, right):
                        left = right
                    else:
                        self._report(node, "RPR-T0011", f"integer literal is outside the {right} range")
                        return ANY
                if not self._numeric(left) or not self._numeric(right):
                    self._report(node, "RPR-T0004", f"operator '{operator}' requires numeric operands, got {left} and {right}")
                    return ANY
                if is_fixed_integer_type(left) or is_fixed_integer_type(right):
                    if left != right:
                        self._report(node, "RPR-T0012", f"fixed-width arithmetic requires matching operand types, got {left} and {right}")
                        return ANY
                    return "Float" if operator == "/" else left
                if ANY in {left, right} or "Number" in {left, right}:
                    return "Number"
                return "Float" if "Float" in {left, right} or operator == "/" else "Int"
            if operator == "++":
                if left not in {"Text", ANY} or right not in {"Text", ANY}:
                    self._report(node, "RPR-T0005", f"operator '++' requires Text operands, got {left} and {right}")
                return "Text"
            if operator in {"<", "<=", ">", ">="} or operator in {"==", "!="}:
                right_literal = _integer_literal_value(children[1])
                left_literal = _integer_literal_value(children[0])
                if is_fixed_integer_type(left) and right == "Int" and right_literal is not None:
                    if fixed_integer_fits(right_literal, left):
                        right = left
                    else:
                        self._report(node, "RPR-T0011", f"integer literal is outside the {left} range")
                elif is_fixed_integer_type(right) and left == "Int" and left_literal is not None:
                    if fixed_integer_fits(left_literal, right):
                        left = right
                    else:
                        self._report(node, "RPR-T0011", f"integer literal is outside the {right} range")
                if is_fixed_integer_type(left) or is_fixed_integer_type(right):
                    if left != right:
                        self._report(node, "RPR-T0012", f"fixed-width comparison requires matching operand types, got {left} and {right}")
                    return "Bool"
                if operator in {"<", "<=", ">", ">="}:
                    compatible = (self._numeric(left) and self._numeric(right)) or (left == right == "Text") or ANY in {left, right}
                    if not compatible:
                        self._report(node, "RPR-T0006", f"operator '{operator}' cannot compare {left} with {right}")
                return "Bool"
        return ANY

    def _validate_zdmo_spec(self, node: Node, operator: str) -> None:
        allowed = {"rank", "reason", "id"} if operator == "=+" else {"bytes", "ttl", "tag"}
        seen: set[str] = set()
        children = node.children or []
        if node.kind != "map" or len(children) % 2:
            return
        for offset in range(0, len(children), 2):
            key_node, value_node = children[offset], children[offset + 1]
            if key_node.kind != "literal" or not isinstance(key_node.value, str):
                continue
            key = key_node.value
            if key not in allowed:
                self._report(node, "RPR-T0018", f"operator '{operator}' does not accept specification field '{key}'")
                continue
            if key in seen:
                self._report(key_node, "RPR-T0018", f"duplicate ZDMO specification field '{key}'")
                continue
            seen.add(key)
            if value_node.kind != "literal":
                continue
            value = value_node.value
            if operator == "=+":
                if key == "rank" and (
                    not isinstance(value, str)
                    or value not in {"bronze", "silver", "gold", "obscura", "diamond"}
                ):
                    self._report(value_node, "RPR-T0018", "medal rank must be bronze, silver, gold, obscura, or diamond")
                elif key in {"reason", "id"}:
                    limit = 256 if key == "reason" else 128
                    if not isinstance(value, str) or not 1 <= len(value) <= limit:
                        self._report(value_node, "RPR-T0018", f"medal {key} must contain 1..{limit} characters")
            else:
                if key == "bytes" and (type(value) is not int or not 1 <= value <= 64):
                    self._report(value_node, "RPR-T0018", "Obscura bytes must be a whole number from 1 to 64")
                elif key == "ttl" and (type(value) is not int or not 1 <= value <= 1_000_000):
                    self._report(value_node, "RPR-T0018", "Obscura ttl must be a whole number from 1 to 1000000")
                elif key == "tag" and (not isinstance(value, str) or not 1 <= len(value) <= 128):
                    self._report(value_node, "RPR-T0018", "Obscura tag must contain 1..128 characters")

    def _call(self, node: Node) -> str:
        children = node.children or []
        callee = children[0]
        arguments = children[1:]
        argument_types = [self._expression(argument) for argument in arguments]
        if callee.kind == "member":
            owner = callee.children[0] if callee.children else None
            if owner is not None and owner.kind == "name" and owner.value == "neko":
                name = f"neko.{callee.value}"
                arity = {
                    "neko.pack": (2, 4),
                    "neko.verify": (1, 1),
                    "neko.inspect": (1, 1),
                    "neko.unpack": (2, 3),
                    "neko.extension": (1, 1),
                    "neko.combine_extension": (2, 2),
                }.get(name)
                if arity is not None:
                    minimum, maximum = arity
                    if len(arguments) < minimum or len(arguments) > maximum:
                        self._report(
                            node, "RPR-T0007",
                            f"{name}() expects {minimum}..{maximum} arguments, got {len(arguments)}",
                        )
                    text_positions = {
                        "neko.pack": (0, 1, 2),
                        "neko.verify": (0,),
                        "neko.inspect": (0,),
                        "neko.unpack": (0, 1),
                        "neko.extension": (0,),
                        "neko.combine_extension": (0, 1),
                    }[name]
                    for index in text_positions:
                        if index < len(argument_types) and argument_types[index] not in {"Text", ANY}:
                            self._report(node, "RPR-T0005", f"{name}() path arguments must be Text")
                    if name == "neko.pack" and len(argument_types) == 4 and argument_types[3] not in {"Bool", ANY}:
                        self._report(node, "RPR-T0005", "neko.pack() overwrite flag must be Bool")
                    if name == "neko.unpack" and len(argument_types) == 3 and argument_types[2] not in {"Bool", ANY}:
                        self._report(node, "RPR-T0005", "neko.unpack() overwrite flag must be Bool")
                    self._check_builtin_effect(node, name)
                    return "Text" if name in {"neko.extension", "neko.combine_extension"} else "Map"
        if callee.kind != "name":
            self._expression(callee)
            return ANY
        name = callee.value
        if name in BUILTIN_ARITY:
            minimum, maximum = BUILTIN_ARITY[name]
            if len(arguments) < minimum or (maximum is not None and len(arguments) > maximum):
                expected = str(minimum) if minimum == maximum else (
                    f"at least {minimum}" if maximum is None else f"{minimum}..{maximum}"
                )
                self._report(node, "RPR-T0007", f"{name}() expects {expected} arguments, got {len(arguments)}")
            self._check_builtin_arguments(node, name, argument_types)
            self._check_builtin_effect(node, name)
            self._check_callback_effects(node, name, arguments)

            if name in {"ok", "Ok"}:
                return f"Result<{argument_types[0] if argument_types else ANY}, Any>"
            if name in {"err", "Err"}:
                return f"Result<Any, {argument_types[0] if argument_types else ANY}>"
            if name in {"some", "Some"}:
                return f"Option<{argument_types[0] if argument_types else ANY}>"
            if name in {"none", "None"}:
                return "Option[Any]"
            if name in {"result_is_ok", "result_is_err", "option_is_some", "option_is_none"}:
                return "Bool"
            if name in {"result_value", "result_error", "option_value"} and argument_types:
                parts = self._generic_parts(argument_types[0])
                if name == "result_value":
                    return parts[1][0] if parts and parts[0] == "Result" and len(parts[1]) == 2 else ANY
                if name == "result_error":
                    return parts[1][1] if parts and parts[0] == "Result" and len(parts[1]) == 2 else ANY
                return parts[1][0] if parts and parts[0] == "Option" and len(parts[1]) == 1 else ANY
            if name == "option_or" and len(argument_types) == 2:
                parts = self._generic_parts(argument_types[0])
                value_type = parts[1][0] if parts and parts[0] == "Option" else ANY
                return self._unify(value_type, argument_types[1])
            if name == "map_ok" and len(argument_types) == 2:
                parts = self._generic_parts(argument_types[0])
                success = self._callback_return(arguments[1])
                if parts and parts[0] == "Result" and len(parts[1]) == 2:
                    return f"Result<{success}, {parts[1][1]}>"
                return "Result[Any, Any]"
            if name == "map_err" and len(argument_types) == 2:
                parts = self._generic_parts(argument_types[0])
                mapped = self._callback_return(arguments[1])
                if parts and parts[0] == "Result" and len(parts[1]) == 2:
                    return f"Result<{parts[1][0]}, {mapped}>"
                return "Result[Any, Any]"
            if name == "zip_ok" and len(argument_types) == 2:
                left = self._generic_parts(argument_types[0])
                right = self._generic_parts(argument_types[1])
                if left and right and left[0] == right[0] == "Result":
                    return "Result<List[Any], Any>"
                return "Result<List[Any], Any>"
            if name == "zip3_ok":
                return "Result<List[Any], Any>"
            if name == "push" and argument_types:
                item_type = argument_types[1] if len(argument_types) > 1 else ANY
                element_type = self._element_type(argument_types[0], node)
                return f"List[{self._unify(element_type, item_type)}]"
            if name == "duck_require" and argument_types:
                return argument_types[0]
            if name == "map" and len(arguments) > 1:
                return f"List[{self._callback_return(arguments[1])}]"
            if name in {"keep", "filter"} and argument_types:
                return argument_types[0]
            if name in {"sorted", "sort_by", "rest", "take", "drop", "unique", "partition"} and argument_types:
                return argument_types[0] if argument_types[0].startswith("List[") else "List[Any]"
            if name == "first" and argument_types:
                return self._element_type(argument_types[0], node)
            if name == "reverse" and argument_types:
                return argument_types[0] if argument_types[0] == "Text" or argument_types[0].startswith("List[") else "List[Any]"
            if name == "flatten" and argument_types:
                nested_type = self._element_type(argument_types[0], node)
                return nested_type if nested_type.startswith("List[") else "List[Any]"
            if name == "chunk":
                return "List[Any]"
            if name in {"map", "keep", "filter", "sorted", "sort_by", "push", "rest", "take", "drop", "chunk", "unique", "flatten", "partition", "distribute", "proportional_split", "range", "divmod_euclidean", "euclidean_divmod", "split"}:
                if name == "range" or name in {"distribute", "proportional_split", "divmod_euclidean", "euclidean_divmod"}:
                    return "List[Int]"
                if name == "split":
                    return "List[Text]"
                return "List[Any]"
            return BUILTIN_RETURN.get(name, ANY)

        function = self.functions.get(name)
        if function is not None:
            if len(arguments) != function.arity:
                self._report(node, "RPR-T0007", f"{name}() expects {function.arity} arguments, got {len(arguments)}")
            self._record_function_call(node, name)

            bindings: dict[str, str] = {}
            type_parameters = set(function.type_parameters)
            for index, actual in enumerate(argument_types):
                if index >= len(function.parameter_types):
                    break
                expected = function.parameter_types[index]
                if expected is None:
                    continue
                if not self._bind_type_variables(expected, actual, type_parameters, bindings):
                    self._report(node, "RPR-T0014", f"argument {index + 1} to '{name}' expects {self._substitute_type(expected, bindings)}, got {actual}")
            for parameter, traits in function.trait_bounds.items():
                actual = bindings.get(parameter)
                if actual is None:
                    continue
                for trait in traits:
                    if not self._supports_trait(actual, trait):
                        self._report(node, "RPR-T0015", f"type {actual} does not satisfy trait bound {trait} for {parameter}")
            return self._substitute_type(function.return_type, bindings)
        return ANY

    def _check_builtin_effect(self, node: Node, name: str) -> None:
        if not self.function_stack:
            return
        info = self.function_stack[-1]
        required_effects = set(BUILTIN_ADDITIONAL_EFFECTS.get(name, ()))
        primary_effect = BUILTIN_EFFECTS.get(name)
        if primary_effect is not None:
            required_effects.add(primary_effect)
        for effect in sorted(required_effects):
            info.direct_effects.add(effect)
            info.effect_sites.append((name, effect, node))

    def _record_function_call(self, node: Node, name: str) -> None:
        if self.function_stack and name in self.functions:
            self.function_stack[-1].call_sites.append((name, node))

    def _check_callback_effects(
        self, node: Node, builtin_name: str, arguments: list[Node]
    ) -> None:
        for index in CALLBACK_ARGUMENTS.get(builtin_name, ()):
            if index >= len(arguments):
                continue
            callback = arguments[index]
            if callback.kind == "name" and callback.value in self.functions:
                self._record_function_call(node, callback.value)

    def _callback_return(self, node: Node) -> str:
        if node.kind == "name" and node.value in self.functions:
            return self.functions[node.value].return_type
        return ANY

    def _generic_parts(self, type_name: str) -> tuple[str, list[str]] | None:
        opening = type_name.find("<")
        if opening <= 0 or not type_name.endswith(">"):
            return None
        head = type_name[:opening]
        body = type_name[opening + 1:-1]
        parts: list[str] = []
        depth = 0
        start = 0
        for index, char in enumerate(body):
            if char == "<":
                depth += 1
            elif char == ">":
                depth -= 1
            elif char == "," and depth == 0:
                parts.append(body[start:index].strip())
                start = index + 1
        parts.append(body[start:].strip())
        return head, parts

    def _bind_type_variables(
        self, expected: str, actual: str, type_parameters: set[str], bindings: dict[str, str]
    ) -> bool:
        if expected in type_parameters:
            previous = bindings.get(expected)
            if previous is None:
                bindings[expected] = actual
                return True
            return self._assignable(previous, actual) and self._assignable(actual, previous)
        expected_parts = self._generic_parts(expected)
        actual_parts = self._generic_parts(actual)
        if expected_parts and actual_parts and expected_parts[0] == actual_parts[0] and len(expected_parts[1]) == len(actual_parts[1]):
            return all(
                self._bind_type_variables(left, right, type_parameters, bindings)
                for left, right in zip(expected_parts[1], actual_parts[1])
            )
        return self._assignable(expected, actual)

    def _substitute_type(self, type_name: str, bindings: dict[str, str]) -> str:
        parts = self._generic_parts(type_name)
        if parts:
            return parts[0] + "<" + ", ".join(self._substitute_type(item, bindings) for item in parts[1]) + ">"
        return bindings.get(type_name, type_name)

    def _supports_trait(self, type_name: str, trait: str) -> bool:
        if trait not in SUPPORTED_TRAITS:
            return False
        if trait == "Numeric":
            return self._numeric(type_name)
        primitive = {"Int", "Float", "Number", "Bool", "Text", "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64"}
        if trait in {"Copy", "Clone", "Eq", "Ord", "Display"}:
            return type_name in primitive
        return False

    def _zip_result_type(self, name: str, argument_types: list[str]) -> str:
        """Preserve the common payload and error types produced by Result zips."""
        expected_count = {"zip_ok": 2, "zip3_ok": 3}.get(name)
        fallback = "Result<List[Any], Any>"
        if expected_count is None or len(argument_types) != expected_count:
            return fallback

        payload_types: list[str] = []
        error_types: list[str] = []
        for type_name in argument_types:
            parts = self._generic_parts(type_name)
            if parts is None or parts[0] != "Result" or len(parts[1]) != 2:
                return fallback
            payload_types.append(parts[1][0])
            error_types.append(parts[1][1])

        payload_type = self._unify_all(payload_types)
        error_type = self._unify_all(error_types)
        return f"Result<List<{payload_type}>, {error_type}>"

    def _result_call_type(
        self,
        name: str,
        argument_nodes: list[Node],
        argument_types: list[str],
        call_node: Node,
    ) -> str | None:
        """Infer Result/Option return types for call and pipe expressions."""
        if name == "ok":
            return f"Result<{argument_types[0] if argument_types else ANY}, Any>"
        if name == "err":
            return f"Result<Any, {argument_types[0] if argument_types else ANY}>"
        if name == "some":
            return f"Option<{argument_types[0] if argument_types else ANY}>"
        if name == "none":
            return "Option[Any]"
        if name in {"result_is_ok", "result_is_err", "option_is_some", "option_is_none"}:
            return "Bool"
        if name in {"result_value", "result_error", "option_value"} and argument_types:
            parts = self._generic_parts(argument_types[0])
            if name == "result_value":
                return parts[1][0] if parts and parts[0] == "Result" and len(parts[1]) == 2 else ANY
            if name == "result_error":
                return parts[1][1] if parts and parts[0] == "Result" and len(parts[1]) == 2 else ANY
            return parts[1][0] if parts and parts[0] == "Option" and len(parts[1]) == 1 else ANY
        if name == "option_or" and len(argument_types) == 2:
            parts = self._generic_parts(argument_types[0])
            value_type = parts[1][0] if parts and parts[0] == "Option" else ANY
            return self._unify(value_type, argument_types[1])
        if name == "map_ok" and len(argument_types) == 2:
            parts = self._generic_parts(argument_types[0])
            mapped = self._callback_return(argument_nodes[1])
            if parts and parts[0] == "Result" and len(parts[1]) == 2:
                return f"Result<{mapped}, {parts[1][1]}>"
            return "Result[Any, Any]"
        if name == "map_err" and len(argument_types) == 2:
            parts = self._generic_parts(argument_types[0])
            mapped = self._callback_return(argument_nodes[1])
            if parts and parts[0] == "Result" and len(parts[1]) == 2:
                return f"Result<{parts[1][0]}, {mapped}>"
            return "Result[Any, Any]"
        if name in {"zip_ok", "zip3_ok"}:
            return self._zip_result_type(name, argument_types)
        return None

    def _flow_type(self, left_node: Node, right_node: Node, left_type: str) -> str:
        # A line-leading flow step may use a bare callee (-> sum) or a normal
        # call (-> map(callback)); runtime composition injects the left value
        # as argument zero in either case.
        if right_node.kind == "call":
            children = right_node.children or []
            callee = children[0]
            extra_nodes = children[1:]
        elif right_node.kind == "name":
            callee = right_node
            extra_nodes = []
        else:
            return ANY
        extra_types = [self._expression(item) for item in extra_nodes]
        if callee.kind != "name":
            return ANY
        name = callee.value
        if name in BUILTIN_ARITY:
            minimum, maximum = BUILTIN_ARITY[name]
            supplied = 1 + len(extra_nodes)
            if supplied < minimum or (maximum is not None and supplied > maximum):
                expected = str(minimum) if minimum == maximum else (
                    f"at least {minimum}" if maximum is None else f"{minimum}..{maximum}"
                )
                self._report(right_node, "RPR-T0007", f"{name}() expects {expected} arguments, got {supplied}")
            self._check_builtin_arguments(right_node, name, [left_type, *extra_types])
            self._check_builtin_effect(right_node, name)
            self._check_callback_effects(right_node, name, [left_node, *extra_nodes])
            inferred_result = self._result_call_type(
                name, [left_node, *extra_nodes], [left_type, *extra_types], right_node
            )
            if inferred_result is not None:
                return inferred_result
            if name == "map":
                callback = extra_nodes[0] if extra_nodes else None
                if callback is not None and callback.kind == "name" and callback.value in self.functions:
                    return f"List[{self.functions[callback.value].return_type}]"
                return "List[Any]"
            if name in {"keep", "filter", "sorted", "sort_by", "take", "drop", "unique", "rest", "duck_require"}:
                return left_type
            if name == "sum":
                return "Number"
            if name in {"size", "length", "len"}:
                return "Int"
            if name in {"text", "to_str", "join", "trim", "lower", "upper"}:
                return "Text"
            if name == "reverse":
                return left_type
            if name in BUILTIN_RETURN:
                return BUILTIN_RETURN[name]
        function = self.functions.get(name)
        if function is not None:
            supplied = 1 + len(extra_nodes)
            if supplied != function.arity:
                self._report(right_node, "RPR-T0007", f"{name}() expects {function.arity} arguments, got {supplied}")
            self._record_function_call(right_node, name)
            return function.return_type
        return ANY

    def _check_builtin_arguments(self, node: Node, name: str, types: list[str]) -> None:
        if not types:
            return
        if name in SHELLFISH_FUNCTION_NAMES:
            if types[0] not in {"Text", ANY}:
                self._report(
                    node, "RPR-T0005",
                    f"{name}() label must be Text, got {types[0]}",
                )
            if len(types) > 1:
                metadata_type = types[1]
                if metadata_type not in {"Map", NOTHING, ANY} and not metadata_type.startswith("Map["):
                    self._report(
                        node, "RPR-T0008",
                        f"{name}() metadata must be a Map or nothing, got {metadata_type}",
                    )
        sequence_builtins = {
            "size", "first", "rest", "sum", "sorted", "sort_by", "map", "keep",
            "filter", "fold", "reduce", "chunk", "take", "drop", "flatten",
            "reverse", "unique", "join", "contains",
        }
        if name in sequence_builtins:
            sequence_type = types[0]
            if sequence_type != ANY and not (
                sequence_type.startswith("List[") or sequence_type in {"Text", "Map"}
            ):
                self._report(node, "RPR-T0008", f"{name}() expects a collection or Text, got {sequence_type}")
        if name in {"quotient", "remainder", "is_divisible", "divmod_euclidean", "euclidean_divmod"}:
            for value_type in types[:2]:
                if value_type not in {"Int", ANY}:
                    self._report(node, "RPR-T0009", f"{name}() expects Int arguments, got {value_type}")

        if name in {"functionalitet", "functionalitet_register"}:
            if types[0] not in {"Map", ANY}:
                self._report(
                    node, "RPR-T0020",
                    f"{name}() expects a functionalitet descriptor Map, got {types[0]}",
                )
        if name in {"functionalitet_enable", "functionalitet_disable", "functionalitet_get"}:
            if types[0] not in {"Text", ANY}:
                self._report(
                    node, "RPR-T0021",
                    f"{name}() expects a functionalitet name as Text, got {types[0]}",
                )
        if name == "functionalitet_supports":
            for value_type in types[:2]:
                if value_type not in {"Text", ANY}:
                    self._report(
                        node, "RPR-T0021",
                        f"functionalitet_supports() expects Text arguments, got {value_type}",
                    )
        if name == "functionalitet_extend":
            if types[0] not in {"Text", ANY}:
                self._report(
                    node, "RPR-T0021",
                    f"functionalitet_extend() base name must be Text, got {types[0]}",
                )
            if types[1] not in {"Map", ANY}:
                self._report(
                    node, "RPR-T0020",
                    f"functionalitet_extend() patch must be a Map, got {types[1]}",
                )

        if name in {"duck_has", "duck_supports"} and len(types) > 1:
            if types[1] not in {"Text", ANY}:
                self._report(node, "RPR-T0005", f"{name}() expects a text field or capability name, got {types[1]}")

        if name in {"duck_require", "duck_probe"} and len(types) > 1:
            fields_type = types[1]
            if fields_type not in {"Text", ANY} and not fields_type.startswith("List[Text"):
                self._report(node, "RPR-T0008", f"{name}() expects field names as Text or List[Text], got {fields_type}")

        if name == "duck_require" and types[0] not in {"Map", ANY}:
            self._report(node, "RPR-T0008", f"duck_require() expects a Map, got {types[0]}")

        if name == "duck_has" and types[0] not in {"Map", ANY}:
            self._report(node, "RPR-T0008", f"duck_has() expects a Map, got {types[0]}")

        if name == "duck_adapt" and any(item not in {"Map", ANY} for item in types[:2]):
            self._report(node, "RPR-T0008", "duck_adapt() expects source and defaults to be Maps")

        result_builtins = {
            "is_ok", "is_err", "result_is_ok", "result_is_err", "result_value",
            "result_error", "result_context", "result_or", "result_map",
            "result_and_then", "result_recover", "map_ok", "map_err", "zip_ok", "zip3_ok",
        }
        if name in result_builtins and types:
            checked_types = types if name in {"zip_ok", "zip3_ok"} else types[:1]
            for value_type in checked_types:
                if value_type != ANY and not value_type.startswith(("Result<", "Result[")):
                    self._report(node, "RPR-T0011", f"{name}() expects a Result, got {value_type}")

        if name in {"option_is_some", "option_is_none", "option_value", "option_or"} and types:
            if types[0] != ANY and not types[0].startswith(("Option<", "Option[")):
                self._report(node, "RPR-T0011", f"{name}() expects an Option, got {types[0]}")

        if name == "ok" and len(types) > 1 and types[1] not in {"Context", "Optional[Context]", ANY}:
            self._report(node, "RPR-T0012", f"ok() context must be Context, got {types[1]}")

        if name == "err":
            if types and types[0] not in {"Text", ANY}:
                self._report(node, "RPR-T0005", "err() error code must be Text")
            if len(types) > 1 and types[1] not in {"Text", ANY}:
                self._report(node, "RPR-T0005", "err() message must be Text")
            if len(types) > 2 and types[2] not in {"Map", ANY}:
                self._report(node, "RPR-T0008", "err() details must be a Map")
            if len(types) > 3 and types[3] not in {"Context", "Optional[Context]", ANY}:
                self._report(node, "RPR-T0012", "err() context must be Context")

        if name == "request_context":
            if types and types[0] not in {"Text", ANY}:
                self._report(node, "RPR-T0005", "request_context() request_id must be Text")
            for value_type in types[1:3]:
                if value_type not in {"Text", NOTHING, ANY}:
                    self._report(node, "RPR-T0005", "request_context() trace and parent IDs must be Text or nothing")
            if len(types) > 3 and types[3] not in {"Map", ANY}:
                self._report(node, "RPR-T0008", "request_context() metadata must be a Map")

        if name in {"context_with", "context_get"}:
            accepted_context = {"Context", ANY}
            if name == "context_get":
                accepted_context.add("Optional[Context]")
            if types and types[0] not in accepted_context:
                self._report(node, "RPR-T0012", f"{name}() expects a Context")
            if len(types) > 1 and types[1] not in {"Text", ANY}:
                self._report(node, "RPR-T0005", f"{name}() key must be Text")

        if name == "context_to_map" and types and types[0] not in {"Context", "Optional[Context]", ANY}:
            self._report(node, "RPR-T0012", "context_to_map() expects a Context")



    def _element_type(self, type_name: str, node: Node | None = None) -> str:
        if type_name.startswith("List[") and type_name.endswith("]"):
            return type_name[5:-1]
        if type_name == "Range[Int]":
            return "Int"
        if type_name == "Text":
            return "Text"
        if type_name in {ANY, "Map"}:
            return ANY
        if node is not None:
            self._report(node, "RPR-T0008", f"cannot iterate or index a value of type {type_name}")
        return ANY

    def _find_binding(self, name: str) -> Binding | None:
        for scope in reversed(self.scopes):
            if name in scope:
                return scope[name]
        return None

    def _numeric(self, type_name: str) -> bool:
        if type_name in NUMERIC | {"Number", ANY}:
            return True
        for function in reversed(self.function_stack):
            if type_name in function.type_parameters:
                return "Numeric" in function.trait_bounds.get(type_name, ())
        return False

    def _assignable(self, expected: str, actual: str) -> bool:
        if expected == ANY or actual == ANY or expected == actual:
            return True
        if expected == "Float" and actual == "Int":
            return True
        if expected == "Number" and actual in NUMERIC:
            return True
        if expected.startswith("&") or actual.startswith("&"):
            return expected == actual or expected == ANY
        if expected.startswith("List[") and actual.startswith("List["):
            return expected == "List[Any]" or expected == actual
        expected_parts = self._generic_parts(expected)
        actual_parts = self._generic_parts(actual)
        if expected_parts and actual_parts and expected_parts[0] == actual_parts[0] and len(expected_parts[1]) == len(actual_parts[1]):
            return all(self._assignable(left, right) or left == "Any" for left, right in zip(expected_parts[1], actual_parts[1]))
        return False

    def _unify_all(self, types: list[str]) -> str:
        if not types:
            return ANY
        result = types[0]
        for item in types[1:]:
            result = self._unify(result, item)
        return result

    def _unify(self, left: str, right: str) -> str:
        if left == right:
            return left
        if left.startswith("Result[") and right.startswith("Result["):
            left_payload = self._result_payload(left)
            right_payload = self._result_payload(right)
            if left_payload == NOTHING:
                return right
            if right_payload == NOTHING:
                return left
            return f"Result[{self._unify(left_payload, right_payload)}]"
        if left == ANY or right == ANY:
            return ANY
        if left in NUMERIC and right in NUMERIC:
            return "Float"
        if left == "Number" and right in NUMERIC | {"Number"}:
            return "Number"
        if right == "Number" and left in NUMERIC | {"Number"}:
            return "Number"
        if left == NOTHING:
            return f"Optional[{right}]"
        if right == NOTHING:
            return f"Optional[{left}]"
        return f"Union[{left},{right}]"

    def _report(
        self,
        node: Node,
        code: str,
        message: str,
        *,
        details: dict[str, Any] | None = None,
    ) -> None:
        localized = localize_type_message(node.token.locale, code, message)
        self.diagnostics.append(
            TypeDiagnostic(
                code,
                localized,
                node.token.line,
                node.token.column,
                span=span_for_node(node, self.filename),
                syntax_mode=node.token.syntax_mode,
                locale=node.token.locale,
                details=dict(details or {}),
            )
        )


def check_tree(tree: Node, filename: str = "<memory>") -> TypeCheckResult:
    """Run the canonical semantic checker on an already parsed Reaper AST."""
    if not isinstance(tree, Node):
        raise TypeError("check_tree expects a parsed Reaper Node")
    return TypeChecker(filename).check(tree)


def check_source(
    source: str,
    filename: str = "<memory>",
    *,
    syntax: str | None = None,
) -> TypeCheckResult:
    """Parse and check source through the canonical Reaper semantic path."""
    return check_tree(parse(source, filename, syntax=syntax), filename)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Run conservative static type analysis on a Reaper .rpr source file.")
    parser.add_argument("source", type=Path, help="Reaper source file")
    parser.add_argument("--json", action="store_true", help="emit machine-readable diagnostics")
    args = parser.parse_args(argv)
    try:
        source = args.source.read_text(encoding="utf-8")
        result = check_source(source, str(args.source))
    except (OSError, UnicodeError, ReaperError, ValueError) as error:
        payload = {"ok": False, "file": str(args.source), "error": str(error)}
        print(json.dumps(payload, ensure_ascii=False, indent=2) if args.json else f"reaper typecheck: {error}")
        return 2
    if args.json:
        print(json.dumps(result.as_dict(), ensure_ascii=False, indent=2))
    else:
        for diagnostic in result.diagnostics:
            print(f"{args.source}:{diagnostic.line}:{diagnostic.column}: {diagnostic.severity} {diagnostic.code}: {diagnostic.message}")
        errors = result.as_dict()["summary"]["errors"]
        warnings = result.as_dict()["summary"]["warnings"]
        print(f"Reaper typecheck: {'PASS' if result.ok else 'FAIL'} ({errors} error(s), {warnings} warning(s))")
    return 0 if result.ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
