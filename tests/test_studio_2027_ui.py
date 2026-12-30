from __future__ import annotations

import unittest

from reaper.ui_theme import contrast_ratio
from reaper.studio_2027_ui import (
    load_studio_2027_manifest,
    studio_2027_host_palette,
    studio_2027_responsive_profile,
)


class ReaperStudio2027VisualTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.manifest = load_studio_2027_manifest()

    def test_manifest_and_visual_contract_are_versioned(self) -> None:
        self.assertEqual(self.manifest["schema"], "reaper.studio-2027-visual-system.v1")
        self.assertEqual(self.manifest["version"], 1)
        self.assertEqual(self.manifest["product"], "Reaper Studio 2027")
        self.assertEqual(self.manifest["aspect_ratio"], [16, 9])

    def test_palette_has_unique_complete_hex_tokens(self) -> None:
        tokens = self.manifest["palette"]
        names = [item[0] for item in tokens]
        self.assertEqual(len(tokens), 24)
        self.assertEqual(len(names), len(set(names)))
        for _name, value, description in tokens:
            self.assertRegex(value, r"^#[0-9A-Fa-f]{6}$")
            self.assertTrue(description)

    def test_primary_text_and_action_contrast(self) -> None:
        tokens = {item[0]: item[1] for item in self.manifest["palette"]}
        self.assertGreaterEqual(contrast_ratio(tokens["text_primary"], tokens["surface"]), 7.0)
        self.assertGreaterEqual(contrast_ratio(tokens["text_secondary"], tokens["surface"]), 4.5)
        self.assertGreaterEqual(contrast_ratio(tokens["text_muted"], tokens["surface"]), 4.5)
        self.assertGreaterEqual(contrast_ratio(tokens["accent_text"], tokens["accent"]), 4.5)

    def test_workspace_layout_is_three_zone_and_16_9_ready(self) -> None:
        layout = {item[0]: item for item in self.manifest["layout"]}
        self.assertEqual(len(layout), 8)
        self.assertEqual(layout["project_explorer"][1], "left")
        self.assertEqual(layout["source_editor"][1], "center")
        self.assertEqual(layout["architecture_inspector"][1], "right")
        self.assertEqual(layout["bottom_drawer"][1], "bottom")
        self.assertEqual(layout["status_bar"][1], "bottom")
        self.assertEqual(layout["source_editor"][6], 6)
        self.assertEqual(layout["architecture_inspector"][7], "collapsible")

    def test_responsive_breakpoints_keep_inspector_reachable(self) -> None:
        profiles = {item[0]: item for item in self.manifest["responsive"]}
        self.assertEqual(profiles["narrow"][2], 820)
        self.assertEqual(profiles["medium"][1:3], [821, 1280])
        self.assertEqual(profiles["wide"][1], 1281)
        self.assertIn("drawer", profiles["narrow"][3])
        self.assertIn("collapsible", profiles["medium"][3])
        self.assertEqual(studio_2027_responsive_profile(820), "narrow")
        self.assertEqual(studio_2027_responsive_profile(821), "medium")
        self.assertEqual(studio_2027_responsive_profile(1281), "wide")

    def test_runtime_and_profiler_cards_never_invent_metrics(self) -> None:
        panels = {item[0]: item for item in self.manifest["panels"]}
        self.assertEqual(panels["architecture_inspector"][4], "source_derived")
        self.assertEqual(panels["runtime_state"][4], "idle_without_session")
        self.assertEqual(panels["profiler"][4], "not_measured")
        self.assertEqual(self.manifest["telemetry_default"], "not_measured")

    def test_host_palette_maps_reaper_tokens_without_neon(self) -> None:
        palette = studio_2027_host_palette("mora")
        self.assertEqual(palette["brand"], "#D1B45C")
        self.assertEqual(palette["surface"], "#121719")
        self.assertEqual(palette["surface_inset"], "#0E1214")
        self.assertEqual(palette["syntax_keyword"], "#D7C17A")
        self.assertEqual(studio_2027_host_palette("light"), {})


if __name__ == "__main__":
    unittest.main()
