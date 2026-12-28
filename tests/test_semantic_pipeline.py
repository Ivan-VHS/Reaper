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
            profile="source-v1",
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

    def test_default_profile_uses_platform_v2_typed_ast_pipeline(self):
        result = analyze_source_semantics(
            """
            craft leaf() effects(io) {
                emit "leaf"
            }
            craft root() effects(io) {
                leaf()
            }
            root()
            """,
            "platform-v2.rpr",
            allowed_effects={"io", "alloc", "panic"},
        )

        self.assertTrue(result.ok, result.as_dict())
        self.assertEqual(result.profile, "platform-v2")
        self.assertEqual(result.compilation.typed_ast["schema"], "reaper.typed-ast.v2")
        self.assertTrue(result.as_dict()["typecheck"]["ok"])
        self.assertEqual(len(result.as_dict()["source_digest"]), 64)
        self.assertEqual(
            result.compilation.effects.function_effects["root"],
            frozenset({"io"}),
        )
        stages = {stage.name: stage for stage in result.stages}
        self.assertEqual(stages["source-parse"].status, "passed")
        self.assertEqual(stages["type-solve"].status, "passed")
        self.assertEqual(stages["effect-row"].status, "passed")
        self.assertEqual(stages["typed-ast-v2"].status, "passed")
        self.assertEqual(stages["selfhost-effect-contract"].status, "not_implemented")
        self.assertEqual(stages["source-to-target-effect-map"].status, "not_implemented")
        self.assertEqual(stages["proof-ir"].status, "not_implemented")

    def test_platform_v2_parse_failure_does_not_claim_typed_ast_passed(self):
        result = analyze_source_semantics("craft (", "broken.rpr")

        self.assertFalse(result.ok)
        stages = {stage.name: stage for stage in result.stages}
        self.assertEqual(stages["source-parse"].status, "failed")
        self.assertEqual(stages["typed-ast-v2"].status, "not_evaluated")

    def test_machine_contract_keeps_effect_domains_separate(self):
        import json
        from pathlib import Path

        contract_path = (
            Path(__file__).resolve().parents[1]
            / "language"
            / "unified_semantic_contract.v1.json"
        )
        contract = json.loads(contract_path.read_text(encoding="utf-8"))

        self.assertEqual(
            contract["schema"],
            "reaper.unified-semantic-contract/v1",
        )
        self.assertEqual(
            contract["mappings"]["conversion_policy"],
            "no-implicit-or-lossy-conversion",
        )
        self.assertEqual(
            contract["pipeline_stages"]["proof-ir"],
            "not_implemented",
        )

    def test_source_v1_is_available_only_as_an_explicit_compatibility_profile(self):
        result = analyze_source_semantics(
            """
            craft report() -> Nothing effects(console) {
                say("ready")
            }
            """,
            profile="source-v1",
        )

        self.assertTrue(result.ok, result.as_dict())
        self.assertEqual(result.profile, "source-v1")
        self.assertEqual(
            result.as_dict()["function_effects"][0]["inferred_effects"],
            ["console"],
        )
        with self.assertRaises(ValueError):
            analyze_source_semantics("emit 1", profile="source-v1", allowed_effects={"console"})

    def test_source_v1_parse_error_is_returned_as_a_pipeline_diagnostic(self):
        result = analyze_source_semantics("craft (", "legacy-broken.rpr", profile="source-v1")

        self.assertFalse(result.ok)
        self.assertEqual(result.filename, "legacy-broken.rpr")
        stages = {stage.name: stage for stage in result.stages}
        self.assertEqual(stages["source-parse"].status, "failed")
        self.assertEqual(stages["type-solve"].status, "not_evaluated")
        self.assertEqual(stages["effect-row"].status, "not_evaluated")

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
        self.assertFalse(result.target_obligations_verified)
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
