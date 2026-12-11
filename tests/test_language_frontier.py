from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class LanguageFrontierTests(unittest.TestCase):
    def test_reaper_language_frontier_contracts(self) -> None:
        program = Path(__file__).resolve().parents[1] / "selfhost/language_frontier_tests.rpr"
        output: list[str] = []
        Interpreter(output=output.append).run(
            program.read_text(encoding="utf-8"),
            str(program),
        )
        self.assertEqual(output, ["SELFHOST_LANGUAGE_FRONTIER_OK"])


if __name__ == "__main__":
    unittest.main()
