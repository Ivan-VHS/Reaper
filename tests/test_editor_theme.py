from __future__ import annotations

import json
import unittest
from pathlib import Path


ROOT = Path(__file__).parents[1]
EXTENSION = ROOT / "editors" / "vscode"


class EditorThemeTests(unittest.TestCase):
    def test_package_declares_existing_light_theme_and_reaper_dark_theme(self) -> None:
        package = json.loads((EXTENSION / "package.json").read_text(encoding="utf-8"))
        themes = {item["label"]: item for item in package["contributes"]["themes"]}
        self.assertIn("MOST White Red Blue", themes)
        self.assertIn("Reaper — Ghost & Cable", themes)
        for entry in themes.values():
            self.assertTrue((EXTENSION / entry["path"].removeprefix("./")).is_file())
        self.assertEqual(themes["MOST White Red Blue"]["uiTheme"], "vs")
        self.assertEqual(themes["Reaper — Ghost & Cable"]["uiTheme"], "vs-dark")

    def test_most_theme_keeps_white_red_blue_palette(self) -> None:
        theme = json.loads((EXTENSION / "themes" / "most-white-red-blue-color-theme.json").read_text(encoding="utf-8"))
        colors = theme["colors"]
        self.assertEqual(colors["editor.background"], "#FAFCFF")
        self.assertEqual(colors["editorCursor.foreground"], "#235EA8")
        self.assertEqual(colors["errorForeground"], "#B82C37")
        self.assertEqual(colors["button.foreground"], "#FFFFFF")
        self.assertTrue(theme["tokenColors"])

    def test_reaper_theme_is_dark_and_uses_the_shared_scopes(self) -> None:
        theme = json.loads((EXTENSION / "themes" / "reaper-ghost-cable-color-theme.json").read_text(encoding="utf-8"))
        self.assertEqual(theme["colors"]["editor.background"], "#0B1015")
        scopes = {scope for rule in theme["tokenColors"] for scope in (rule["scope"] if isinstance(rule["scope"], list) else [rule["scope"]])}
        self.assertIn("keyword.control.reaper", scopes)
        self.assertIn("keyword.other.reserved.reaper", scopes)
        self.assertIn("constant.numeric.reaper", scopes)
        self.assertTrue(theme["semanticHighlighting"])


if __name__ == "__main__":
    unittest.main()
