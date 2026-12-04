from __future__ import annotations

import json
import unittest
from pathlib import Path


ROOT = Path(__file__).parents[1]
EXTENSION = ROOT / "editors" / "vscode"


class EditorThemeTests(unittest.TestCase):
    def test_package_declares_mora_themes_and_preserves_most_compatibility(self) -> None:
        package = json.loads((EXTENSION / "package.json").read_text(encoding="utf-8"))
        themes = package["contributes"]["themes"]
        by_label = {theme["label"]: theme for theme in themes}
        self.assertIn("MORA Dark", by_label)
        self.assertIn("MORA Light", by_label)
        self.assertEqual(by_label["MORA Dark"]["uiTheme"], "vs-dark")
        self.assertEqual(by_label["MORA Light"]["uiTheme"], "vs")
        self.assertIn("MOST White Red Blue", by_label)
        for theme in themes:
            self.assertTrue((EXTENSION / theme["path"].removeprefix("./")).is_file())

    def test_reaper_source_ownership_and_grammar_are_preserved(self) -> None:
        package = json.loads((EXTENSION / "package.json").read_text(encoding="utf-8"))
        language = next(item for item in package["contributes"]["languages"] if item["id"] == "most")
        self.assertIn(".rpr", language["extensions"])
        self.assertIn(".most", language["extensions"])
        grammar = next(item for item in package["contributes"]["grammars"] if item["language"] == "most")
        self.assertEqual(grammar["scopeName"], "source.reaper")
        self.assertTrue((EXTENSION / grammar["path"].removeprefix("./")).is_file())

    def test_mora_dark_and_light_themes_publish_the_same_semantic_scopes(self) -> None:
        dark = json.loads((EXTENSION / "themes" / "reaper-mora-dark-color-theme.json").read_text(encoding="utf-8"))
        light = json.loads((EXTENSION / "themes" / "reaper-mora-light-color-theme.json").read_text(encoding="utf-8"))
        self.assertEqual(dark["name"], "MORA Dark")
        self.assertEqual(light["name"], "MORA Light")
        dark_scopes = {entry["scope"] for entry in dark["tokenColors"]}
        light_scopes = {entry["scope"] for entry in light["tokenColors"]}
        self.assertEqual(dark_scopes, light_scopes)

    def test_theme_uses_white_red_blue_accessible_tokens(self) -> None:
        theme = json.loads(
            (EXTENSION / "themes" / "most-white-red-blue-color-theme.json").read_text(
                encoding="utf-8"
            )
        )
        colors = theme["colors"]
        self.assertEqual(colors["editor.background"], "#FAFCFF")
        self.assertEqual(colors["editorCursor.foreground"], "#235EA8")
        self.assertEqual(colors["errorForeground"], "#B82C37")
        self.assertEqual(colors["button.foreground"], "#FFFFFF")
        self.assertTrue(theme["tokenColors"])


if __name__ == "__main__":
    unittest.main()
