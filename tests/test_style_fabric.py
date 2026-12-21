from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper.style_fabric import (
    StyleFabricError,
    analyze_style_source,
    available_styles,
    get_style,
    validate_style_selection,
)


class StyleCatalogueTests(unittest.TestCase):
    def test_manifest_registers_eleven_styles_and_common_flow_ir(self) -> None:
        styles = available_styles()
        self.assertEqual(len(styles), 11)
        self.assertEqual(len({item.style_id for item in styles}), 11)
        self.assertEqual(get_style("morph").style_id, "MORPH")
        self.assertTrue(all(item.ir_target.startswith("FlowIR.") for item in styles))

    def test_manifest_contract_is_versioned_and_bounded(self) -> None:
        path = Path(__file__).parents[1] / "reaper" / "style_fabric.v1.json"
        payload = json.loads(path.read_text(encoding="utf-8"))
        self.assertEqual(payload["schema"], "reaper.style-fabric.v1")
        self.assertEqual(payload["default_style"], "RAIL")
        self.assertEqual(payload["compiler_contract"]["canonical_ir"], "FlowIR")
        self.assertEqual(payload["limits"]["max_enabled_styles"], 11)


class StyleSelectionTests(unittest.TestCase):
    def test_selection_preserves_order_and_validates_default(self) -> None:
        selected = validate_style_selection(["MORPH", "RAIL", "PULSE"], "RAIL")
        self.assertEqual(selected.enabled, ("MORPH", "RAIL", "PULSE"))
        self.assertEqual(selected.default_style, "RAIL")

    def test_selection_rejects_duplicate_unknown_and_missing_default(self) -> None:
        with self.assertRaisesRegex(StyleFabricError, "RPR-E0302"):
            validate_style_selection(["RAIL", "RAIL"], "RAIL")
        with self.assertRaisesRegex(StyleFabricError, "RPR-E0301"):
            validate_style_selection(["MORPH", "UNKNOWN"], "MORPH")
        with self.assertRaisesRegex(StyleFabricError, "RPR-E0304"):
            validate_style_selection(["MORPH"], "RAIL")

    def test_selection_rejects_empty_and_string_inputs(self) -> None:
        with self.assertRaisesRegex(StyleFabricError, "RPR-E0303"):
            validate_style_selection([])
        with self.assertRaises(TypeError):
            validate_style_selection("MORPH", "MORPH")


class StyleScopeTests(unittest.TestCase):
    def test_nested_regions_are_bounded_and_source_mapped(self) -> None:
        source = (
            "styles enable [MORPH, RAIL, THEATRE]\n"
            "style default THEATRE\n"
            "using THEATRE:\n"
            "    scene Battle:\n"
            "        using MORPH:\n"
            "            armor! player\n"
            "        using RAIL:\n"
            "            enemies :: filter(alive) :: update\n"
            "    finish()\n"
        )
        plan = analyze_style_source(source, "battle.rpr")
        self.assertEqual(plan.selection.default_style, "THEATRE")
        self.assertEqual(
            [(item.style_id, item.parent_style) for item in plan.regions],
            [("THEATRE", None), ("MORPH", "THEATRE"), ("RAIL", "THEATRE")],
        )
        self.assertEqual(plan.regions[1].start_line, 5)
        self.assertGreaterEqual(plan.regions[0].end_line, plan.regions[2].end_line)

    def test_rail_adapter_lowers_legacy_flow_source_to_verified_canonical_ir(self) -> None:
        from reaper.ir import CanonicalIR
        from reaper.style_fabric import lower_style_source

        module = lower_style_source("emit 40 + 2\n", "sample.rpr")
        self.assertIsInstance(module, CanonicalIR)
        self.assertTrue(module.code)
        self.assertEqual(module.source_name, "sample.rpr")

    def test_rail_adapter_lowers_an_explicit_rail_region(self) -> None:
        from reaper.ir import CanonicalIR
        from reaper.style_fabric import lower_style_source

        source = (
            "styles enable [RAIL]\n"
            "style default RAIL\n"
            "using RAIL:\n"
            "    emit 40 + 2\n"
        )
        self.assertIsInstance(lower_style_source(source, "rail.rpr"), CanonicalIR)
        module = lower_style_source(source, "rail.rpr")
        self.assertEqual(module.code[0].token.line, 4)

    def test_unimplemented_style_adapter_is_rejected_before_lowering(self) -> None:
        from reaper.style_fabric import lower_style_source

        source = (
            "styles enable [MORPH]\n"
            "style default MORPH\n"
            "using MORPH:\n"
            "    armor! player\n"
        )
        with self.assertRaisesRegex(StyleFabricError, "RPR-E0311"):
            lower_style_source(source, "morph.rpr")

    def test_legacy_source_defaults_to_rail_without_rewriting_source(self) -> None:
        source = "make answer := 40 + 2\nemit answer\n"
        plan = analyze_style_source(source, "legacy.rpr")
        self.assertEqual(plan.selection.enabled, ("RAIL",))
        self.assertEqual(plan.regions, ())

    def test_disabled_and_unknown_style_regions_fail(self) -> None:
        with self.assertRaisesRegex(StyleFabricError, "RPR-E0305"):
            analyze_style_source("styles enable [RAIL]\nusing MORPH:\n    body\n")
        with self.assertRaisesRegex(StyleFabricError, "RPR-E0301"):
            analyze_style_source("styles enable [RAIL]\nusing UNKNOWN:\n    body\n")

    def test_default_must_be_enabled_and_declarations_unique(self) -> None:
        with self.assertRaisesRegex(StyleFabricError, "RPR-E0304"):
            analyze_style_source("styles enable [MORPH]\nstyle default RAIL\n")
        with self.assertRaisesRegex(StyleFabricError, "RPR-E0306"):
            analyze_style_source("styles enable [MORPH]\nstyles enable [RAIL]\n")

    def test_empty_and_too_many_regions_fail(self) -> None:
        with self.assertRaisesRegex(StyleFabricError, "RPR-E0307"):
            analyze_style_source("styles enable [MORPH]\nusing MORPH:\n")
        with self.assertRaisesRegex(StyleFabricError, "RPR-E0308"):
            source = "styles enable [RAIL]\n" + "".join(
                f"using RAIL:\n    body_{index}\n" for index in range(257)
            )
            analyze_style_source(source)


if __name__ == "__main__":
    unittest.main()
