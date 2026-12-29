from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class Legacy01CompatibilityTests(unittest.TestCase):
    def test_migrated_source_fixture_runs_in_both_engines(self) -> None:
        path = Path(__file__).with_name("legacy_0_1_compatibility.rpr")
        source = path.read_text(encoding="utf-8")

        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                output: list[str] = []
                Interpreter(output=output.append).run(
                    source, filename=str(path), engine=engine
                )
                self.assertEqual(output, ["REAPER_0_1_COMPATIBILITY:PASS"])


if __name__ == "__main__":
    unittest.main()
