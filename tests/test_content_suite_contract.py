from __future__ import annotations

import json
import subprocess
import sys
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CONFORMANCE = ROOT / "domains" / "content_suite" / "conformance.rpr"
SCHEMA = ROOT / "schemas" / "reaper.content-suite.v1.schema.json"
PASS_MARKER = "CONTENT_SUITE_CONTRACT:PASS"
EXPECTED_APP_IDS = ["publish", "visual", "audio", "motion", "foundry"]


class ContentSuiteContractTests(unittest.TestCase):
    def run_reaper(self, *arguments: str) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [sys.executable, "-m", "reaper", *arguments, str(CONFORMANCE)],
            cwd=ROOT,
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=30,
        )

    def test_contract_parses_and_typechecks(self) -> None:
        result = self.run_reaper("--check")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_catalog_passes_treewalk_runtime(self) -> None:
        result = self.run_reaper()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn(PASS_MARKER, result.stdout.splitlines())

    def test_catalog_passes_bytecode_vm(self) -> None:
        result = self.run_reaper("--engine", "vm")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn(PASS_MARKER, result.stdout.splitlines())

    def test_wire_schema_is_versioned_and_matches_catalog_ids(self) -> None:
        schema = json.loads(SCHEMA.read_text(encoding="utf-8"))
        self.assertEqual(schema["properties"]["schema"]["const"], "reaper.content-suite/v1")
        self.assertEqual(schema["properties"]["version"]["const"], 1)

        applications = schema["properties"]["applications"]
        self.assertEqual(applications["minItems"], len(EXPECTED_APP_IDS))
        self.assertEqual(applications["maxItems"], len(EXPECTED_APP_IDS))

        record = schema["$defs"]["application"]
        self.assertEqual(record["minItems"], 7)
        self.assertEqual(record["maxItems"], 7)
        self.assertEqual(record["prefixItems"][0]["enum"], EXPECTED_APP_IDS)
        self.assertEqual(record["items"], False)


if __name__ == "__main__":
    unittest.main()
