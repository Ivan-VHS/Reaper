from __future__ import annotations

import json
import unittest
from pathlib import Path


ROOT = Path(__file__).parents[1]
EXTENSION = ROOT / "editors" / "vscode"


class EditorThemeTests(unittest.TestCase):
    def test_package_declares_existing_light_theme(self) -> None:
        package = json.loads((EXTENSION / "package.json").read_text(encoding="utf-8"))
        themes = package["contributes"]["themes"]
        self.assertEqual(len(themes), 1)
        self.assertEqual(themes[0]["uiTheme"], "vs")
        self.assertTrue((EXTENSION / themes[0]["path"].removeprefix("./")).is_file())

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


class RetroFutureShellTokenTests(unittest.TestCase):class RetroFutureShellTokenTests(unittest.TestCase):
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
            ".nav-item {",
            "min-height:44px",
            ".panel-heading {",
            ".editor-panel textarea {",
            "@media (max-width: 900px)",
            "@media (prefers-reduced-motion:reduce)",
            "var(--kontexa-metal-edge)",
        ):
            self.assertIn(contract, css)


if __name__ == "__main__":
    unittest.main()
