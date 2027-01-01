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

    def test_reaper_source_ownership_and_grammar_are_preserved(self) -> None:
        package = json.loads((EXTENSION / "package.json").read_text(encoding="utf-8"))
        language = next(item for item in package["contributes"]["languages"] if item["id"] == "most")
        self.assertIn(".rpr", language["extensions"])
        self.assertIn(".most", language["extensions"])
        grammar = next(item for item in package["contributes"]["grammars"] if item["language"] == "most")
        self.assertEqual(grammar["scopeName"], "source.reaper")
        self.assertTrue((EXTENSION / grammar["path"].removeprefix("./")).is_file())

    def test_mora_themes_share_reaper_semantic_scopes(self) -> None:
        dark = json.loads((EXTENSION / "themes" / "reaper-mora-dark-color-theme.json").read_text(encoding="utf-8"))
        light = json.loads((EXTENSION / "themes" / "reaper-mora-light-color-theme.json").read_text(encoding="utf-8"))
        dark_scopes = {entry["scope"] for entry in dark["tokenColors"]}
        light_scopes = {entry["scope"] for entry in light["tokenColors"]}
        self.assertEqual(dark_scopes, light_scopes)

    def test_reaper_theme_uses_full_ghost_cable_spectrum(self) -> None:
        theme = json.loads((EXTENSION / "themes" / "reaper-ghost-cable-color-theme.json").read_text(encoding="utf-8"))
        self.assertEqual(theme["colors"]["editor.background"], "#080E14")
        scopes = {
            scope for rule in theme["tokenColors"]
            for scope in (rule["scope"] if isinstance(rule["scope"], list) else [rule["scope"]])
        }
        for scope in (
            "keyword.declaration.reaper", "keyword.control.reaper",
            "keyword.import.reaper", "keyword.other.reserved.reaper",
            "constant.numeric.reaper", "storage.type.reaper",
        ):
            self.assertIn(scope, scopes)
        self.assertTrue(theme["semanticHighlighting"])


class RetroFutureShellTokenTests(unittest.TestCase):
    def test_kontexa_loads_the_shared_reaper_identity_token_source(self) -> None:
        html = (ROOT / "kontexa" / "web" / "index.html").read_text(encoding="utf-8")
        css = (ROOT / "kontexa" / "web" / "app.css").read_text(encoding="utf-8")
        self.assertIn('/assets/identity/tokens.css', html)
        self.assertIn('--accent:var(--color-brand,#b8ed62)', css)
        self.assertIn('--text:var(--color-text,#f0f2f4)', css)

    def test_retro_future_material_tokens_preserve_reaper_identity(self) -> None:
        tokens = (ROOT / "assets" / "identity" / "tokens.css").read_text(encoding="utf-8")
        self.assertIn("--color-frame: #111923", tokens)
        self.assertIn("--color-metal-edge: #536575", tokens)
        self.assertIn("--color-glass-chrome:", tokens)
        self.assertIn("--target-softkey: 44px", tokens)
        self.assertIn("--color-brand:#B9E46D", tokens)
        self.assertIn("--color-accent:#9290FF", tokens)

    def test_kontexa_uses_adaptive_tactile_shell_without_touching_content_plane(self) -> None:
        css = (ROOT / "kontexa" / "web" / "app.css").read_text(encoding="utf-8")
        for contract in (
            ".nav-item {", "min-height:44px", ".panel-heading {",
            ".editor-panel textarea {", "@media (max-width: 900px)",
            "@media (prefers-reduced-motion:reduce)", "var(--kontexa-metal-edge)",
        ):
            self.assertIn(contract, css)


if __name__ == "__main__":
    unittest.main()
