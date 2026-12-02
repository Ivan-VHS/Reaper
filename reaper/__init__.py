"""Reaper — a small, flow-first programming language."""

from .composition import compose, concat, concat_text, merge_mappings, pipe
from .arithmetic import (
    accumulate, aggregate, amplify, cartesianize, combine, compute, compound,
    convolve, couple, cross_multiply, expand, exponentiate, factor, fuse,
    multiply, pair, product, scale,
)
from .decomposition import (
    DivisionResult, decompose_sequence, distribute_weighted, divide_fraction,
    euclidean_divmod, factor_pairs, recombine, split_evenly,
)
from .errors import ExecutionLimitError, LexError, ParseError, ReaperError, ReaperRuntimeError
from .evolution import EvolutionEngine, EvolutionReport
from .runtime import Interpreter, run
from .reaper_systems import (
    ARCHITECTURE_FEATURES,
    ArchitectureError,
    CapabilityError,
    EpochArena,
    EpochReport,
    FFIPermissions,
    ForeignFunction,
    ForeignFunctionSpec,
    HealthReport,
    HotspotProfiler,
    IRModule,
    IRNode,
    MailboxFull,
    MissingEffectError,
    ProfileSnapshot,
    ProfileTier,
    RelayNetwork,
    SnapshotCodec,
    SovereignUnit,
    StateSnapshot,
    VanguardSentinel,
    architecture_summary,
    effect_scope,
    require_effect,
    requires_effects,
)

__version__ = "0.1.0"
__all__ = [
    "ARCHITECTURE_FEATURES", "ArchitectureError", "CapabilityError",
    "EpochArena", "EpochReport", "ExecutionLimitError", "FFIPermissions",
    "ForeignFunction", "ForeignFunctionSpec", "HealthReport", "HotspotProfiler",
    "IRModule", "IRNode", "Interpreter", "LexError", "MailboxFull",
    "MissingEffectError", "ParseError", "ProfileSnapshot", "ProfileTier",
    "ReaperError", "ReaperRuntimeError", "RelayNetwork", "SnapshotCodec",
    "SovereignUnit", "StateSnapshot", "VanguardSentinel", "architecture_summary",
    "effect_scope", "require_effect", "requires_effects", "run", "__version__",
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
