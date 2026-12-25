from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class ReaperUiRuntimeRenderingTests(unittest.TestCase):
    def test_reaper_rendering_contract(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        module = repository / "studio" / "ui_runtime_rendering_v1.rpr"
        fixture = repository / "tests" / "ui_runtime_rendering_conformance.rpr"
        output: list[str] = []
        program = module.read_text(encoding="utf-8") + "\n\n" + fixture.read_text(encoding="utf-8")
        Interpreter(output=output.append, max_steps=50_000).run(program, str(fixture))
        self.assertEqual(output, ["REAPER_UI_RUNTIME_RENDERING_V1_OK"])


if __name__ == "__main__":
    unittest.main()
