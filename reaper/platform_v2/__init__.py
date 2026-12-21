"""Reaper Language Platform v2: versioned syntax, semantics and execution contracts."""

from .core import CoreCompilation, compile_source
from .effects import EffectReport, analyze_effects
from .environment import Workspace, WorkspaceConfig
from .runtime import ExecutionResult, RuntimePolicy, RuntimePolicyError, RuntimeSession
from .types import TypeParseError, TypeRef, TypeSystem, parse_type
from .typed_ast import TypedAstResult, build_typed_ast, validate_typed_ast

__all__ = [
    "CoreCompilation", "ExecutionResult", "EffectReport", "RuntimePolicy",
    "RuntimeSession", "RuntimePolicyError", "TypeParseError", "TypeRef", "TypeSystem",
    "TypedAstResult", "Workspace", "WorkspaceConfig", "analyze_effects",
    "build_typed_ast", "compile_source", "parse_type", "validate_typed_ast",
]

__version__ = "2.0.0"
