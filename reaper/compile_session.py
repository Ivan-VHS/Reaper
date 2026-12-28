"""Single composition root for Reaper's verified portable compile session.

This session wraps the shipped Quarry IR front end. A bounded in-process cache
reuses verified immutable compile results for repeated identical source/options.
The cache is an optimization only: a miss follows the same parse/type/lower/verify
pipeline and no partial artifact is published.
"""
from __future__ import annotations

from dataclasses import dataclass
from functools import lru_cache
from typing import Any

from .compiler import (
    CompilationUnit,
    OptimizationStats,
    compile_source,
    optimize,
    verify_ir,
)

_COMPILE_CACHE_SCHEMA = "reaper.compile-session-cache.v1"
_COMPILE_CACHE_MAX_ENTRIES = 64
_COMPILE_CACHE_SOURCE_LIMIT_BYTES = 262_144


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


def _compile_session_uncached(
    source: str,
    filename: str,
    strict: bool,
    optimize_literals: bool,
    max_text_length: int,
) -> CompileSessionResult:
    unit = compile_source(source, filename, strict=strict)
    verify_ir(unit.root)

    optimization = None
    if optimize_literals:
        unit, optimization = optimize(unit, max_text_length=max_text_length)
        verify_ir(unit.root)

    return CompileSessionResult(unit=unit, optimization=optimization)


@lru_cache(maxsize=_COMPILE_CACHE_MAX_ENTRIES)
def _cached_compile_session(
    cache_schema: str,
    source: str,
    filename: str,
    strict: bool,
    optimize_literals: bool,
    max_text_length: int,
) -> CompileSessionResult:
    if cache_schema != _COMPILE_CACHE_SCHEMA:
        raise ValueError("unsupported Reaper compile-cache schema")
    return _compile_session_uncached(
        source, filename, strict, optimize_literals, max_text_length
    )


def compile_session(
    source: str,
    filename: str = "<memory>",
    *,
    strict: bool = False,
    optimize_literals: bool = False,
    max_text_length: int = 1_000_000,
) -> CompileSessionResult:
    """Run parse, type analysis, lowering, verification and optional optimization.

    Repeated identical inputs use a bounded 64-entry LRU cache of immutable,
    already-verified results. Large source strings bypass the cache so one
    exceptional input cannot pin a large amount of memory. Cache keys include
    filename and every compilation option; failed compilations are never cached.
    """
    if not isinstance(source, str) or not isinstance(filename, str):
        raise TypeError("source and filename must be strings")
    if not isinstance(strict, bool) or not isinstance(optimize_literals, bool):
        raise TypeError("strict and optimize_literals must be booleans")
    if isinstance(max_text_length, bool) or not isinstance(max_text_length, int) or max_text_length < 0:
        raise ValueError("max_text_length must be a non-negative integer")

    source_size = len(source.encode("utf-8"))
    if source_size > _COMPILE_CACHE_SOURCE_LIMIT_BYTES:
        return _compile_session_uncached(
            source, filename, strict, optimize_literals, max_text_length
        )

    return _cached_compile_session(
        _COMPILE_CACHE_SCHEMA,
        source,
        filename,
        strict,
        optimize_literals,
        max_text_length,
    )


def compile_cache_info() -> dict[str, int | None]:
    """Expose bounded cache counters without exposing cached source contents."""
    info = _cached_compile_session.cache_info()
    return {
        "hits": info.hits,
        "misses": info.misses,
        "max_entries": info.maxsize,
        "current_entries": info.currsize,
    }


def clear_compile_cache() -> None:
    """Clear process-local compile results, for tests and explicit cache resets."""
    _cached_compile_session.cache_clear()


__all__ = [
    "CompileSessionResult",
    "compile_session",
    "compile_cache_info",
    "clear_compile_cache",
]
