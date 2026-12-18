from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter


SOURCE_PATH = Path(__file__).with_name("ponble_combat_policy.rpr")
SOURCE = SOURCE_PATH.read_text(encoding="utf-8")


class PonbleCombatPolicyTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE,
            str(SOURCE_PATH),
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_ponble_combat_policy(self) -> None:
        expected = ["PONBLE_COMBAT_POLICY_V1:PASS"]
        self.assertEqual(self._run("treewalk"), expected)
        self.assertEqual(self._run("vm"), expected)


if __name__ == "__main__":
    unittest.main()
