from __future__ import annotations

import hashlib
from pathlib import Path
import tempfile
import unittest

from tools.generate_web_host import generate
from tools.render_ui_tokens import render_ui_token_css


ROOT = Path(__file__).resolve().parents[1]


class ReaperUiTokenRendererTests(unittest.TestCase):
    def test_reaper_tokens_render_dark_light_and_accessibility_css(self) -> None:
        css = render_ui_token_css()
        self.assertIn('--rpr-color-canvas: #0B0D0C;', css)
        self.assertIn('--rpr-color-action-primary: #FFC928;', css)
        self.assertIn('--rpr-color-brand-signal: #FFE600;', css)
        self.assertIn('[data-rpr-theme="light"]', css)
        self.assertIn('--rpr-color-canvas: #F8F7F2;', css)
        self.assertIn('--rpr-target-min: 44px;', css)
        self.assertIn('--rpr-motion-eco-max: 80ms;', css)
        self.assertIn('prefers-reduced-motion: reduce', css)
        self.assertNotIn('neon-glow: true', css)

    def test_generated_web_package_uses_reaper_owned_theme_tokens(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-ui-tokens-") as temporary:
            output_dir = Path(temporary)
            manifest = generate(output_dir)

            stylesheet = (output_dir / "reaper_web_host.css").read_text(encoding="utf-8")
            self.assertIn('--rpr-color-canvas: #0B0D0C;', stylesheet)
            self.assertIn('--rpr-color-action-primary: #FFC928;', stylesheet)
            self.assertIn('--rpr-color-brand-signal: #FFE600;', stylesheet)
            self.assertIn('[data-rpr-theme="light"]', stylesheet)

            token_record = manifest["design_tokens"]
            self.assertEqual(token_record["schema"], "ivhs.ui.tokens.v1")
            source = (ROOT / token_record["source"]).read_bytes()
            generated_token_css = render_ui_token_css().encode("utf-8")
            self.assertEqual(token_record["source_sha256"], hashlib.sha256(source).hexdigest())
            self.assertEqual(token_record["generated_css_sha256"], hashlib.sha256(generated_token_css).hexdigest())


if __name__ == "__main__":
    unittest.main()
