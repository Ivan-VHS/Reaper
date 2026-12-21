from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter

ROOT = Path(__file__).resolve().parents[1]
RPR_DIR = ROOT / "applications" / "repo_forge" / "rpr"


class RepoForgePolicyTests(unittest.TestCase):
    def run_policy(self, filename: str) -> list[str]:
        path = RPR_DIR / filename
        output: list[str] = []
        Interpreter(output=output.append).run(path.read_text(encoding="utf-8"), str(path))
        return output

    def test_each_policy_module_parses_and_loads(self) -> None:
        expected = {
            "atlas.rpr": "REPO_FORGE_ATLAS_READY",
            "docs_doctor.rpr": "REPO_FORGE_DOCS_DOCTOR_READY",
            "proofbench.rpr": "REPO_FORGE_PROOFBENCH_READY",
            "pathway.rpr": "REPO_FORGE_PATHWAY_READY",
            "release_bench.rpr": "REPO_FORGE_RELEASE_BENCH_READY",
        }
        for filename, marker in expected.items():
            with self.subTest(module=filename):
                self.assertIn(marker, self.run_policy(filename))

    def test_twenty_four_policy_scenarios_pass(self) -> None:
        output = self.run_policy("checks.rpr")
        passed = [line for line in output if line.startswith("PASS ")]
        failed = [line for line in output if line.startswith("FAIL ")]
        self.assertEqual(len(passed), 24)
        self.assertEqual(failed, [])


if __name__ == "__main__":
    unittest.main()
