from __future__ import annotations

import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).parents[1]
SYSTEM = ROOT / "design-system" / "ghost-cable"


def luminance(color: str) -> float:
    if not re.fullmatch(r"#[0-9A-Fa-f]{6}", color):
        raise ValueError(f"invalid RGB color: {color}")
    values = [int(color[index:index + 2], 16) / 255 for index in (1, 3, 5)]
    linear = [value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4 for value in values]
    return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]


def contrast(first: str, second: str) -> float:
    high, low = sorted((luminance(first), luminance(second)), reverse=True)
    return (high + 0.05) / (low + 0.05)


class GhostCableDesignSystemTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.tokens = json.loads((SYSTEM / "tokens.v1.json").read_text(encoding="utf-8"))
        cls.css = (SYSTEM / "tokens.css").read_text(encoding="utf-8")
        cls.components = (SYSTEM / "components.css").read_text(encoding="utf-8")
        cls.theme = json.loads((ROOT / "editors" / "vscode" / "themes" / "reaper-ghost-cable-color-theme.json").read_text(encoding="utf-8"))

    def test_all_five_visual_archetypes_have_valid_color_palettes(self) -> None:
        self.assertEqual(set(self.tokens["archetypes"]), {"cable", "harper", "ging", "shanks", "windows_xp"})
        for archetype in self.tokens["archetypes"].values():
            for color in archetype["colors"].values():
                luminance(color)

    def test_theme_roles_are_complete_for_dark_light_and_high_contrast(self) -> None:
        self.assertEqual(set(self.tokens["themes"]), {"dark", "light", "high_contrast"})
        required = {"canvas", "surface", "text_primary", "text_secondary", "brand", "on_brand", "focus", "success", "warning", "danger", "info", "syntax"}
        for theme in self.tokens["themes"].values():
            self.assertTrue(required.issubset(theme))
            for color in theme["syntax"].values():
                luminance(color)
        self.assertGreaterEqual(contrast(self.tokens["themes"]["dark"]["text_primary"], self.tokens["themes"]["dark"]["canvas"]), 7)
        self.assertGreaterEqual(contrast(self.tokens["themes"]["light"]["text_primary"], self.tokens["themes"]["light"]["canvas"]), 7)
        self.assertGreaterEqual(contrast(self.tokens["themes"]["high_contrast"]["text_primary"], self.tokens["themes"]["high_contrast"]["canvas"]), 15)

    def test_interaction_sizes_meet_modern_touch_design_target(self) -> None:
        self.assertEqual(self.tokens["interaction"]["touch_target_min_px"], 48)
        self.assertGreaterEqual(self.tokens["interaction"]["pointer_target_min_px"], 24)
        self.assertTrue(self.tokens["interaction"]["keyboard_focus_visible"])
        self.assertTrue(self.tokens["interaction"]["no_color_only_status"])

    def test_layout_defines_compact_medium_expanded_and_wide_sizes(self) -> None:
        bp = self.tokens["layout"]["breakpoints"]
        self.assertEqual((bp["compact_max"], bp["medium"], bp["expanded"], bp["wide"]), (639, 640, 1024, 1366))
        self.assertEqual(self.tokens["layout"]["grid"]["compact_columns"], 4)

    def test_css_publishes_theme_and_persona_tokens(self) -> None:
        for selector in ('[data-gc-theme="dark"]','[data-gc-theme="light"]','[data-gc-theme="high-contrast"]'):
            self.assertIn(selector, self.css)
        for selector in ('[data-gc-accent="cable"]','[data-gc-accent="harper"]','[data-gc-accent="ging"]','[data-gc-accent="shanks"]','[data-gc-accent="xp"]'):
            self.assertIn(selector, self.css)
        self.assertIn("prefers-reduced-motion", self.css)

    def test_responsive_component_layer_has_mobile_and_desktop_navigation(self) -> None:
        for selector in (".gc-titlebar",".gc-nav",".gc-commandbar",".gc-statusbar",".gc-taskbar",".gc-sheet",".gc-dialog"):
            self.assertIn(selector, self.components)
        self.assertIn("@media (max-width:639px)", self.components)
        self.assertIn("env(safe-area-inset-bottom)", self.components)
        self.assertIn("min-height:48px", self.components)

    def test_preview_is_standalone_and_uses_shared_components(self) -> None:
        preview = (SYSTEM / "preview.html").read_text(encoding="utf-8")
        self.assertIn('href="tokens.css"', preview)
        self.assertIn('href="components.css"', preview)
        self.assertIn('data-gc-theme="dark"', preview)
        self.assertIn('class="gc-taskbar"', preview)

    def test_documentation_describes_legacy_and_modern_constraints(self) -> None:
        guide = (SYSTEM / "README.md").read_text(encoding="utf-8")
        for phrase in ("Windows Mobile 2003","Windows XP","400%","long-press","safe-area","48 px","Ging Freecss","Shanks"):
            self.assertIn(phrase, guide)

    def test_syntax_theme_uses_the_expanded_scope_spectrum(self) -> None:
        scopes = {scope for rule in self.theme["tokenColors"] for scope in (rule["scope"] if isinstance(rule["scope"],list) else [rule["scope"]])}
        for scope in ("keyword.control.reaper","keyword.declaration.reaper","keyword.import.reaper","keyword.other.reserved.reaper","constant.numeric.reaper"):
            self.assertIn(scope, scopes)

    def test_existing_browser_terminal_and_textmate_adapters_remain(self) -> None:
        for path in (ROOT/"editors"/"browser"/"theme.css",ROOT/"editors"/"pygments"/"reaper_lexer.py",ROOT/"editors"/"textmate"/"Reaper-Ghost-Cable.tmTheme",ROOT/"editors"/"vim"/"colors"/"reaper-ghost-cable.vim"):
            self.assertTrue(path.is_file(),str(path))


if __name__ == "__main__":
    unittest.main()
