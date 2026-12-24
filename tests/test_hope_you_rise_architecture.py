from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter


SOURCE_PATH = Path(__file__).with_name("hope_you_rise_architecture.rpr")


class HopeYouRiseArchitectureTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        source = SOURCE_PATH.read_text(encoding="utf-8")
        result = Interpreter(output=output.append).run(
            source,
            str(SOURCE_PATH).replace("\\", "/"),
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_enforce_the_same_architecture_contract(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        expected = ["HOPE_YOU_RISE_ARCHITECTURE_V1:PASS"]
        self.assertEqual(treewalk, expected)
        self.assertEqual(vm, treewalk)


if __name__ == "__main__":
    unittest.main()
