from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper.ui_theme import syntax_palette_for


ROOT = Path(__file__).parents[1]
SYSTEM = ROOT / "design-system" / "mora"


def luminance(color: str) -> float:
    values = [int(color[index:index + 2], 16) / 255 for index in (1, 3, 5)]
    linear = [
        value / 12.92 if value <= 0.04045
        else ((value + 0.055) / 1.055) ** 2.4
        for value in values
    ]
    return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]


def contrast(foreground: str, background: str) -> float:
    high, low = sorted((luminance(foreground), luminance(background)), reverse=True)
    return (high + 0.05) / (low + 0.05)


class MoraDesignSystemTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.tokens = json.loads((SYSTEM / "tokens.v1.json").read_text(encoding="utf-8"))
        cls.css = (SYSTEM / "tokens.css").read_text(encoding="utf-8")
        cls.components = (SYSTEM / "components.css").read_text(encoding="utf-8")
        cls.preview = (SYSTEM / "preview.html").read_text(encoding="utf-8")

    def test_mora_is_the_canonical_system_and_themes_keep_their_names(self) -> None:
        self.assertEqual(self.tokens["system"], "MORA")
        self.assertEqual(self.tokens["themes"]["dark"]["label"], "MORA Dark")
        self.assertEqual(self.tokens["themes"]["light"]["label"], "MORA Light")
        self.assertEqual(set(self.tokens["persona_accents"]), {"cable", "harper", "ging", "shanks"})

    def test_persona_families_have_valid_scales_and_distinct_roles(self) -> None:
        for persona in self.tokens["persona_accents"].values():
            palette = persona["palette"]
            for shade in ("50", "100", "200", "300", "400", "500", "600", "700", "800", "900"):
                color = palette[shade]
                self.assertRegex(color, r"^#[0-9A-Fa-f]{6}$")
            self.assertRegex(palette["light_text"], r"^#[0-9A-Fa-f]{6}$")
            self.assertGreaterEqual(contrast(palette["light_text"], "#F2F5F7"), 4.5)
            self.assertGreaterEqual(contrast(palette["400"], "#101010"), 4.5)
        self.assertIn("windows_xp", self.tokens["heritage"])
        self.assertIn("blue title chrome", self.tokens["heritage"]["windows_xp"]["visual_cues"])

    def test_syntax_spectrum_meets_wcag_aa_contrast_targets(self) -> None:
        for mode, theme in self.tokens["themes"].items():
            background = "#FFFFFF" if mode == "light" else "#000000" if mode == "high_contrast" else "#101010"
            for role, color in theme["syntax"].items():
                self.assertGreaterEqual(contrast(color, background), 4.5, f"{mode}/{role}")
        self.assertEqual(set(syntax_palette_for("dark")), set(self.tokens["themes"]["dark"]["syntax"]))
        self.assertEqual(syntax_palette_for("light"), self.tokens["themes"]["light"]["syntax"])

    def test_responsive_component_coverage_has_heritage_and_modern_input_contracts(self) -> None:
        for selector in (".mora-titlebar", ".mora-rail", ".mora-inspector", ".mora-commandbar", ".mora-mobilebar", ".mora-taskbar", ".mora-sheet"):
            self.assertIn(selector, self.components)
        for marker in ("@media(max-width:1023px)", "@media(max-width:639px)", "env(safe-area-inset-bottom)", "min-height:48px", "focus-visible"):
            self.assertIn(marker, self.components)
        self.assertEqual(self.tokens["interaction"]["touch_target_min_px"], 48)
        self.assertTrue(self.tokens["interaction"]["software_keyboard_avoidance"])
        self.assertTrue(self.tokens["interaction"]["no_color_only_status"])

    def test_preview_switches_themes_and_character_accents_without_script_imports(self) -> None:
        self.assertIn('id="theme"', self.preview)
        self.assertIn('id="accent"', self.preview)
        self.assertIn('data-mora-theme="dark"', self.preview)
        self.assertIn('data-mora-accent="harper"', self.preview)
        self.assertNotIn("<script src=", self.preview)


if __name__ == "__main__":
    unittest.main()
