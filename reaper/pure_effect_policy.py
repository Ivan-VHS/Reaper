"""Strict pure-only policy layered over Reaper's existing effect inference."""
from __future__ import annotations
from dataclasses import dataclass
from typing import Any, Callable, Iterable, Mapping

PURE_BUILTINS = frozenset({
    "ok", "err", "some", "none", "result_is_ok", "result_is_err", "result_value",
    "result_error", "option_is_some", "option_is_none", "option_value", "option_or",
    "map_ok", "map_err", "zip_ok", "zip3_ok", "divmod_euclidean", "euclidean_divmod",
    "quotient", "remainder", "is_divisible", "size", "len", "text", "to_str", "number",
    "to_int", "kind", "has_key", "get", "first", "rest", "sum", "contains", "starts_with",
    "ends_with", "token_catalog", "token_info", "token_is_reserved",
    "neko.extension", "neko.combine_extension",
})
EFFECTFUL_BUILTINS = frozenset({
    "say", "ask", "file_open", "file_read", "file_write", "file_close", "with_file",
    "read_json", "write_json", "app_run", "ffi_open", "ffi_bind", "ffi_close", "pytyliki_open",
    "maza_status", "maza_links", "maza_refresh", "maza_detach", "consent_check", "consent_revoke",
    "heap_collect", "region_begin", "region_end", "emit", "throw",
    "neko.pack", "neko.verify", "neko.inspect", "neko.unpack",
})

@dataclass(frozen=True, slots=True)
class PurePolicyDiagnostic:
    code: str
    message: str
    line: int
    column: int
    severity: str = "error"
    def as_dict(self) -> dict[str, Any]:
        return {"code": self.code, "message": self.message, "line": self.line, "column": self.column, "severity": self.severity}

@dataclass(frozen=True, slots=True)
class PurePolicyResult:
    ok: bool
    effects: tuple[str, ...]
    unknown_calls: tuple[str, ...]
    diagnostics: tuple[PurePolicyDiagnostic, ...]
    def as_dict(self) -> dict[str, Any]:
        return {"schema": "reaper.pure-policy-report.v1", "ok": self.ok, "effects": list(self.effects),
                "unknown_calls": list(self.unknown_calls), "diagnostics": [x.as_dict() for x in self.diagnostics]}

def _called_name(node: Any) -> str | None:
    kind = getattr(node, "kind", None)

    def callable_name(target: Any) -> str | None:
        target_kind = getattr(target, "kind", None)
        if target_kind == "name":
            return getattr(target, "value", None)
        if target_kind == "member":
            children = getattr(target, "children", None) or []
            if children and getattr(children[0], "kind", None) == "name":
                return f"{children[0].value}.{target.value}"
        return None

    if kind == "call":
        children = getattr(node, "children", None) or []
        return callable_name(children[0]) if children else None
    if kind == "binary" and getattr(node, "value", None) == "::":
        children = getattr(node, "children", None) or []
        if len(children) > 1:
            target = children[1]
            if getattr(target, "kind", None) in {"name", "member"}:
                return callable_name(target)
            nested = getattr(target, "children", None) or []
            if getattr(target, "kind", None) == "call" and nested:
                return callable_name(nested[0])
    return None

def _import_name(node: Any) -> str | None:
    value = getattr(node, "value", None)
    if isinstance(value, str):
        return value
    if isinstance(value, (tuple, list)) and value and isinstance(value[0], str):
        return value[0]
    if isinstance(value, dict):
        candidate = value.get("module") or value.get("path") or value.get("name")
        return candidate if isinstance(candidate, str) else None
    return None

def evaluate_pure_policy(tree: Any, *, strict_unknown: bool = True,
                         analyzer: Callable[..., Any] | None = None,
                         pure_builtins: Iterable[str] = PURE_BUILTINS,
                         effectful_builtins: Iterable[str] = EFFECTFUL_BUILTINS,
                         resolved_import_effects: Mapping[str, Iterable[str]] | None = None) -> PurePolicyResult:
    """Check effect closure without executing source or granting host capabilities.

    Imports are rejected unless the caller supplies a resolved module-effect
    summary. Missing module resolution therefore fails closed.
    """
    if analyzer is None:
        from .platform_v2.effects import analyze_effects
        analyzer = analyze_effects
    report = analyzer(tree, allowed_effects=())
    combined_effects = set(getattr(report, "module_effects", ()))
    for function_effects in getattr(report, "function_effects", {}).values():
        combined_effects.update(function_effects)
    functions = {
        getattr(item, "value", (None,))[0]
        for item in (getattr(tree, "children", None) or [])
        if getattr(item, "kind", None) == "function" and isinstance(getattr(item, "value", None), tuple)
    }
    known_pure, known_effectful = set(pure_builtins), set(effectful_builtins)
    import_effect_map = dict(resolved_import_effects or {})
    imported_effects, direct_effects, unknown, diagnostics = set(), set(), set(), []
    try:
        from .effects import effects_for_builtin
    except ImportError:
        effects_for_builtin = lambda _name: frozenset()
    stack = [tree]
    while stack:
        node = stack.pop()
        kind = getattr(node, "kind", None)
        if isinstance(kind, str) and (kind == "import" or kind.startswith("import_")):
            module_name = _import_name(node)
            if not module_name or module_name not in import_effect_map:
                token = getattr(node, "token", None)
                diagnostics.append(PurePolicyDiagnostic(
                    "RPR-EFF0006", "import effect contract is unresolved in strict pure mode",
                    int(getattr(token, "line", 1)), int(getattr(token, "column", 1))))
            else:
                effects = import_effect_map[module_name]
                if isinstance(effects, str):
                    diagnostics.append(PurePolicyDiagnostic("RPR-EFF0001", "resolved import effects must be a sequence, not text", 1, 1))
                else:
                    imported_effects.update(effects)
        if kind in {"call", "binary"}:
            name = _called_name(node)
            if name:
                direct_effects.update(effects_for_builtin(name))
            if name is None and kind == "call" and strict_unknown:
                token = getattr(node, "token", None)
                diagnostics.append(PurePolicyDiagnostic(
                    "RPR-EFF0005", "dynamic call target is unresolved in strict pure mode",
                    int(getattr(token, "line", 1)), int(getattr(token, "column", 1))))
            elif name and name not in functions and name not in known_pure and name not in known_effectful:
                unknown.add(name)
        stack.extend(reversed(getattr(node, "children", None) or []))
    if strict_unknown:
        for name in sorted(unknown):
            diagnostics.append(PurePolicyDiagnostic("RPR-EFF0005", f"unknown call '{name}' is not admitted by strict pure mode", 1, 1))
    effects = tuple(sorted(combined_effects | imported_effects | direct_effects))
    for item in getattr(report, "diagnostics", ()):
        if getattr(item, "severity", "error") == "error":
            diagnostics.append(PurePolicyDiagnostic(
                str(getattr(item, "code", "RPR-EFF0004")), str(getattr(item, "message", "effect policy rejected operation")),
                int(getattr(item, "line", 1)), int(getattr(item, "column", 1)), "error"))
    if effects and not any(item.code == "RPR-EFF0004" for item in diagnostics):
        diagnostics.append(PurePolicyDiagnostic("RPR-EFF0004", "pure module requires host effects: " + ", ".join(effects), 1, 1))
    return PurePolicyResult(not any(x.severity == "error" for x in diagnostics), effects, tuple(sorted(unknown)), tuple(diagnostics))
