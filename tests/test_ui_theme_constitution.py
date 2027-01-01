import unittest

from reaper.ui_theme import PALETTES, contrast_ratio, palette_for, resolve_theme, next_theme_mode, canonical_theme_mode


class UiThemeConstitutionTests(unittest.TestCase):
    def test_semantic_tokens_exist_in_both_palettes(self) -> None:
        required = {
            "bg", "surface", "elevated", "fg", "secondary", "muted",
            "blue", "blue_hover", "on_blue", "red", "red_hover", "on_red",
            "border", "focus", "selection", "selection_fg", "disabled",
        }
        for palette in PALETTES.values():
            self.assertTrue(required.issubset(palette))

    def test_primary_text_and_actions_have_readable_contrast(self) -> None:
        for palette in PALETTES.values():
            self.assertGreaterEqual(contrast_ratio(palette["fg"], palette["bg"]), 7.0)
            self.assertGreaterEqual(contrast_ratio(palette["on_blue"], palette["blue"]), 4.5)
            self.assertGreaterEqual(contrast_ratio(palette["on_red"], palette["red"]), 4.5)

    def test_legacy_theme_labels_normalize_to_two_modes(self) -> None:
        self.assertEqual(canonical_theme_mode("mora"), "dark")
        self.assertEqual(canonical_theme_mode("night"), "dark")
        self.assertEqual(canonical_theme_mode("dawn"), "light")
        self.assertEqual(canonical_theme_mode("sunset"), "light")
        self.assertEqual(set(PALETTES), {"light", "dark"})

    def test_invalid_color_is_rejected(self) -> None:
        with self.assertRaises(ValueError):
            contrast_ratio("blue", "#FFFFFF")

    def test_legacy_theme_resolution_remains_supported(self) -> None:
        self.assertEqual(palette_for("system", system_dark=True)["mode"], "dark")
        self.assertEqual(palette_for("system", system_dark=False)["mode"], "light")

    def test_shared_mora_tokens_are_used_for_light_and_dark(self) -> None:
        expected = {
            "light": {
                "bg": "#F1F5F7", "surface": "#EDF4F7", "elevated": "#E4EDF1",
                "fg": "#122D3C", "secondary": "#365666", "muted": "#526F7D",
                "blue": "#5B43B5", "blue_hover": "#1F536A", "red": "#A44847",
                "border": "#BFCDD3", "selection": "#D8E7ED",
            },
            "dark": {
                "bg": "#081B29", "surface": "#102B3D", "elevated": "#17384B",
                "fg": "#FFFFFF", "secondary": "#C6D5DE", "muted": "#A1B6C1",
                "blue": "#7EB9D1", "blue_hover": "#9ACBE0", "red": "#FF9A90",
                "border": "#3F6172", "selection": "#254A5E",
            },
        }
        for mode, tokens in expected.items():
            palette = palette_for(mode)
            for token, value in tokens.items():
                self.assertEqual(palette[token], value, f"{mode}.{token}")

    def test_focus_and_supporting_text_have_semantic_contrast(self) -> None:
        for palette in PALETTES.values():
            self.assertGreaterEqual(contrast_ratio(palette["focus"], palette["bg"]), 3.0)
            self.assertGreaterEqual(contrast_ratio(palette["muted"], palette["bg"]), 4.5)

    def test_mora_environment_mode_resolves_before_saved_default(self) -> None:
        self.assertEqual(resolve_theme(inherited_theme="light", saved_theme="mora"), "light")
        self.assertEqual(resolve_theme(inherited_theme="dark", saved_theme="dawn"), "dark")
        self.assertEqual(resolve_theme(explicit_theme="mora", inherited_theme="light"), "dark")

    def test_mora_toggle_stays_within_two_appearance_modes(self) -> None:
        self.assertEqual(next_theme_mode("light"), "dark")
        self.assertEqual(next_theme_mode("dark"), "light")
        self.assertEqual(next_theme_mode("mora"), "light")
        self.assertEqual(next_theme_mode("dawn"), "dark")


if __name__ == "__main__":
    unittest.main()
