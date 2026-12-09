from __future__ import annotations

import json
import subprocess
import sys
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CONFORMANCE = ROOT / "domains" / "content_suite" / "backend_records_conformance.rpr"
SCHEMA = ROOT / "schemas" / "reaper.content-suite-records.v1.schema.json"
PASS_MARKER = "CONTENT_SUITE_RECORDS:PASS"


class ContentSuiteBackendRecordTests(unittest.TestCase):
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

    def test_record_contract_parses_and_typechecks(self) -> None:
        result = self.run_reaper("--check")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_record_contract_passes_treewalk(self) -> None:
        result = self.run_reaper()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn(PASS_MARKER, result.stdout.splitlines())

    def test_record_contract_passes_bytecode_vm(self) -> None:
        result = self.run_reaper("--engine", "vm")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn(PASS_MARKER, result.stdout.splitlines())

    def test_shared_record_schema_defines_all_six_record_kinds(self) -> None:
        schema = json.loads(SCHEMA.read_text(encoding="utf-8"))
        self.assertEqual(schema["properties"]["schema"]["const"], "reaper.content-suite-records/v1")
        self.assertEqual(schema["properties"]["version"]["const"], 1)

        definitions = schema["$defs"]
        self.assertEqual(
            set(definitions) - {"record"},
            {"project", "asset", "operation", "job", "plugin", "snapshot"},
        )
        expected_lengths = {
            "project": 7,
            "asset": 10,
            "operation": 12,
            "job": 7,
            "plugin": 9,
            "snapshot": 7,
        }
        for name, length in expected_lengths.items():
            with self.subTest(record=name):
                value = definitions[name]["properties"]["value"]
                self.assertEqual(value["minItems"], length)
                self.assertEqual(value["maxItems"], length)
                self.assertEqual(len(value["prefixItems"]), length)
                self.assertIs(value["items"], False)


if __name__ == "__main__":
    unittest.main()
