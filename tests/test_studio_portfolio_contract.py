from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class StudioPortfolioContractTests(unittest.TestCase):
    def test_reaper_native_portfolio_registry(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        program = repository / "applications" / "studio_experience" / "portfolio_checks.rpr"
        output: list[str] = []

        Interpreter(output=output.append).run(program.read_text(encoding="utf-8"), str(program))

        self.assertEqual(output, ["REAPER_STUDIO_PORTFOLIO_OK"])


if __name__ == "__main__":
    unittest.main()
