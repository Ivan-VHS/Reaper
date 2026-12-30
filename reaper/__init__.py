"""Reaper — a small, flow-first programming language."""

from .composition import compose, concat, concat_text, merge_mappings, pipe
from .arithmetic import (
    accumulate,
    aggregate,
    amplify,
    cartesianize,
    combine,
    compute,
    compound,
    convolve,
    couple,
    cross_multiply,
    expand,
    exponentiate,
    factor,
    fuse,
    multiply,
    pair,
    product,
    scale,
)
from .decomposition import (
    DivisionResult,
    decompose_sequence,
    distribute_weighted,
    divide_fraction,
    euclidean_divmod,
    factor_pairs,
    recombine,
    split_evenly,
)
from .errors import (
    ExecutionLimitError,
    LexError,
    ParseError,
    ReaperError,
    ReaperRuntimeError,
)
from .errors import ExecutionLimitError, LexError, ParseError, ReaperError, ReaperRuntimeError
from .result import (
    ErrorValue, RequestContext, ResultContractError, ResultValue,
    context_get, context_to_map, context_with, err, is_err, is_ok, ok,
    request_context, result_and_then, result_context, result_error,
    result_map, result_or, result_recover, result_value,
)
from .evolution import EvolutionEngine, EvolutionReport
from .clife import (
    CLifeError, ClifeError, Snapshot, RuntimeState, FaultEvent, FaultType,
    AwakeningBranch, save_snapshot, load_snapshot, restore_snapshot,
    branch_awakening, handle_fault, transition_steps,
)
from .runtime import Interpreter, run
from .parser import Node, ParseReport, parse, parse_recovering
from .system_functions import OverrideAuthority, ReaperSystemFunctions, SystemFunctionError, WorkerBudgetExceeded
from .ir import CanonicalIR, IRVerificationError, SourceMapEntry, lower as lower_to_ir
from .source import LineIndex, SourceSpan, Span, format_source_diagnostic
from .compile_session import CompileSessionResult, compile_session
from .semantic_ir import (
    FunctionSignature, IRCall, IRDiagnostic, IRIndex, IRIntrinsic, IRList,
    IRLiteral, IRNode, IRTypeChecker, IRTypeCheckResult, IRVar, NodeOrigin,
    SemanticAnalysisResult, SemanticIR, SemanticIRVerificationError,
    analyze_expression_source, lower_expression as lower_semantic_ir,
    typecheck_ir, verify_semantic_ir,
)
from .semantic_obligations import (
    FunctionEffects, MemoryRegion, OwnershipEvent, Resource, ResourceBudget,
    SemanticAnalysis as SemanticObligationAnalysis, SemanticObligationContract,
    SemanticObligationError, TargetABI, analyze_semantic_obligations,
    verify_semantic_obligations,
)

