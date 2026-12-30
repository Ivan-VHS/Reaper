from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class UiRenderPipelineV2Tests(unittest.TestCase):
    def test_policy_contracts(self) -> None:
        root = Path(__file__).resolve().parents[1]
        module = root / "studio" / "ui_render_pipeline_v2.rpr"
        fixture = root / "tests" / "ui_render_pipeline_v2_conformance.rpr"
        output: list[str] = []
        program = module.read_text(encoding="utf-8") + "\n\n" + fixture.read_text(encoding="utf-8")
        Interpreter(output=output.append, max_steps=50000).run(program, str(fixture))
        self.assertEqual(output, ["REAPER_UI_RENDER_PIPELINE_V2_OK"])


if __name__ == "__main__":
    unittest.main()
