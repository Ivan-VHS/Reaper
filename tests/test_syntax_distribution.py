from __future__ import annotations

import json
import re
import plistlib
import unittest
from pathlib import Path

ROOT=Path(__file__).parents[1]
VSCODE=ROOT/"editors"/"vscode"


class ReaperSyntaxDistributionTests(unittest.TestCase):
    def test_reaper_grammar_is_valid_textmate_json(self) -> None:
        grammar=json.loads((VSCODE/"syntaxes"/"reaper.tmLanguage.json").read_text(encoding="utf-8"))
        self.assertEqual(grammar["scopeName"],"source.reaper")
        self.assertIn("#comments",grammar["patterns"][0]["include"])
        repository=grammar["repository"]
        self.assertIn("#",repository["comments"]["patterns"][0]["match"])
        for group,scope in (("declarations","keyword.declaration.reaper"),("control","keyword.control.reaper"),("imports","keyword.import.reaper"),("reserved","keyword.other.reserved.reaper"),("parameters","variable.parameter.reaper"),("properties","variable.other.property.reaper"),("custom-types","storage.type.reaper")):
            self.assertEqual(repository[group]["patterns"][0]["name"],scope)

    def test_vscode_preserves_reaper_most_file_ownership_and_uses_reaper_grammar(self) -> None:
        package=json.loads((VSCODE/"package.json").read_text(encoding="utf-8"))
        languages={item["id"]:item for item in package["contributes"]["languages"]}
        self.assertEqual(languages["most"]["extensions"],[".rpr",".most"])
        grammars={item["language"]:item for item in package["contributes"]["grammars"]}
        self.assertEqual(grammars["most"]["scopeName"],"source.reaper")
        self.assertTrue((VSCODE/grammars["most"]["path"].removeprefix("./")).is_file())

    def test_reaper_spectrum_themes_are_registered_and_share_semantic_roles(self) -> None:
        package=json.loads((VSCODE/"package.json").read_text(encoding="utf-8"))
        themes={item["label"]:item for item in package["contributes"]["themes"]}
        for label,background in (
            ("Reaper Spectrum Dark","#101010"),
            ("Reaper Spectrum Light","#FFFFFF"),
            ("Reaper Spectrum High Contrast","#000000"),
        ):
            entry=themes[label]
            theme=json.loads((VSCODE/entry["path"].removeprefix("./")).read_text(encoding="utf-8"))
            self.assertEqual(theme["colors"]["editor.background"],background)
            scopes={scope for rule in theme["tokenColors"] for scope in (rule["scope"] if isinstance(rule["scope"],list) else [rule["scope"]])}
            for scope in ("keyword.control.reaper","keyword.declaration.reaper","keyword.import.reaper","variable.parameter.reaper","variable.other.property.reaper"):
                self.assertIn(scope,scopes)
            self.assertTrue(theme["semanticHighlighting"])

    def test_browser_extension_is_local_and_references_existing_scripts(self) -> None:
        folder=ROOT/"editors"/"browser"
        manifest=json.loads((folder/"manifest.json").read_text(encoding="utf-8"))
        self.assertEqual(manifest["manifest_version"],3)
        scripts=manifest["content_scripts"][0]
        for path in scripts["js"]+scripts["css"]:
            self.assertTrue((folder/path).is_file())
        source=(folder/"content.js").read_text(encoding="utf-8")
        self.assertNotIn("fetch(",source)
        self.assertNotIn("XMLHttpRequest",source)
        self.assertIn("reaper-token-control",source)

    def test_terminal_and_legacy_editor_adapters_are_present(self) -> None:
        for path in (ROOT/"editors"/"pygments"/"reaper_lexer.py",ROOT/"editors"/"pygments"/"highlight_reaper.py",ROOT/"editors"/"textmate"/"Reaper-Ghost-Cable.tmTheme",ROOT/"editors"/"vim"/"colors"/"reaper-ghost-cable.vim",ROOT/"editors"/"sublime"/"Reaper.sublime-syntax",ROOT/"editors"/"vim"/"syntax"/"reaper.vim",ROOT/"editors"/"vim"/"ftdetect"/"reaper.vim"):
            self.assertTrue(path.is_file(),str(path))

    def test_textmate_theme_is_valid_and_uses_the_same_dark_palette(self) -> None:
        theme_path=ROOT/"editors"/"textmate"/"Reaper-Ghost-Cable.tmTheme"
        theme=plistlib.loads(theme_path.read_bytes())
        self.assertEqual(theme["name"],"Reaper — Ghost & Cable")
        settings=theme["settings"]
        self.assertTrue(any(item.get("settings",{}).get("background")=="#080E14" for item in settings))
        self.assertTrue(any("keyword.control.reaper" in item.get("scope","") for item in settings))
        self.assertTrue(any("keyword.import.reaper" in item.get("scope","") for item in settings))

    def test_language_description_does_not_claim_repo_local_github_registration(self) -> None:
        documentation=(ROOT/"docs"/"REAPER_SYNTAX_DISTRIBUTION.md").read_text(encoding="utf-8")
        self.assertRegex(documentation,re.compile(r"GitHub does not load an arbitrary",re.IGNORECASE))
        self.assertIn("upstream contribution",documentation)


if __name__=="__main__":
    unittest.main()