from .effects import (
    BUILTIN_EFFECTS, SUPPORTED_EFFECTS, effects_for_builtin,
    validate_effect_set,
)
from .semantic_pipeline import (
    SemanticStageResult, UnifiedSemanticResult, analyze_source_semantics,
)
from .vm import BytecodeProgram, VirtualMachine, assemble as assemble_bytecode
from .vhs_ir_v2 import (
    ExecutionResult as VHSIRExecutionResult,
    VHSIRDiagnostic,
    VHSIRExecutionError,
    VerificationReport as VHSIRVerificationReport,
    execute_module as execute_vhs_ir_module,
    verify_module as verify_vhs_ir_module,
)
from .vm import BytecodeProgram, VirtualMachine, assemble as assemble_bytecode
from .modules import ModuleCycleError, ModuleError, ModuleLoader
from .memory import HeapLimitError, MemoryManager, RegionError
from .resources import ResourceHandle, ResourceManager
from .file_formats import (
    FileFormat, classify_file, file_backend, file_format, file_format_registry,
    file_is_artifact, file_is_generated, file_is_secret, file_is_test, file_is_text, file_kind,
)
from .ffi import CAbiLibrary, FfiError, NativeFunction, PytylikiBridge
from .debugger import DebugSnapshot, DebuggerStopped, RuntimeDebugger
from .token_catalog import (
    TOKEN_CATALOG_SIZE,
    token_catalog,
    token_info,
    token_is_reserved,
)
from .thesis import ThesisLedger, ThesisLedgerError
from .embedded import (
    EmbeddedTarget, embedded_targets, embedded_profile, embedded_toolchain,
    embedded_inspect, embedded_build_plan,
)
from .functionalitet import (
    FUNCTIONALITET_SCHEMA, FunctionalitetError, FunctionalitetKind,
    FunctionalitetRegistry, FunctionalitetSpec, build_functionalitet,
    functionalitet_kinds, normalize_functionalitet_kind,
)
from .syntax_profiles import (
    SyntaxProfile, SyntaxProfileError, available_syntax_profiles,
    get_syntax_profile, register_syntax_profile, resolve_syntax_profile,
)
from .neko import NekoArtifact, NekoError, compose_file_extension, compose_files, extension_pair
from .neko_container import (
    NekoContainerError, NekoContainerInfo, NekoStreamInfo,
    extension_from_path as neko_extension_from_path,
    inspect_file as neko_inspect_file,
    pack_files as neko_pack_files,
    resolve_extension as neko_resolve_extension,
    unpack_file as neko_unpack_file,
    verify_file as neko_verify_file,
)
from .source_extensions import (
    CompositionArtifact, EssenceRule, SourceExtensionError,
    assign_two_letter_by_essence, compose_extension_codes,
    get_composition_extension, get_extension_pairs, get_two_letter_ext,
    infer_two_letter_by_essence, merge_reaper_sources,
    sum_two_exts_into_four, tag_reaper_source_file,
)

__version__ = "0.2.0"

