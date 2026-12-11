from __future__ import annotations

import io
import json
import unittest
from contextlib import redirect_stdout
from pathlib import Path

from reaper.cli import main


ROOT = Path(__file__).resolve().parents[1]


class EcosystemPortfolioTests(unittest.TestCase):
    def test_inventory_is_internally_consistent(self) -> None:
        inventory = json.loads(
            (ROOT / "reaper_ecosystem" / "source_inventory.v1.json").read_text(encoding="utf-8")
        )
        rows = inventory["repositories"]
        self.assertEqual(len(rows), 9)
        self.assertEqual(sum(row["tracked_files"] for row in rows), 8960)
        self.assertEqual(sum(row["source_files"] for row in rows), 4134)
        self.assertEqual(sum(row["reaper_files"] for row in rows), 1098)
        for row in rows:
            self.assertEqual(
                sum(row["languages"].values()),
                row["source_files"],
                row["repository"],
            )
            self.assertEqual(
                row["languages"].get("Reaper", 0),
                row["reaper_files"],
                row["repository"],
            )

    def test_portfolio_executes_through_reference_runtime(self) -> None:
        source = ROOT / "examples" / "ecosystem_portfolio_smoke.rpr"
        output = io.StringIO()
        with redirect_stdout(output):
            status = main([str(source)])
        self.assertEqual(status, 0)
        self.assertIn("REAPER_ECOSYSTEM_PORTFOLIO_V1:PASS", output.getvalue())


if __name__ == "__main__":
    unittest.main()
