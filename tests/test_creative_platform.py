from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter


ROOT = Path(__file__).resolve().parents[1]
FIXTURE = ROOT / "tests" / "creative_platform.rpr"


class CreativePlatformContractTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        source = FIXTURE.read_text(encoding="utf-8")
        result = Interpreter(output=output.append).run(
            source,
            str(FIXTURE),
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_share_the_creative_platform_contract(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        self.assertEqual(treewalk, ["creative-platform:10"])
        self.assertEqual(vm, treewalk)


if __name__ == "__main__":
    unittest.main()
