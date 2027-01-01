from __future__ import annotations

import copy
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))

from tools.omni_repo import build_plan, load_json, validate_portfolio  # noqa: E402

MANIFEST_PATH = ROOT / "ecosystem" / "github_fleet.v1.json"


class OmniRepoPortfolioTests(unittest.TestCase):
    def setUp(self) -> None:
        self.manifest = load_json(MANIFEST_PATH)

    def test_complete_portfolio_passes(self) -> None:
        self.assertEqual(validate_portfolio(self.manifest), [])
        self.assertEqual(len(self.manifest["repositories"]), 13)

    def test_plan_generates_one_distinct_package_for_every_repository(self) -> None:
        plan = build_plan(
            self.manifest,
            task_id="omni-test-001",
            title="Example engineering task",
            summary="A task used to verify full-portfolio fan-out.",
            acceptance=["Each repository produces its own tested contribution."],
        )
        names = [item["repository"] for item in plan["work_packages"]]
        self.assertEqual(len(names), 13)
        self.assertEqual(len(names), len(set(names)))
        self.assertTrue(plan["participation_required"])
        for package in plan["work_packages"]:
            self.assertEqual(package["portfolio_count"], 13)
            self.assertTrue(package["task_translation"])
            self.assertGreaterEqual(len(package["deliverables"]), 5)

    def test_missing_repository_fails_closed(self) -> None:
        mutated = copy.deepcopy(self.manifest)
        mutated["repositories"].pop()
        self.assertTrue(any("roster mismatch" in error for error in validate_portfolio(mutated)))

    def test_missing_adapter_fails_closed(self) -> None:
        mutated = copy.deepcopy(self.manifest)
        del mutated["repositories"][0]["task_adapter"]
        self.assertTrue(any("task_adapter is required" in error for error in validate_portfolio(mutated)))

    def test_duplicate_repository_fails_closed(self) -> None:
        mutated = copy.deepcopy(self.manifest)
        mutated["repositories"].append(copy.deepcopy(mutated["repositories"][0]))
        self.assertTrue(any("duplicate repository" in error for error in validate_portfolio(mutated)))

    def test_invalid_task_id_is_rejected(self) -> None:
        with self.assertRaises(ValueError):
            build_plan(
                self.manifest,
                task_id="INVALID TASK",
                title="Task",
                summary="Summary",
                acceptance=[],
            )


if __name__ == "__main__":
    unittest.main()
