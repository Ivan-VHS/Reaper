from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper.syntax_spectrum import (
    DARK_SYNTAX_PALETTE,
    HIGH_CONTRAST_SYNTAX_PALETTE,
    LIGHT_SYNTAX_PALETTE,
)

ROOT = Path(__file__).parents[1]


class ReaperSpectrumWebAdapterTests(unittest.TestCase):
    def test_all_palettes_publish_the_same_role_contract(self) -> None:
        expected = set(DARK_SYNTAX_PALETTE)
        self.assertEqual(set(LIGHT_SYNTAX_PALETTE), expected)
        self.assertEqual(set(HIGH_CONTRAST_SYNTAX_PALETTE), expected)

    def test_prism_adapter_exposes_reaper_and_rpr_grammar(self) -> None:
        source = (ROOT / "editors/prism/reaper.js").read_text(encoding="utf-8")
        theme = (ROOT / "editors/prism/reaper-spectrum.css").read_text(encoding="utf-8")
        self.assertIn("Prism.languages.reaper", source)
        self.assertIn("Prism.languages.rpr", source)
        self.assertIn("pipeline", source)
        for role in ("declaration", "control", "type"):
            self.assertIn(DARK_SYNTAX_PALETTE[role], theme)

    def test_highlightjs_and_monaco_adapters_use_spectrum_colours(self) -> None:
        folder = ROOT / "editors" / "highlightjs"
        highlightjs = (folder / "reaper.js").read_text(encoding="utf-8")
        highlightjs_theme = (folder / "reaper-spectrum.css").read_text(
            encoding="utf-8"
        )
        monaco = (ROOT / "editors/monaco/reaper.ts").read_text(encoding="utf-8")
        highlightjs_theme = (folder / "reaper-spectrum.css").read_text(
            encoding="utf-8"
        )
        self.assertIn('aliases: ["rpr", "most"]', highlightjs)
        self.assertIn('extensions: [".rpr", ".most"]', monaco)
        for role in ("declaration", "control", "import", "reserved", "type"):
            self.assertIn(DARK_SYNTAX_PALETTE[role], highlightjs_theme)
            self.assertIn(LIGHT_SYNTAX_PALETTE[role], highlightjs_theme)
        for role in ("declaration", "control", "import", "reserved", "type"):
            self.assertIn(DARK_SYNTAX_PALETTE[role].lstrip("#"), monaco)
            self.assertIn(DARK_SYNTAX_PALETTE[role], highlightjs_theme)
            self.assertIn(LIGHT_SYNTAX_PALETTE[role], highlightjs_theme)
        self.assertIn("reaper-spectrum-light", monaco)
        self.assertIn("reaper-spectrum-dark", monaco)

    def test_codemirror_and_shiki_use_the_shared_role_contract(self) -> None:
        codemirror = (ROOT / "editors/codemirror/reaper.ts").read_text(
            encoding="utf-8"
        )
        shiki = (ROOT / "editors/shiki/README.md").read_text(encoding="utf-8")
        self.assertIn("StreamLanguage.define", codemirror)
        self.assertIn(DARK_SYNTAX_PALETTE["declaration"], codemirror)
        self.assertIn("Reaper.tmLanguage.json", shiki)
        self.assertIn("source.reaper", shiki)

    def test_browser_extension_targets_major_code_hosts_without_network_access(self) -> None:
        folder = ROOT / "editors" / "browser"
        manifest = json.loads(
            (folder / "manifest.json").read_text(encoding="utf-8")
        )
        hosts = set(manifest["host_permissions"])
        expected_hosts = (
            "github.com", "gist.github.com", "gitlab.com",
            "bitbucket.org", "codeberg.org", "sr.ht",
        )
        for host in expected_hosts:
            self.assertTrue(any(host in entry for entry in hosts), host)
        script = (folder / "content.js").read_text(encoding="utf-8")
        self.assertNotIn("fetch(", script)
        self.assertNotIn("XMLHttpRequest", script)

    def test_vscode_spectrum_themes_are_valid_and_registered(self) -> None:
        folder = ROOT / "editors" / "vscode"
        package = json.loads((folder / "package.json").read_text(encoding="utf-8"))
        themes = {
            entry["label"]: entry
            for entry in package["contributes"]["themes"]
        }
        labels = (
            "Reaper Spectrum Dark",
            "Reaper Spectrum Light",
            "Reaper Spectrum High Contrast",
        )
        for label in labels:
            self.assertIn(label, themes)
            relative_path = themes[label]["path"].removeprefix("./")
            theme = json.loads((folder / relative_path).read_text(encoding="utf-8"))
            self.assertTrue(theme["semanticHighlighting"])
        dark = json.loads(
            (folder / "themes/reaper-spectrum-dark-color-theme.json").read_text(
                encoding="utf-8"
            )
        )
        self.assertEqual(
            dark["tokenColors"][1]["settings"]["foreground"],
            DARK_SYNTAX_PALETTE["declaration"],
        )
        high_contrast = json.loads(
            (
                folder
                / "themes/reaper-spectrum-high-contrast-color-theme.json"
            ).read_text(encoding="utf-8")
        )
        self.assertEqual(high_contrast["type"], "hc-black")
        self.assertEqual(high_contrast["colors"]["editor.background"], "#000000")

    def test_rouge_and_linguist_submission_materials_are_present(self) -> None:
        rouge = (ROOT / "editors/rouge/reaper.rb").read_text(encoding="utf-8")
        linguist = (
            ROOT / "integrations/github-linguist/README.md"
        ).read_text(encoding="utf-8")
        sample = (
            ROOT / "integrations/github-linguist/sample.rpr"
        ).read_text(encoding="utf-8")
        self.assertIn('tag "reaper"', rouge)
        self.assertIn('filenames "*.rpr", "*.most"', rouge)
        self.assertIn("source.reaper", linguist)
        self.assertIn("sample.rpr", linguist)
        self.assertIn("export craft", sample)
        self.assertIn("yield", sample)


if __name__ == "__main__":
    unittest.main()
