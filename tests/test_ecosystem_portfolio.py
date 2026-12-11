from __future__ import annotations

import io
import unittest
from contextlib import redirect_stdout
from pathlib import Path

from reaper.cli import main


ROOT = Path(__file__).resolve().parents[1]


class EcosystemPortfolioTests(unittest.TestCase):
    def test_portfolio_executes_through_reference_runtime(self) -> None:
        source = ROOT / "examples" / "ecosystem_portfolio_smoke.rpr"
        output = io.StringIO()
        with redirect_stdout(output):
            status = main([str(source)])
        self.assertEqual(status, 0)
        self.assertIn("REAPER_ECOSYSTEM_PORTFOLIO_V1:PASS", output.getvalue())


if __name__ == "__main__":
    unittest.main()
