from __future__ import annotations

import unittest

from reaper.semantic_obligations import (
    ResourceBudget,
    SemanticObligationContract,
    TargetABI,
)
from reaper.semantic_pipeline import analyze_source_semantics


class UnifiedSemanticPipelineTests(unittest.TestCase):
    def test_source_passes_type_effect_and_supported_ownership_stages(self):
        result = analyze_source_semantics(
            """
            craft announce(message: Text) -> Nothing effects(console) {
                say(message)
            }
            craft run() -> Nothing effects(console) {
                announce("ready")
            }
            """,
            "pipeline.rpr",
        )

        self.assertTrue(result.ok, result.as_dict())
        self.assertFalse(result.target_obligations_verified)
        stages = {stage.name: stage for stage in result.stages}
        self.assertEqual(stages["type-solve"].status, "passed")
        self.assertEqual(stages["effect-row"].status, "passed")
        self.assertEqual(stages["source-ownership"].status, "passed")
        self.assertEqual(stages["cap-affine"].status, "partial")
        self.assertEqual(stages["source-to-target-effect-map"].status, "not_implemented")
        self.assertEqual(stages["proof-ir"].status, "not_implemented")
        self.assertEqual(stages["target-obligations"].status, "not_requested")
        self.assertEqual(stages["runtime-capability-authority"].status, "not_evaluated")

    def test_missing_effect_is_reported_by_the_shared_entry_point(self):
        result = analyze_source_semantics(
            """
            craft announce() -> Nothing effects() {
                say("ready")
            }
            """,
        )

        self.assertFalse(result.ok)
        effect_stage = next(
            stage for stage in result.stages if stage.name == "effect-row"
        )
        self.assertEqual(effect_stage.status, "failed")
        self.assertIn("RPR-EFF0002", effect_stage.diagnostic_codes)

    def test_linear_resource_copy_is_reported_by_the_shared_entry_point(self):
        result = analyze_source_semantics(
            """
            make handle := file_open("state.json")
            make duplicate := handle
            """,
        )

        self.assertFalse(result.ok)
        ownership_stage = next(
            stage for stage in result.stages if stage.name == "source-ownership"
        )
        self.assertEqual(ownership_stage.status, "failed")
        self.assertIn("RPR-O0002", ownership_stage.diagnostic_codes)

    def test_target_contract_is_verified_only_when_explicitly_supplied(self):
        contract = SemanticObligationContract(
            target=TargetABI("x86_64-unknown-linux-gnu", 8, 8, "dabi64"),
            budget=ResourceBudget(1, 0, 0, 0),
        )
        result = analyze_source_semantics("emit 1", target_contract=contract)

        self.assertTrue(result.ok, result.as_dict())
        self.assertTrue(result.target_obligations_verified)
        self.assertEqual(
            next(stage for stage in result.stages if stage.name == "target-obligations").status,
            "passed",
        )
        self.assertEqual(
            result.as_dict()["target_obligations"]["status"],
            "verified",
        )

    def test_invalid_target_effect_is_not_reported_as_verified(self):
        contract = SemanticObligationContract(
            target=TargetABI("x86_64-unknown-linux-gnu", 8, 8, "dabi64"),
            granted_effects=("filesystem.read",),
            budget=ResourceBudget(1, 0, 0, 0),
        )
        result = analyze_source_semantics("emit 1", target_contract=contract)

        self.assertFalse(result.ok)
        self.assertFalse(result.target_qualified)
        self.assertEqual(
            next(stage for stage in result.stages if stage.name == "target-obligations").status,
            "failed",
        )
        self.assertEqual(
            result.as_dict()["target_obligations"]["error"]["code"],
            "RPR-SEM-0003",
        )

    def test_runtime_authorization_is_never_claimed_by_static_analysis(self):
        result = analyze_source_semantics("emit 1")
        payload = result.as_dict()

        self.assertEqual(
            payload["runtime_capability_authority"]["status"],
            "not_evaluated",
        )


if __name__ == "__main__":
    unittest.main()
