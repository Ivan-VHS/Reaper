from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter


ROOT = Path(__file__).resolve().parents[1]


class VegEcologicalCoreTests(unittest.TestCase):
    def test_source_level_conformance(self) -> None:
        path = ROOT / "tests" / "veg_ecological_core.rpr"
        output: list[str] = []
        source = path.read_text(encoding="utf-8")
        Interpreter(output=output.append).run(source, filename=str(path))
        self.assertEqual(output, ["VEG_ECOLOGICAL_CORE_V1:PASS"])


if __name__ == "__main__":
    unittest.main()
