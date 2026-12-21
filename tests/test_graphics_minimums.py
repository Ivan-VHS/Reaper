from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class GraphicsMinimumsTests(unittest.TestCase):
    def test_atoms_composition_and_host_boundary(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        module = repository / "frameworks" / "graphics_minimums.rpr"
        fixtures = repository / "tests" / "graphics_minimums_conformance.rpr"
        output: list[str] = []

        program = module.read_text(encoding="utf-8") + "\n\n" + fixtures.read_text(encoding="utf-8")
        Interpreter(output=output.append, max_steps=250_000).run(program, str(fixtures))

        self.assertEqual(output, ["REAPER_GRAPHICS_MINIMUMS_V1_OK"])


if __name__ == "__main__":
    unittest.main()
