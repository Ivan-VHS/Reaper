from __future__ import annotations

import json
import re
import plistlib
import unittest
from pathlib import Path


ROOT = Path(__file__).parents[1]
VSCODE = ROOT / "editors" / "vscode"


class ReaperSyntaxDistributionTests(unittest.TestCase):
    def test_reaper_grammar_is_valid_textmate_json(self) -> None:
        grammar = json.loads((VSCODE / "syntaxes" / "reaper.tmLanguage.json").read_text(encoding="utf-8"))
        self.assertEqual(grammar["scopeName"], "source.reaper")
        self.assertIn("#comments", grammar["patterns"][0]["include"])
        repository = grammar["repository"]
        self.assertIn("#", repository["comments"]["patterns"][0]["match"])
        self.assertIn("keyword.control.reaper", repository["keywords"]["patterns"][0]["name"])
        self.assertIn("keyword.other.reserved.reaper", repository["reserved"]["patterns"][0]["name"])

    def test_vscode_owns_rpr_with_reaper_and_keeps_most_separate(self) -> None:
        package = json.loads((VSCODE / "package.json").read_text(encoding="utf-8"))
        languages = {item["id"]: item for item in package["contributes"]["languages"]}
        self.assertEqual(languages["reaper"]["extensions"], [".rpr"])
        self.assertEqual(languages["most"]["extensions"], [".most"])
        grammars = {item["language"]: item for item in package["contributes"]["grammars"]}
        self.assertEqual(grammars["reaper"]["scopeName"], "source.reaper")
        self.assertTrue((VSCODE / grammars["reaper"]["path"].removeprefix("./")).is_file())

    def test_ghost_cable_theme_is_registered_and_has_distinct_token_colors(self) -> None:
        package = json.loads((VSCODE / "package.json").read_text(encoding="utf-8"))
        themes = {item["label"]: item for item in package["contributes"]["themes"]}
        theme_entry = themes["Reaper — Ghost & Cable"]
        theme_path = VSCODE / theme_entry["path"].removeprefix("./")
        theme = json.loads(theme_path.read_text(encoding="utf-8"))
        self.assertEqual(theme["colors"]["editor.background"], "#0B1015")
        self.assertEqual(theme["tokenColors"][1]["settings"]["foreground"], "#57B9FF")
        self.assertTrue(theme["semanticHighlighting"])

    def test_browser_extension_is_local_and_references_existing_scripts(self) -> None:
        folder = ROOT / "editors" / "browser"
        manifest = json.loads((folder / "manifest.json").read_text(encoding="utf-8"))
        self.assertEqual(manifest["manifest_version"], 3)
        content_script = manifest["content_scripts"][0]
        for path in content_script["js"] + content_script["css"]:
            self.assertTrue((folder / path).is_file())
        source = (folder / "content.js").read_text(encoding="utf-8")
        self.assertNotIn("fetch(", source)
        self.assertNotIn("XMLHttpRequest", source)

    def test_terminal_and_legacy_editor_adapters_are_present(self) -> None:
        self.assertTrue((ROOT / "editors" / "pygments" / "reaper_lexer.py").is_file())
        self.assertTrue((ROOT / "editors" / "pygments" / "highlight_reaper.py").is_file())
        self.assertTrue((ROOT / "editors" / "textmate" / "Reaper-Ghost-Cable.tmTheme").is_file())
        self.assertTrue((ROOT / "editors" / "vim" / "colors" / "reaper-ghost-cable.vim").is_file())
        self.assertTrue((ROOT / "editors" / "sublime" / "Reaper.sublime-syntax").is_file())
        self.assertTrue((ROOT / "editors" / "vim" / "syntax" / "reaper.vim").is_file())
        self.assertTrue((ROOT / "editors" / "vim" / "ftdetect" / "reaper.vim").is_file())

    def test_textmate_theme_is_valid_and_uses_the_same_dark_palette(self) -> None:
        theme_path = ROOT / "editors" / "textmate" / "Reaper-Ghost-Cable.tmTheme"
        theme = plistlib.loads(theme_path.read_bytes())
        self.assertEqual(theme["name"], "Reaper — Ghost & Cable")
        settings = theme["settings"]
        self.assertTrue(any(item.get("settings", {}).get("background") == "#0B1015" for item in settings))
        self.assertTrue(any("keyword.control.reaper" in item.get("scope", "") for item in settings))

    def test_language_description_does_not_claim_repo_local_github_registration(self) -> None:
        documentation = (ROOT / "docs" / "REAPER_SYNTAX_DISTRIBUTION.md").read_text(encoding="utf-8")
        self.assertRegex(documentation, re.compile(r"GitHub does not load an arbitrary", re.IGNORECASE))
        self.assertIn("upstream contribution", documentation)


if __name__ == "__main__":
    unittest.main()
