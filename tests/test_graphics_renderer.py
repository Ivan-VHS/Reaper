from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class GraphicsRendererContractTests(unittest.TestCase):
    def test_renderer_contract_and_boundaries(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        module = repository / "frameworks" / "graphics_renderer.rpr"
        fixture = repository / "tests" / "graphics_renderer_conformance.rpr"
        output: list[str] = []

        program = module.read_text(encoding="utf-8") + "\n\n" + fixture.read_text(encoding="utf-8")
        Interpreter(output=output.append, max_steps=100_000).run(program, str(fixture))

        self.assertEqual(output, ["REAPER_GRAPHICS_RENDERER_V1_OK"])


if __name__ == "__main__":
    unittest.main()
