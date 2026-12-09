from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class StudioDimensionConstructorTests(unittest.TestCase):
    def test_all_twenty_dimension_constructors_and_boundaries(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        module = repository / "frameworks" / "studio_dimension_constructors.rpr"
        fixtures = repository / "tests" / "studio_dimension_constructors_conformance.rpr"
        output: list[str] = []

        program = module.read_text(encoding="utf-8") + "\n\n" + fixtures.read_text(encoding="utf-8")
        Interpreter(output=output.append, max_steps=250_000).run(program, str(fixtures))

        self.assertEqual(output, ["REAPER_STUDIO_DIMENSION_CONSTRUCTORS_V1_OK"])


if __name__ == "__main__":
    unittest.main()
