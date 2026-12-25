from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class CreativeRuntimeTests(unittest.TestCase):
    def test_cross_domain_contracts_and_nondestructive_audio_edits(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        module = repository / "frameworks" / "creative_runtime.rpr"
        fixture = repository / "tests" / "creative_runtime_conformance.rpr"
        output: list[str] = []
        program = module.read_text(encoding="utf-8") + "\n\n" + fixture.read_text(encoding="utf-8")
        Interpreter(output=output.append, max_steps=500_000).run(program, str(fixture))
        self.assertEqual(output, ["REAPER_CREATIVE_RUNTIME_V1_OK"])


if __name__ == "__main__":
    unittest.main()
