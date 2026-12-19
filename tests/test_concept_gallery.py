from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
GALLERY = ROOT / "examples" / "advanced" / "concept_gallery"
EXPECTED_EXAMPLE_COUNT = 30


def run_gallery_example(path: Path) -> list[str]:
    output: list[str] = []
    source = path.read_text(encoding="utf-8")
    Interpreter(output=output.append).run(source, str(path))
    return output


class ReaperConceptGalleryTests(unittest.TestCase):
    def test_gallery_contains_the_full_expansion(self) -> None:
        examples = sorted(GALLERY.glob("*.rpr"))
        self.assertEqual(len(examples), EXPECTED_EXAMPLE_COUNT)

    def test_every_gallery_example_executes_and_reports_its_marker(self) -> None:
        examples = sorted(GALLERY.glob("*.rpr"))
        for path in examples:
            with self.subTest(example=path.stem):
                expected = "REAPER_CONCEPT_" + path.stem.upper() + ":PASS"
                self.assertEqual(run_gallery_example(path), [expected])


if __name__ == "__main__":
    unittest.main()
