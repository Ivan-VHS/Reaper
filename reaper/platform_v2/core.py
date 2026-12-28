"""Unified parse, type, effect and Typed AST pipeline for Reaper Core v2."""

from __future__ import annotations

from dataclasses import dataclass
import hashlib
from typing import Any, Iterable

from ..errors import ReaperError
from ..parser import Node, parse
from ..typecheck import TypeChecker, TypeCheckResult
from .effects import EffectReport, analyze_effects
from .typed_ast import TypedAstResult, build_typed_ast


@dataclass(frozen=True, slots=True)
class CoreCompilation:
    source_id: str
    source_digest: str
    syntax_version: str
    typed_ast: dict[str, Any] | None
    effects: EffectReport | None
    diagnostics: tuple[dict[str, Any], ...]
    type_result: TypeCheckResult | None = None

    @property
    def ok(self) -> bool:
        return not any(item.get("severity") == "error" for item in self.diagnostics)

    def as_dict(self, include_ast: bool = True) -> dict[str, Any]:
        result: dict[str, Any] = {
            "schema": "reaper.compilation.v2",
            "source_id": self.source_id,
            "source_digest": self.source_digest,
            "syntax": self.syntax_version,
            "ok": self.ok,
            "effects": None if self.effects is None else self.effects.as_dict(),
            "typecheck": None if self.type_result is None else self.type_result.as_dict(),
            "diagnostics": list(self.diagnostics),
        }
        if include_ast:
            result["typed_ast"] = self.typed_ast
        return result


def compile_source(
    source: str,
    source_id: str = "<memory>",
    *,
    allowed_effects: Iterable[str] | None = None,
) -> CoreCompilation:
    """Compile one source unit through the shared parser, type and effect passes."""
    if not isinstance(source, str):
        raise TypeError("Reaper source must be text")
    digest = hashlib.sha256(source.encode("utf-8")).hexdigest()
    diagnostics: list[dict[str, Any]] = []
    try:
        tree = parse(source, source_id)
    except ReaperError as error:
        span = getattr(error, "span", None)
        diagnostics.append({
            "code": "RPR-SYN-0001",
            "message": str(error),
            "severity": "error",
            "line": int(getattr(span, "line", 1)),
            "column": int(getattr(span, "col", 1)),
            "stage": "syntax",
        })
        return CoreCompilation(
            source_id, digest, "reaper.syntax/core-v2", None, None, tuple(diagnostics)
        )

    checker = TypeChecker(source_id, effect_profile="platform-v2")
    types_by_node: dict[int, str] = {}
    type_result: TypeCheckResult | None = None
    original_expression = checker._expression

    def tracked_expression(node: Node) -> str:
        result = original_expression(node)
        types_by_node[id(node)] = result
        return result

    checker._expression = tracked_expression
    try:
        type_result = checker.check(tree)
        diagnostics.extend({
            **item.as_dict(),
            "stage": "type",
        } for item in type_result.diagnostics)
    except (ReaperError, ValueError, TypeError) as error:
        diagnostics.append({
            "code": "RPR-TYP-9000",
            "message": str(error),
            "severity": "error",
            "line": 1,
            "column": 1,
            "stage": "type",
        })

    effect_report = analyze_effects(tree, allowed_effects)
    diagnostics.extend({
        **item.as_dict(),
        "stage": "effects",
    } for item in effect_report.diagnostics)

    typed_result: TypedAstResult = build_typed_ast(
        source, source_id, tree, types_by_node, effect_report
    )
    diagnostics.extend({
        **item.as_dict(),
        "stage": "typed-ast",
    } for item in typed_result.diagnostics)

    diagnostics.sort(key=lambda item: (
        item.get("line", 1),
        item.get("column", 1),
        item.get("code", ""),
        item.get("message", ""),
    ))
    return CoreCompilation(
        source_id,
        digest,
        "reaper.syntax/core-v2",
        typed_result.document,
        effect_report,
        tuple(diagnostics),
        type_result,
    )
