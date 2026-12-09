from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
FIXTURE = ROOT / "tests" / "discourse_semantics.rpr"


class DiscourseSemanticsTests(unittest.TestCase):
    def run_fixture(self, engine: str) -> list[str]:
        output: list[str] = []
        source = FIXTURE.read_text(encoding="utf-8")
        Interpreter(output=output.append).run(source, str(FIXTURE), engine=engine)
        return output

    def test_treewalk_conformance(self) -> None:
        self.assertEqual(
            self.run_fixture("treewalk"),
            ["REAPER_DISCOURSE_SEMANTICS_V1_OK"],
        )

    def test_bytecode_vm_conformance(self) -> None:
        self.assertEqual(
            self.run_fixture("vm"),
            ["REAPER_DISCOURSE_SEMANTICS_V1_OK"],
        )


if __name__ == "__main__":
    unittest.main()