__all__ = [
    "DivisionResult", "ExecutionLimitError", "ErrorValue", "RequestContext",
    "ResultContractError", "ResultValue", "ok", "err", "is_ok", "is_err",
    "result_value", "result_error", "result_context", "result_or", "result_map",
    "result_and_then", "result_recover", "request_context", "context_get",
    "context_with", "context_to_map", "RuntimeTransaction", "Snapshot", "TransactionConflict", "TransactionError", "TransactionLimitError", "EvolutionEngine", "EvolutionReport",
    "ThesisLedger", "ThesisLedgerError",
    "CLifeError", "ClifeError", "FaultType", "AwakeningBranch", "RuntimeState",
    "FaultEvent", "save_snapshot", "load_snapshot", "restore_snapshot",
    "branch_awakening", "handle_fault", "transition_steps",
    "accumulate", "aggregate", "amplify", "cartesianize", "combine", "compute",
    "compound", "convolve", "couple", "cross_multiply", "expand", "exponentiate",
    "factor", "fuse", "multiply", "pair", "product", "scale",
    "Candy", "CandyLine", "GiftPlan", "GreetingEdge", "allocate_equal",
    "allocate_weighted", "build_candy_basket", "build_greeting_graph",
    "combination_count", "percent_of", "plan_gift",
    "compose", "concat", "concat_text", "merge_mappings", "pipe",
    "Interpreter", "LexError", "ParseError", "ReaperError", "ReaperRuntimeError",
    "Node", "ParseReport", "parse", "parse_recovering",
    "OverrideAuthority", "ReaperSystemFunctions", "SystemFunctionError", "WorkerBudgetExceeded",
    "decompose_sequence", "distribute_weighted", "divide_fraction",
    "euclidean_divmod", "factor_pairs", "recombine", "run", "split_evenly",
    "TOKEN_CATALOG_SIZE", "token_catalog", "token_info", "token_is_reserved",
    "CanonicalIR", "IRVerificationError", "SourceMapEntry", "lower_to_ir", "BytecodeProgram",
    "SourceSpan", "Span", "LineIndex", "format_source_diagnostic",
    "SemanticIR", "SemanticIRVerificationError", "IRNode", "IRVar", "IRLiteral",
    "IRIntrinsic", "IRList", "IRIndex", "IRCall", "NodeOrigin", "FunctionSignature",
    "IRDiagnostic", "IRTypeChecker", "IRTypeCheckResult", "lower_semantic_ir",
    "typecheck_ir", "verify_semantic_ir", "SemanticAnalysisResult",
    "analyze_expression_source",
    "TargetABI", "FunctionEffects", "MemoryRegion", "Resource", "OwnershipEvent",
    "ResourceBudget", "SemanticObligationContract", "SemanticObligationError",
    "SemanticObligationAnalysis", "analyze_semantic_obligations", "verify_semantic_obligations",
    "BUILTIN_EFFECTS", "SUPPORTED_EFFECTS", "effects_for_builtin",
    "validate_effect_set", "SemanticStageResult", "UnifiedSemanticResult",
    "analyze_source_semantics",
    "VirtualMachine", "assemble_bytecode", "ModuleCycleError", "ModuleError",
    "VHSIRDiagnostic", "VHSIRExecutionError", "VHSIRExecutionResult",
    "VHSIRVerificationReport", "verify_vhs_ir_module", "execute_vhs_ir_module",
    "ModuleLoader", "MemoryManager", "HeapLimitError", "RegionError",
    "NekoArtifact", "NekoError", "compose_file_extension", "compose_files", "extension_pair",
    "NekoContainerError", "NekoContainerInfo", "NekoStreamInfo",
    "neko_extension_from_path", "neko_inspect_file", "neko_pack_files",
    "neko_resolve_extension", "neko_unpack_file", "neko_verify_file",
    "CompositionArtifact", "EssenceRule", "SourceExtensionError",
    "assign_two_letter_by_essence", "compose_extension_codes",
    "get_composition_extension", "get_extension_pairs", "get_two_letter_ext",
    "infer_two_letter_by_essence", "merge_reaper_sources",
    "sum_two_exts_into_four", "tag_reaper_source_file",
    "ResourceManager", "ResourceHandle", "CAbiLibrary", "NativeFunction",
    "PytylikiBridge", "FfiError", "RuntimeDebugger", "DebugSnapshot",
    "DebuggerStopped", "EmbeddedTarget", "embedded_targets", "embedded_profile",
    "embedded_toolchain", "embedded_inspect", "embedded_build_plan", "SyntaxProfile",
    "SyntaxProfileError", "available_syntax_profiles", "get_syntax_profile",
    "register_syntax_profile", "resolve_syntax_profile",
    "QbakaEngine", "QbakaError", "QbakaProposal", "ensure_installed_profiles",
    "CLifeError", "CLifeSnapshot", "FaultType", "AwakeningBranch",
    "FaultEvent", "RuntimeState", "save_snapshot", "load_snapshot",
    "restore_snapshot", "branch_awakening", "handle_fault", "transition_steps",
    "__version__",
    "CompileSessionResult",
    "compile_session",
]


_VM_EXPORTS = {
    "BytecodeProgram": "BytecodeProgram",
    "VirtualMachine": "VirtualMachine",
    "assemble_bytecode": "assemble",
}


_GIFT_PLANNER_EXPORTS = {
    "Candy", "CandyLine", "GiftPlan", "GreetingEdge", "allocate_equal",
    "allocate_weighted", "build_candy_basket", "build_greeting_graph",
    "combination_count", "percent_of", "plan_gift",
}


def __getattr__(name: str):
    if name in _GIFT_PLANNER_EXPORTS:
        from . import gift_planner
        return getattr(gift_planner, name)
    if name in _VM_EXPORTS:
        from . import vm
        return getattr(vm, _VM_EXPORTS[name])
    raise AttributeError(f"module {__name__!r} has no attribute {name!r}")
