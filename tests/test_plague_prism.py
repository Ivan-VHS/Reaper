from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class PlaguePrismDelocatorTests(unittest.TestCase):
    def test_reaper_native_prism_base_delocator_smoke(self) -> None:
        program = (
            Path(__file__).resolve().parents[1]
            / "plague"
            / "examples"
            / "prism_smoke.rpr"
        )
        output: list[str] = []
        Interpreter(output=output.append).run(
            program.read_text(encoding="utf-8"),
            str(program),
        )
        self.assertEqual(output, ["PLAGUE_PRISM_DELOCATOR_V1_OK"])


if __name__ == "__main__":
    unittest.main()
