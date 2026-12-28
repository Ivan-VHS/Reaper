"""One entry point for Reaper's current source and target semantic checks.

The facade composes existing validators. It does not claim that the current
source checker is a complete type system, that source ownership is a general
affine capability checker, or that static declarations grant runtime access.
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import Literal

from .semantic_obligations import (
    SemanticAnalysis as TargetSemanticAnalysis,
    SemanticObligationContract,
    SemanticObligationError,
    analyze_semantic_obligations,
)
from .typecheck import TypeCheckResult, check_source

StageStatus = Literal["passed", "failed", "partial", "not_requested", "not_evaluated", "not_implemented"]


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
    """Combined source analysis and optional target-obligation verification."""

    source: TypeCheckResult
    target_analysis: TargetSemanticAnalysis | None
    target_error: SemanticObligationError | None
    stages: tuple[SemanticStageResult, ...]

    @property
    def ok(self) -> bool:
        """True when every requested static validation completed successfully."""
        return self.source.ok and self.target_error is None

    @property
    def target_obligations_verified(self) -> bool:
        """True only when the supplied target contract passed its own validator."""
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

        return {
            "schema": "reaper.unified-semantic-report/v1",
            "file": self.source.filename,
            "ok": self.ok,
            "target_obligations_verified": self.target_obligations_verified,
            "stages": [stage.as_dict() for stage in self.stages],
            "diagnostics": [
                diagnostic.as_dict() for diagnostic in self.source.diagnostics
            ],
            "function_effects": [
                summary.as_dict() for summary in self.source.function_effects
            ],
            "target_obligations": target_obligations,
            "runtime_capability_authority": {
                "status": "not_evaluated",
                "detail": (
                    "Runtime capabilities are checked by the host at the actual "
                    "operation boundary; source declarations are not grants."
                ),
            },
        }


def _diagnostic_codes(result: TypeCheckResult, prefix: str) -> tuple[str, ...]:
    return tuple(sorted({
        item.code
        for item in result.diagnostics
        if item.severity == "error" and item.code.startswith(prefix)
    }))


def analyze_source_semantics(
    source_text: str,
    filename: str = "<memory>",
    *,
    target_contract: SemanticObligationContract | None = None,
) -> UnifiedSemanticResult:
    """Run type, coarse effect-row and source-ownership checks together.

    When a target contract is supplied, also run the independent target-level
    effect, capability-obligation, ABI, region, ownership-trace and budget
    verifier. No target contract is synthesized from coarse source effects:
    that translation requires an explicit, versioned mapping.
    """
    if not isinstance(source_text, str):
        raise TypeError("source_text must be text")
    if not isinstance(filename, str) or not filename:
        raise ValueError("filename must be non-empty text")
    if target_contract is not None and not isinstance(
        target_contract, SemanticObligationContract
    ):
        raise TypeError("target_contract must be a SemanticObligationContract")

    source_result = check_source(source_text, filename)

    type_codes = _diagnostic_codes(source_result, "RPR-T")
    effect_codes = _diagnostic_codes(source_result, "RPR-EFF")
    ownership_codes = _diagnostic_codes(source_result, "RPR-O")

    target_analysis: TargetSemanticAnalysis | None = None
    target_error: SemanticObligationError | None = None
    if target_contract is not None:
        try:
            target_analysis = analyze_semantic_obligations(target_contract)
        except SemanticObligationError as error:
            target_error = error

    if target_contract is None:
        target_stage = SemanticStageResult(
            "target-obligations",
            "not_requested",
            "target ABI, fine-grained effects, regions, ownership trace and budgets",
            detail="Supply a versioned target contract to run this independent verifier.",
        )
    elif target_error is None:
        target_stage = SemanticStageResult(
            "target-obligations",
            "passed",
            "target ABI, fine-grained effects, regions, ownership trace and budgets",
            detail="The supplied target contract passed the deterministic v1 validator.",
        )
    else:
        target_stage = SemanticStageResult(
            "target-obligations",
            "failed",
            "target ABI, fine-grained effects, regions, ownership trace and budgets",
            diagnostic_codes=(target_error.code,),
            detail=f"{target_error.path}: {target_error}",
        )

    stages = (
        SemanticStageResult(
            "type-solve",
            "failed" if type_codes else "passed",
            "implemented Reaper source type-checker subset",
            type_codes,
            "Conservative inference and declared-type checks; unknown host values may remain Any.",
        ),
        SemanticStageResult(
            "effect-row",
            "failed" if effect_codes else "passed",
            "coarse reaper.semantic-core/v1 source effects",
            effect_codes,
            "Transitive known-call and registered-builtin requirements; not a capability grant.",
        ),
        SemanticStageResult(
            "source-ownership",
            "failed" if ownership_codes else "passed",
            "known File, Library, Bridge and Region resource operations",
            ownership_codes,
            "Current linear-owner checker subset; not general affine capability or CFG proof.",
        ),
        SemanticStageResult(
            "cap-affine",
            "failed" if ownership_codes else "partial",
            "source ownership and supplied target ownership-trace validators",
            ownership_codes,
            "Known resource transitions are checked, but a whole-program affine capability type system and CFG borrow proof are not implemented.",
        ),
        SemanticStageResult(
            "source-to-target-effect-map",
            "not_implemented",
            "coarse source effect rows to fine-grained target effects",
            detail="A versioned, operation-aware mapping is required; no implicit conversion is attempted.",
        ),
        SemanticStageResult(
            "proof-ir",
            "not_implemented",
            "machine-checkable evidence bound to canonical typed IR and source maps",
            detail="Current validators emit structured results, not a canonical proof-carrying IR artifact.",
        ),
        target_stage,
        SemanticStageResult(
            "runtime-capability-authority",
            "not_evaluated",
            "actual host operation boundary",
            detail=(
                "The host must independently authenticate, scope, expire and revoke "
                "capabilities when the operation is invoked."
            ),
        ),
    )

    return UnifiedSemanticResult(
        source=source_result,
        target_analysis=target_analysis,
        target_error=target_error,
        stages=stages,
    )
