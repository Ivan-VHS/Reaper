"""Unified orchestration for Reaper's versioned source and target semantics.

The default profile delegates to the existing Platform v2 compiler pipeline,
including its typed-AST v2 producer. The v1 source checker remains available as
an explicit compatibility profile. Neither profile turns static requirements
into runtime capability grants.
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import Iterable, Literal

from .errors import ReaperError
from .semantic_obligations import (
    SemanticAnalysis as TargetSemanticAnalysis,
    SemanticObligationContract,
    SemanticObligationError,
    analyze_semantic_obligations,
)
from .typecheck import TypeCheckResult, check_source
from .platform_v2.core import CoreCompilation, compile_source

SemanticProfile = Literal["platform-v2", "source-v1"]
StageStatus = Literal[
    "passed", "failed", "partial", "not_requested", "not_evaluated", "not_implemented"
]


@dataclass(frozen=True, slots=True)
class SemanticStageResult:
    """Evidence from one bounded stage of the unified semantic pipeline."""

    name: str
    status: StageStatus
    scope: str
    diagnostic_codes: tuple[str, ...] = ()
    detail: str = ""

    def as_dict(self) -> dict[str, object]:
        return {
            "name": self.name,
            "status": self.status,
            "scope": self.scope,
            "diagnostic_codes": list(self.diagnostic_codes),
            "detail": self.detail,
        }


@dataclass(frozen=True, slots=True)
class UnifiedSemanticResult:
    """Unified report over a versioned source profile and optional target contract."""

    profile: SemanticProfile
    source_id: str
    source: TypeCheckResult | None
    compilation: CoreCompilation | None
    target_analysis: TargetSemanticAnalysis | None
    target_error: SemanticObligationError | None
    stages: tuple[SemanticStageResult, ...]

    @property
    def filename(self) -> str:
        return self.source_id

    @property
    def source_ok(self) -> bool:
        if self.compilation is not None:
            return self.compilation.ok
        return self.source is not None and self.source.ok

    @property
    def ok(self) -> bool:
        """True when source compilation and every requested static check passed."""
        return self.source_ok and self.target_error is None

    @property
    def target_obligations_verified(self) -> bool:
        """True only when an explicitly supplied target contract passed."""
        return self.target_analysis is not None and self.target_error is None

    def as_dict(self) -> dict[str, object]:
        if self.target_error is not None:
            target_obligations: dict[str, object] = {
                "status": "rejected",
                "error": {
                    "code": self.target_error.code,
                    "path": self.target_error.path,
                    "message": str(self.target_error),
                },
            }
        elif self.target_analysis is not None:
            target_obligations = {
                "status": "verified",
                "inferred_effects": [
                    {"function_id": function_id, "effects": list(effects)}
                    for function_id, effects in self.target_analysis.inferred_effects
                ],
                "required_effects": list(self.target_analysis.required_effects),
            }
        else:
            target_obligations = {"status": "not_requested"}

        payload: dict[str, object] = {
            "schema": "reaper.unified-semantic-report/v1",
            "profile": self.profile,
            "file": self.filename,
            "ok": self.ok,
            "target_obligations_verified": self.target_obligations_verified,
            "stages": [stage.as_dict() for stage in self.stages],
            "diagnostics": self._diagnostics(),
            "target_obligations": target_obligations,
            "runtime_capability_authority": {
                "status": "not_evaluated",
                "detail": (
                    "Runtime capabilities are authenticated and checked by the host "
                    "at the actual operation boundary; source declarations are not grants."
                ),
            },
        }
        if self.source is not None:
            payload["typecheck"] = self.source.as_dict()
            payload["function_effects"] = [
                summary.as_dict() for summary in self.source.function_effects
            ]
        if self.compilation is not None:
            payload["source_digest"] = self.compilation.source_digest
            payload["syntax_version"] = self.compilation.syntax_version
            payload["platform_v2_effects"] = (
                None if self.compilation.effects is None
                else self.compilation.effects.as_dict()
            )
            payload["typed_ast"] = self.compilation.typed_ast
            if self.source is None:
                payload["function_effects"] = []
        return payload

    def _diagnostics(self) -> list[dict[str, object]]:
        if self.compilation is not None:
            return [dict(item) for item in self.compilation.diagnostics]
        if self.source is not None:
            return [item.as_dict() for item in self.source.diagnostics]
        return []


def _codes(
    diagnostics: Iterable[dict[str, object]],
    prefix: str,
) -> tuple[str, ...]:
    return tuple(sorted({
        code
        for item in diagnostics
        if item.get("severity", "error") == "error"
        for code in (item.get("code"),)
        if isinstance(code, str) and code.startswith(prefix)
    }))


def _target_stage(
    target_contract: SemanticObligationContract | None,
    target_analysis: TargetSemanticAnalysis | None,
    target_error: SemanticObligationError | None,
) -> SemanticStageResult:
    scope = "target ABI, fine-grained effects, regions, ownership trace and budgets"
    if target_contract is None:
        return SemanticStageResult(
            "target-obligations",
            "not_requested",
            scope,
            detail="Supply an explicit versioned target contract to run this validator.",
        )
    if target_error is None and target_analysis is not None:
        return SemanticStageResult(
            "target-obligations",
            "passed",
            scope,
            detail="The supplied target contract passed the deterministic v1 validator.",
        )
    return SemanticStageResult(
        "target-obligations",
        "failed",
        scope,
        diagnostic_codes=(() if target_error is None else (target_error.code,)),
        detail=(
            "Target verification did not produce a successful result."
            if target_error is None
            else f"{target_error.path}: {target_error}"
        ),
    )


def analyze_source_semantics(
    source_text: str,
    filename: str = "<memory>",
    *,
    profile: SemanticProfile = "platform-v2",
    allowed_effects: Iterable[str] | None = None,
    target_contract: SemanticObligationContract | None = None,
) -> UnifiedSemanticResult:
    """Run the existing compiler pipeline and optional target admission checks.

    The platform-v2 profile delegates to reaper.platform_v2.core.compile_source
    so parsing, type checking, effect analysis, binding resolution and typed-AST
    v2 validation stay on the existing compiler entry point.

    The source-v1 profile remains an explicit compatibility route using the
    coarse console/filesystem/native effect vocabulary.
    """
    if not isinstance(source_text, str):
        raise TypeError("source_text must be text")
    if not isinstance(filename, str) or not filename:
        raise ValueError("filename must be non-empty text")
    if profile not in {"platform-v2", "source-v1"}:
        raise ValueError("profile must be 'platform-v2' or 'source-v1'")
    if profile == "source-v1" and allowed_effects is not None:
        raise ValueError(
            "allowed_effects is available only for the platform-v2 profile"
        )
    if target_contract is not None and not isinstance(
        target_contract, SemanticObligationContract
    ):
        raise TypeError("target_contract must be a SemanticObligationContract")

    source_result: TypeCheckResult | None = None
    compilation: CoreCompilation | None = None
    if profile == "platform-v2":
        compilation = compile_source(
            source_text,
            filename,
            allowed_effects=allowed_effects,
        )
        source_result = compilation.type_result
        source_diagnostics = [dict(item) for item in compilation.diagnostics]
    else:
        try:
            source_result = check_source(source_text, filename)
            source_diagnostics = [item.as_dict() for item in source_result.diagnostics]
        except ReaperError as error:
            source_diagnostics = [{
                "code": "RPR-SYN-0001",
                "message": str(error),
                "severity": "error",
                "stage": "syntax",
            }]

    type_codes = _codes(source_diagnostics, "RPR-T")
    effect_codes = _codes(source_diagnostics, "RPR-EFF")
    ownership_codes = _codes(source_diagnostics, "RPR-O")
    typed_ast_codes = tuple(sorted({
        code
        for item in source_diagnostics
        for code in (item.get("code"),)
        if isinstance(code, str)
        and code.startswith("RPR-V2-")
        and item.get("severity", "error") == "error"
    }))
    syntax_failed = any(item.get("stage") == "syntax" for item in source_diagnostics)
    type_status: StageStatus = (
        "not_evaluated" if source_result is None and not type_codes
        else ("failed" if type_codes else "passed")
    )
    ownership_status: StageStatus = (
        "not_evaluated" if source_result is None
        else ("failed" if ownership_codes else "passed")
    )
    cap_affine_status: StageStatus = (
        "not_evaluated" if source_result is None
        else ("failed" if ownership_codes else "partial")
    )
    if profile == "source-v1":
        typed_ast_status: StageStatus = "not_requested"
    elif compilation is None or compilation.typed_ast is None:
        typed_ast_status = "not_evaluated" if syntax_failed else "failed"
    else:
        typed_ast_status = "failed" if typed_ast_codes else "passed"

    target_analysis: TargetSemanticAnalysis | None = None
    target_error: SemanticObligationError | None = None
    if target_contract is not None:
        try:
            target_analysis = analyze_semantic_obligations(target_contract)
        except SemanticObligationError as error:
            target_error = error

    stages = (
        SemanticStageResult(
            "source-parse",
            "failed" if syntax_failed else "passed",
            "shared Reaper lexer and parser",
            _codes(source_diagnostics, "RPR-SYN"),
            (
                "The Platform v2 parser rejected this source unit."
                if syntax_failed
                else "The selected source profile parsed without a syntax error."
            ),
        ),
        SemanticStageResult(
            "type-solve",
            type_status,
            "existing Reaper conservative typechecker under the selected effect profile",
            type_codes,
            "Unknown host/import values may remain Any; full language-wide type soundness is not claimed.",
        ),
        SemanticStageResult(
            "effect-row",
            "not_evaluated" if syntax_failed or (
                profile == "platform-v2"
                and compilation is not None
                and compilation.effects is None
            ) else ("failed" if effect_codes else "passed"),
            (
                "platform-v2 effect rows: io, mmio, irq, dma, alloc, panic and related effects"
                if profile == "platform-v2"
                else "source-v1 coarse effects: console, filesystem, native and related effects"
            ),
            effect_codes,
            "Transitive known-call and builtin requirements; declarations are not runtime capability grants.",
        ),
        SemanticStageResult(
            "source-ownership",
            ownership_status,
            "known File, Library, Bridge and Region resource operations",
            ownership_codes,
            "Current linear-owner checker subset; not a general affine capability or CFG borrow proof.",
        ),
        SemanticStageResult(
            "cap-affine",
            cap_affine_status,
            "implemented source resource checks and explicit target ownership traces",
            ownership_codes,
            "Known resource transitions are checked; general affine capabilities and path-sensitive CFG borrow proofs remain unimplemented.",
        ),
        SemanticStageResult(
            "typed-ast-v2",
            typed_ast_status,
            "reaper.typed-ast.v2 node IDs, bindings, recursive types, effects and UTF-8 byte spans",
            typed_ast_codes,
            "Produced and structurally checked by the existing Platform v2 compiler pipeline.",
        ),
        SemanticStageResult(
            "selfhost-effect-contract",
            "not_implemented",
            "selfhost/effects.rpr function effect and host capability manifest validation",
            detail="The Reaper-native descriptor validator is not yet invoked by the Python Platform v2 orchestration facade.",
        ),
        SemanticStageResult(
            "source-to-target-effect-map",
            "not_implemented",
            "source profile effects to fine-grained target admission effects",
            detail="No implicit coarse-to-fine mapping is attempted; a versioned operation-aware adapter is required.",
        ),
        SemanticStageResult(
            "proof-ir",
            "not_implemented",
            "machine-checkable evidence bound to canonical typed IR, source maps, verifier and target profile",
            detail="Current validators emit structured reports, not a canonical proof-carrying IR artifact.",
        ),
        _target_stage(target_contract, target_analysis, target_error),
        SemanticStageResult(
            "runtime-capability-authority",
            "not_evaluated",
            "actual host operation boundary",
            detail="The host must independently authenticate, scope, expire, and revoke capabilities when operations are invoked.",
        ),
    )

    return UnifiedSemanticResult(
        profile=profile,
        source_id=filename,
        source=source_result,
        compilation=compilation,
        target_analysis=target_analysis,
        target_error=target_error,
        stages=stages,
    )
