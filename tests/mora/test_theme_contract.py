import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "scripts" / "mora"))
from validate_theme import validate_theme


THEME = Path(__file__).resolve().parents[2] / "mora" / "theme.json"


class MoraThemeContractTests(unittest.TestCase):
    def test_repository_theme_conforms_to_mora_v3_contract(self):
        payload = json.loads(THEME.read_text(encoding="utf-8"))
        self.assertEqual(validate_theme(payload), [])

    def test_missing_light_palette_is_rejected(self):
        payload = json.loads(THEME.read_text(encoding="utf-8"))
        payload["palettes"].pop("light")
        self.assertTrue(any("light" in error for error in validate_theme(payload)))

    def test_small_touch_target_is_rejected(self):
        payload = json.loads(THEME.read_text(encoding="utf-8"))
        payload["interaction"]["minimumTargetPx"] = 32
        self.assertTrue(any("44 px" in error for error in validate_theme(payload)))

    def test_reduced_motion_must_be_disabled(self):
        payload = json.loads(THEME.read_text(encoding="utf-8"))
        payload["motion"]["reducedMotionMs"] = 100
        self.assertTrue(any("reduced motion" in error for error in validate_theme(payload)))

    def test_low_contrast_brand_pair_is_rejected(self):
        payload = json.loads(THEME.read_text(encoding="utf-8"))
        payload["palettes"]["dark"]["onBrand"] = payload["palettes"]["dark"]["brand"]
        self.assertTrue(any("onBrand/brand" in error for error in validate_theme(payload)))


if __name__ == "__main__":
    unittest.main()
