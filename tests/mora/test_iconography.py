import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "scripts" / "mora"))
from validate_icons import validate_sprite


class MoraIconographyTests(unittest.TestCase):
    def test_repository_svg_sprite_has_all_canonical_symbols(self):
        sprite = Path(__file__).resolve().parents[2] / "assets" / "identity" / "mora-icons.svg"
        self.assertEqual(validate_sprite(sprite), [])


if __name__ == "__main__":
    unittest.main()
