"""Single composition root for Reaper's verified portable compile session.

This session intentionally wraps the currently shipped Quarry IR front end.
The cross-backend FlowIR integration remains separately evidence-gated by
language/semantic_core.v1.json; this module does not claim to complete it.
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import Any

from .compiler import (
    CompilationUnit,
    OptimizationStats,
    compile_source,
    optimize,
    verify_ir,
)


@dataclass(frozen=True, slots=True)
class CompileSessionResult:
    """Stable result returned by the one portable compiler composition root."""

    unit: CompilationUnit
    optimization: OptimizationStats | None = None

    def as_dict(self) -> dict[str, Any]:
        result = self.unit.as_dict()
        if self.optimization is not None:
            result["optimization"] = {
                "nodes_before": self.optimization.nodes_before,
                "nodes_after": self.optimization.nodes_after,
                "folded_expressions": self.optimization.folded_expressions,
            }
        return result


def compile_session(
    source: str,
    filename: str = "<memory>",
    *,
    strict: bool = False,
    optimize_literals: bool = False,
    max_text_length: int = 1_000_000,
) -> CompileSessionResult:
    """Run parse, type analysis, lowering, verification and optional optimization.

    All front ends should call this function rather than rebuilding the compiler
    sequence. A failed strict type check or verifier check is returned as the
    original structured exception; no partial artifact is published.
    """
    unit = compile_source(source, filename, strict=strict)
    verify_ir(unit.root)

    optimization = None
    if optimize_literals:
        unit, optimization = optimize(unit, max_text_length=max_text_length)
        verify_ir(unit.root)

    return CompileSessionResult(unit=unit, optimization=optimization)


__all__ = ["CompileSessionResult", "compile_session"]
