from __future__ import annotations

from pathlib import Path
import unittest

from reaper.runtime import Interpreter

ROOT = Path(__file__).resolve().parents[1]


class InfernalFoundationsTests(unittest.TestCase):
    def test_four_foundation_contracts_execute_in_reaper(self) -> None:
        source_path = ROOT / "examples" / "infernal_foundations_smoke.rpr"
        output: list[str] = []
        Interpreter(output=output.append).run(
            source_path.read_text(encoding="utf-8"),
            filename=str(source_path),
        )
        self.assertEqual(output, ["infernal foundations smoke checks passed"])


if __name__ == "__main__":
    unittest.main()
