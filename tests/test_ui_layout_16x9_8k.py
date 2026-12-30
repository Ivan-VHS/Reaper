from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read_json(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


class UiLayout16x9And8KTests(unittest.TestCase):
    def test_display_profile_is_canonical_8k_16x9(self):
        profile = read_json(ROOT / "design-system" / "display-profile-16x9-8k.v1.json")
        canvas = profile["canonical_canvas"]
        self.assertEqual((canvas["width_px"], canvas["height_px"]), (7680, 4320))
        self.assertEqual(canvas["aspect_ratio"], "16:9")
        self.assertEqual(
            profile["desktop_window"]["reference_size_logical_px"],
            {"width": 1600, "height": 900},
        )
        self.assertEqual(
            profile["desktop_window"]["uhd_max_size_logical_px"],
            {"width": 2560, "height": 1440},
        )
        self.assertEqual(profile["scaling"]["canonical_capture_resolution"], "7680x4320")

    def test_layout_contract_keeps_8k_and_responsive_regressions(self):
        layout = read_json(ROOT / "design-system" / "ui-resolution-layout-v2.json")
        canvas = layout["canvas"]["canonical_visual_regression"]
        self.assertEqual((canvas["width_px"], canvas["height_px"]), (7680, 4320))
        self.assertEqual(canvas["aspect_ratio"], "16:9")
        supporting = {
            (item["width_px"], item["height_px"])
            for item in layout["canvas"]["supporting_visual_regressions"]
        }
        self.assertLessEqual(
            {(3840, 2160), (1920, 1080), (1366, 768), (768, 1024), (390, 844)},
            supporting,
        )
        self.assertTrue(any("7680x4320" in gate for gate in layout["quality_gates"]))

    def test_geometry_helpers_are_opt_in_and_scroll_safe(self):
        css = (ROOT / "design-system" / "ui-resolution-layout-v2.css").read_text(encoding="utf-8")
        for selector in (".ui-16x9-workspace", ".ui-workspace-scroll", ".ui-modal-surface", ".ui-workspace-grid"):
            with self.subTest(selector=selector):
                self.assertIn(selector, css)
        self.assertIn("aspect-ratio: 16 / 9", css)
        self.assertIn("overflow: auto", css)
        self.assertIn("--ui-control-height: 44px", css)

    def test_shared_layout_is_loaded_before_final_theme(self):
        control_center = ROOT / "control-center" / "index.html"
        game_surface = ROOT / "Potreby_Combo_Arena.html"
        entrypoint = control_center if control_center.is_file() else game_surface
        self.assertTrue(entrypoint.is_file(), "A reviewed UI entrypoint must exist")
        html = entrypoint.read_text(encoding="utf-8")
        self.assertIn("ui-resolution-layout-v2.css", html)
        if "utka-ui-2027-layer.css" in html:
            self.assertLess(
                html.index("ui-resolution-layout-v2.css"),
                html.index("utka-ui-2027-layer.css"),
            )

    def test_native_and_web_workspaces_keep_product_geometry(self):
        dak_shell = ROOT / "desktop-native" / "src" / "blackline_shell.cpp"
        if dak_shell.is_file():
            source = dak_shell.read_text(encoding="utf-8")
            self.assertIn("QSize initialSize(1600, 900)", source)
            self.assertIn("Qt::KeepAspectRatio", source)
            self.assertIn("Duck OS // BLACKLINE", source)

        sam_shell = ROOT / "ui" / "index.html"
        if sam_shell.is_file():
            source = sam_shell.read_text(encoding="utf-8")
            self.assertIn("width:min(2560px", source)
            self.assertIn("height:min(1440px", source)
            self.assertIn("ui-resolution-layout-v2.css", source)

        reaper_control = ROOT / "control-center" / "index.html"
        if reaper_control.is_file():
            source = reaper_control.read_text(encoding="utf-8")
            self.assertIn(".embedded-app-frame", source)
            self.assertIn("aspect-ratio:16/9", source)

        potreby_game = ROOT / "Potreby_Combo_Arena.html"
        if potreby_game.is_file():
            source = potreby_game.read_text(encoding="utf-8")
            self.assertIn("width: min(2560px", source)
            self.assertIn("height: min(1440px", source)
            self.assertIn("overflow: auto", source)

        pytyliki = ROOT / "desktop" / "pytyliki_desktop.py"
        if pytyliki.is_file():
            source = pytyliki.read_text(encoding="utf-8")
            self.assertIn("self.aspect(16, 9, 16, 9)", source)
            self.assertIn("DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2", source)

        kaskad = ROOT / "desktop" / "kaskad_desktop.py"
        if kaskad.is_file():
            source = kaskad.read_text(encoding="utf-8")
            self.assertIn("self.aspect(16, 9, 16, 9)", source)

        ventu = ROOT / "src" / "mainwindow.cpp"
        if ventu.is_file():
            source = ventu.read_text(encoding="utf-8")
            self.assertIn("fitLandscapeWindow", source)
            self.assertIn("Qt::KeepAspectRatio", source)

    def test_browser_regression_saves_and_checks_physical_8k_png(self):
        script_path = ROOT / ".github" / "scripts" / "browser-visual-regression.mjs"
        self.assertTrue(script_path.is_file(), "Every application must have an 8K visual regression script")
        source = script_path.read_text(encoding="utf-8")
        for expected in (
            '"8k-uhd"',
            "deviceScaleFactor: 3",
            "width: 2560",
            "height: 1440",
            "imageHeader.readUInt32BE(16)",
            "imageHeader.readUInt32BE(20)",
            "Saved 8K screenshot is not exactly 7680x4320 pixels.",
            "window.devicePixelRatio",
        ):
            with self.subTest(expected=expected):
                self.assertIn(expected, source)
        if (ROOT / "Potreby_Combo_Arena.html").is_file():
            self.assertIn('"/Potreby_Combo_Arena.html"', source)


if __name__ == "__main__":
    unittest.main()

# unittest adapter so native CI runners can execute these checks without pytest.
import unittest as _unittest


class UiLayoutContractTestCase(_unittest.TestCase):
    def test_01_display_profile(self):
        test_display_profile_is_canonical_8k_16x9()

    def test_02_responsive_viewports(self):
        test_layout_contract_uses_8k_and_keeps_lower_size_regressions()

    def test_03_geometry_helpers(self):
        test_geometry_styles_are_opt_in_and_preserve_content_scroll()

    def test_04_shared_stylesheet_order(self):
        test_shared_layout_stylesheet_is_loaded_by_a_real_ui_entrypoint()

    def test_05_product_workspaces(self):
        test_known_native_and_web_workspaces_keep_their_product_geometry()

    def test_06_physical_8k_capture(self):
        test_browser_visual_regression_has_physical_8k_capture()
