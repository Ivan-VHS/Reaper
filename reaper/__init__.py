"""Reaper — a small, flow-first programming language."""

from .composition import compose, concat, concat_text, merge_mappings, pipe
from .decomposition import (
    DivisionResult, decompose_sequence, distribute_weighted, divide_fraction,
    euclidean_divmod, factor_pairs, recombine, split_evenly,
)
from .errors import ExecutionLimitError, LexError, ParseError, ReaperError, ReaperRuntimeError
from .evolution import EvolutionEngine, EvolutionReport
from .atlas import ARCHITECTURES, LANGUAGES, format_atlas, search_atlas
from .runtime import Interpreter, run
from .glyphs import GLYPHS, GlyphSpec
from .memory import MemoryArena, MemoryBuffer, MemoryFrame, MemoryPool, MemoryView

__version__ = "0.1.0"
__all__ = [
    "ARCHITECTURES", "LANGUAGES", "DivisionResult", "ExecutionLimitError", "EvolutionEngine", "EvolutionReport",
    "compose", "concat", "concat_text", "merge_mappings", "pipe",
    "Interpreter", "LexError", "ParseError", "ReaperError", "ReaperRuntimeError",
    "GLYPHS", "GlyphSpec", "MemoryArena", "MemoryBuffer", "MemoryFrame", "MemoryPool", "MemoryView",
    "decompose_sequence", "distribute_weighted", "divide_fraction",
    "euclidean_divmod", "factor_pairs", "format_atlas", "recombine", "run", "search_atlas", "split_evenly",
    "__version__",
]


_GIFT_PLANNER_EXPORTS = {
    "Candy", "CandyLine", "GiftPlan", "GreetingEdge", "allocate_equal",
    "allocate_weighted", "build_candy_basket", "build_greeting_graph",
    "combination_count", "percent_of", "plan_gift",
}


def __getattr__(name: str):
    if name in _GIFT_PLANNER_EXPORTS:
        from . import gift_planner
        return getattr(gift_planner, name)
    raise AttributeError(f"module {__name__!r} has no attribute {name!r}")
