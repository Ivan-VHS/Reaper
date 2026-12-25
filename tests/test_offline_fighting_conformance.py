from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter


class OfflineFightingConformanceTests(unittest.TestCase):
    def test_contract_matches_on_treewalk_and_vm(self) -> None:
        repo_root = Path(__file__).resolve().parents[1]
        source_path = repo_root / "tests" / "offline_fighting_conformance.rpr"
        source = source_path.read_text(encoding="utf-8")
        observed: dict[str, list[str]] = {}

        for engine in ("treewalk", "vm"):
            output: list[str] = []
            result = Interpreter(output=output.append).run(
                source,
                "tests/offline_fighting_conformance.rpr",
                engine=engine,
            )
            self.assertIsNone(result)
            observed[engine] = output

        expected = ["REAPER_OFFLINE_FIGHTING_V1:PASS"]
        self.assertEqual(observed["treewalk"], expected)
        self.assertEqual(observed["vm"], expected)


if __name__ == "__main__":
    unittest.main()
