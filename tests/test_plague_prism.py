from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class PlaguePrismDelocatorTests(unittest.TestCase):
    def test_reaper_native_prism_base_delocator_on_treewalk_and_vm(self) -> None:
        program = (
            Path(__file__).resolve().parents[1]
            / "plague"
            / "examples"
            / "prism_smoke.rpr"
        )
        source = program.read_text(encoding="utf-8")

        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                output: list[str] = []
                Interpreter(output=output.append).run(
                    source,
                    str(program),
                    engine=engine,
                )
                self.assertEqual(output, ["PLAGUE_PRISM_DELOCATOR_V1_OK"])


if __name__ == "__main__":
    unittest.main()
