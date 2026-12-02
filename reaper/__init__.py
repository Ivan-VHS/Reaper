"""Reaper — a small, flow-first programming language."""

from .errors import ExecutionLimitError, LexError, ParseError, ReaperError, ReaperRuntimeError
from .evolution import EvolutionEngine, EvolutionReport
from .runtime import Interpreter, run

__version__ = "0.1.0"
__all__ = [
    "ExecutionLimitError", "EvolutionEngine", "EvolutionReport", "Interpreter",
    "LexError", "ParseError", "ReaperError", "ReaperRuntimeError", "run", "__version__",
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
