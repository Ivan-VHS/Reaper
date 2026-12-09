from __future__ import annotations

import json
import unittest

from reaper.language_functions import (
    LANGUAGE_FUNCTIONS_SCHEMA,
    LanguageFunctionAnalysisError,
    analyze_language_functions,
    analyze_language_functions_source,
    compare_language_functions,
)
from reaper.semantic_ir import FunctionSignature


class LanguageFunctionTests(unittest.TestCase):
    def test_source_facade_returns_all_seven_versioned_profiles(self) -> None:
        analysis = analyze_language_functions_source(
            "emit total :: clamp(2)",
            "profile.rpr",
            variables={"total": "Int"},
            functions={"clamp": FunctionSignature(("Int", "Int"), "Int")},
        )

        self.assertTrue(analysis.ok, analysis.type_check.diagnostics)
        self.assertEqual(analysis.report.schema, LANGUAGE_FUNCTIONS_SCHEMA)
        self.assertEqual(
            [item.id for item in analysis.report.profiles],
            [
                "mechanics",
                "muhanica",
                "functionalator",
                "aplyukator",
                "delocator",
                "conversioner",
                "barrage",
            ],
        )
        self.assertEqual(
            analysis.report.profile("functionalator").metric("piped_call_count"),
            1,
        )
        self.assertEqual(
            analysis.report.profile("conversioner").metric("pipe_lowering_count"),
            1,
        )

    def test_profiles_measure_operators_calls_and_source_anchors(self) -> None:
        analysis = analyze_language_functions_source(
            "emit [total + 1, total :: clamp(2)]",
            "mixed.rpr",
            variables={"total": "Int"},
            functions={"clamp": FunctionSignature(("Int", "Int"), "Int")},
        )
        self.assertTrue(analysis.ok, analysis.type_check.diagnostics)

        mechanics = analysis.report.profile("mechanics")
        functionalator = analysis.report.profile("functionalator")
        aplyukator = analysis.report.profile("aplyukator")
        conversioner = analysis.report.profile("conversioner")

        self.assertGreater(mechanics.metric("max_depth"), 1)
        self.assertEqual(functionalator.metric("intrinsic_call_count"), 1)
        self.assertEqual(functionalator.metric("named_call_count"), 1)
        self.assertEqual(functionalator.metric("piped_call_count"), 1)
        self.assertEqual(aplyukator.metric("anchor_count"), analysis.report.node_count)
        self.assertEqual(
            aplyukator.metric("typed_node_count"),
            analysis.report.node_count,
        )
        self.assertEqual(conversioner.metric("operator_lowering_count"), 1)
        self.assertEqual(conversioner.metric("pipe_lowering_count"), 1)

        anchor = aplyukator.observations[0]
        self.assertEqual(anchor.span.source_id, "mixed.rpr")
        self.assertGreaterEqual(anchor.span.byte_end, anchor.span.byte_start)

    def test_muhanica_is_explicitly_a_structural_heuristic(self) -> None:
        report = analyze_language_functions_source(
            "emit [1, [2, 3], 4]",
            "zigzag.rpr",
        ).report
        profile = report.profile("muhanica")

        self.assertTrue(profile.metric("heuristic_only"))
        self.assertGreaterEqual(profile.metric("depth_turns"), 0)
        self.assertGreaterEqual(profile.metric("node_kind_switches"), 0)
        self.assertIn("AST", profile.focus)

    def test_delocation_ignores_source_filename_and_coordinates(self) -> None:
        left = analyze_language_functions_source(
            "emit value + 1",
            "left.rpr",
            variables={"value": "Int"},
        ).report
        right = analyze_language_functions_source(
            "# leading comment\nemit value + 1",
            "right.rpr",
            variables={"value": "Int"},
        ).report

        difference = compare_language_functions(left, right)
        self.assertTrue(difference.same_normalized_structure)
        delocator = next(item for item in difference.categories if item.id == "delocator")
        self.assertTrue(delocator.same)
        self.assertEqual(left.normalized_fingerprint, right.normalized_fingerprint)

    def test_difference_finds_pipeline_conversion_and_call_shape_changes(self) -> None:
        signatures = {"clamp": FunctionSignature(("Int", "Int"), "Int")}
        left = analyze_language_functions_source(
            "emit value :: clamp(2)",
            "left.rpr",
            variables={"value": "Int"},
            functions=signatures,
        ).report
        right = analyze_language_functions_source(
            "emit clamp(value, 2)",
            "right.rpr",
            variables={"value": "Int"},
            functions=signatures,
        ).report

        difference = compare_language_functions(left, right)
        self.assertFalse(difference.same_normalized_structure)

        by_id = {item.id: item for item in difference.categories}
        self.assertFalse(by_id["delocator"].same)
        self.assertFalse(by_id["functionalator"].same)
        self.assertIn("named:clamp/1/pipe=1", by_id["functionalator"].removed)
        self.assertIn("named:clamp/2/pipe=0", by_id["functionalator"].added)
        self.assertEqual(
            by_id["conversioner"].metrics["pipe_lowering_count"]["delta"],
            -1,
        )

    def test_invalid_type_still_returns_profile_and_diagnostic(self) -> None:
        analysis = analyze_language_functions_source('emit "text" * 2', "bad.rpr")

        self.assertFalse(analysis.ok)
        self.assertEqual(len(analysis.type_check.diagnostics), 1)
        self.assertEqual(analysis.type_check.diagnostics[0].code, "RPR-I0002")
        self.assertGreater(analysis.report.node_count, 0)

    def test_barrage_is_bounded_and_reports_truncation(self) -> None:
        source = "emit [" + ", ".join(str(index) for index in range(180)) + "]"
        report = analyze_language_functions_source(source, "many.rpr").report
        barrage = report.profile("barrage")

        self.assertLessEqual(len(barrage.observations), 128)
        self.assertTrue(barrage.metric("evidence_truncated"))
        self.assertGreater(barrage.metric("evidence_count"), 128)

    def test_reports_are_json_serializable(self) -> None:
        report = analyze_language_functions_source("emit 1 + 2", "json.rpr").report
        payload = report.as_dict()

        self.assertEqual(payload["schema"], LANGUAGE_FUNCTIONS_SCHEMA)
        self.assertEqual(len(payload["profiles"]), 7)
        self.assertEqual(json.loads(json.dumps(payload))["source_name"], "json.rpr")

    def test_analysis_rejects_non_semantic_ir_input(self) -> None:
        with self.assertRaises(TypeError):
            analyze_language_functions(None)  # type: ignore[arg-type]


if __name__ == "__main__":
    unittest.main()
