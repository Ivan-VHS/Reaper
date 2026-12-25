from __future__ import annotations

import io
import json
import unittest
from contextlib import redirect_stdout
from pathlib import Path

from reaper.cli import main


ROOT = Path(__file__).resolve().parents[1]
EXPECTED_REPOSITORIES = {
    "Ivan-VHS/Reaper",
    "Ivan-VHS/DAK",
    "Ivan-VHS/Pytyliki",
    "Ivan-VHS/OPlague",
    "Ivan-VHS/VentuSample",
    "Ivan-VHS/Kaskad",
    "Ivan-VHS/Ynifed",
    "Ivan-VHS/MEMENTO",
    "Ivan-VHS/SAM",
    "Ivan-VHS/Kungen",
}


class EcosystemPortfolioTests(unittest.TestCase):
    def test_inventory_is_internally_consistent(self) -> None:
        inventory = json.loads(
            (ROOT / "reaper_ecosystem" / "source_inventory.v1.json").read_text(encoding="utf-8")
        )
        rows = inventory["repositories"]
        self.assertEqual(len(rows), 10)
        self.assertEqual({row["repository"] for row in rows}, EXPECTED_REPOSITORIES)
        self.assertEqual(len({row["repository"] for row in rows}), len(rows))
        self.assertEqual(inventory["totals"]["tracked_files"], 17219)
        self.assertEqual(inventory["totals"]["recognized_source_files"], 8307)
        self.assertEqual(inventory["totals"]["reaper_source_files"], 3125)
        self.assertEqual(inventory["totals"]["non_reaper_source_files"], 5182)
        self.assertEqual(sum(row["tracked_files"] for row in rows), 17219)
        self.assertEqual(sum(row["source_files"] for row in rows), 8307)
        self.assertEqual(sum(row["reaper_files"] for row in rows), 3125)
        self.assertEqual(sum(row["non_reaper_source_files"] for row in rows), 5182)

        kungen = next(row for row in rows if row["repository"] == "Ivan-VHS/Kungen")
        self.assertEqual(
            kungen,
            {
                "repository": "Ivan-VHS/Kungen",
                "tracked_files": 534,
                "source_files": 102,
                "reaper_files": 73,
                "non_reaper_source_files": 29,
                "languages": {
                    "Shell": 3,
                    "Python": 25,
                    "Reaper": 73,
                    "JavaScript": 1,
                },
            },
        )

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
            self.assertEqual(
                row["non_reaper_source_files"],
                row["source_files"] - row["reaper_files"],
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
