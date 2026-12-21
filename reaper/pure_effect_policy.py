"""Strict pure-only policy layered over Reaper's existing effect inference."""
from __future__ import annotations
from dataclasses import dataclass
from typing import Any, Callable, Iterable

PURE_BUILTINS = frozenset({
    "ok", "err", "some", "none", "result_is_ok", "result_is_err", "result_value",
    "result_error", "option_is_some", "option_is_none", "option_value", "option_or",
    "map_ok", "map_err", "zip_ok", "zip3_ok", "divmod_euclidean", "euclidean_divmod",
    "quotient", "remainder", "is_divisible", "size", "len", "text", "to_str", "number",
    "to_int", "kind", "has_key", "get", "first", "rest", "sum", "contains", "starts_with",
    "ends_with", "token_catalog", "token_info", "token_is_reserved",
})
EFFECTFUL_BUILTINS = frozenset({
    "say", "ask", "file_open", "file_read", "file_write", "file_close", "with_file",
    "read_json", "write_json", "app_run", "ffi_open", "ffi_bind", "ffi_close", "pytyliki_open",
    "maza_status", "maza_links", "maza_refresh", "maza_detach", "consent_check", "consent_revoke",
    "heap_collect", "region_begin", "region_end", "emit", "throw",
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
    if kind == "call":
        children = getattr(node, "children", None) or []
        return getattr(children[0], "value", None) if children and getattr(children[0], "kind", None) == "name" else None
    if kind == "binary" and getattr(node, "value", None) == "::":
        children = getattr(node, "children", None) or []
        if len(children) > 1:
            target = children[1]
            if getattr(target, "kind", None) == "name":
                return getattr(target, "value", None)
            nested = getattr(target, "children", None) or []
            if getattr(target, "kind", None) == "call" and nested and getattr(nested[0], "kind", None) == "name":
                return getattr(nested[0], "value", None)
    return None

def evaluate_pure_policy(tree: Any, *, strict_unknown: bool = True, analyzer: Callable[..., Any] | None = None,
                         pure_builtins: Iterable[str] = PURE_BUILTINS,
                         effectful_builtins: Iterable[str] = EFFECTFUL_BUILTINS) -> PurePolicyResult:
    """Check effect closure without executing source and without granting host capabilities."""
    if analyzer is None:
        from .platform_v2.effects import analyze_effects
        analyzer = analyze_effects
    report = analyzer(tree, allowed_effects=())
    combined_effects = set(getattr(report, "module_effects", ()))
    for values in getattr(report, "function_effects", {}).values():
        combined_effects.update(values)
    effects = tuple(sorted(combined_effects))
    functions = {
        getattr(item, "value", (None,))[0]
        for item in (getattr(tree, "children", None) or [])
        if getattr(item, "kind", None) == "function" and isinstance(getattr(item, "value", None), tuple)
    }
    known_pure, known_effectful = set(pure_builtins), set(effectful_builtins)
    unknown, diagnostics, stack = set(), [], [tree]
    while stack:
        node = stack.pop()
        if getattr(node, "kind", None) in {"call", "binary"}:
            name = _called_name(node)
            if name is None and getattr(node, "kind", None) == "call" and strict_unknown:
                token = getattr(node, "token", None)
                diagnostics.append(PurePolicyDiagnostic("RPR-EFF0005", "dynamic call target is unresolved in strict pure mode",
                                                        int(getattr(token, "line", 1)), int(getattr(token, "column", 1))))
            elif name and name not in functions and name not in known_pure and name not in known_effectful:
                unknown.add(name)
        stack.extend(reversed(getattr(node, "children", None) or []))
    if strict_unknown:
        for name in sorted(unknown):
            diagnostics.append(PurePolicyDiagnostic("RPR-EFF0005", f"unknown call '{name}' is not admitted by strict pure mode", 1, 1))
    for item in getattr(report, "diagnostics", ()):
        if getattr(item, "severity", "error") == "error":
            diagnostics.append(PurePolicyDiagnostic(str(getattr(item, "code", "RPR-EFF0004")),
                str(getattr(item, "message", "effect policy rejected operation")), int(getattr(item, "line", 1)),
                int(getattr(item, "column", 1)), "error"))
    if effects and not any(x.code == "RPR-EFF0004" for x in diagnostics):
        diagnostics.append(PurePolicyDiagnostic("RPR-EFF0004", "pure module requires host effects: " + ", ".join(effects), 1, 1))
    return PurePolicyResult(not any(x.severity == "error" for x in diagnostics), effects, tuple(sorted(unknown)), tuple(diagnostics))
