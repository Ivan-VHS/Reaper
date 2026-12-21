from __future__ import annotations

import json
import subprocess
import sys
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CONFORMANCE = ROOT / "domains" / "content_suite" / "feature_matrix_conformance.rpr"
SCHEMA = ROOT / "schemas" / "reaper.content-suite-feature-matrix.v1.schema.json"
PASS_MARKER = "CONTENT_SUITE_FEATURE_MATRIX:PASS"


class ContentSuiteFeatureMatrixTests(unittest.TestCase):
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

    def test_feature_matrix_parses_and_typechecks(self) -> None:
        result = self.run_reaper("--check")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_feature_matrix_passes_treewalk(self) -> None:
        result = self.run_reaper()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn(PASS_MARKER, result.stdout.splitlines())

    def test_feature_matrix_passes_bytecode_vm(self) -> None:
        result = self.run_reaper("--engine", "vm")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn(PASS_MARKER, result.stdout.splitlines())

    def test_schema_pins_all_59_tool_records(self) -> None:
        schema = json.loads(SCHEMA.read_text(encoding="utf-8"))
        self.assertEqual(schema["properties"]["schema"]["const"], "reaper.content-suite-feature-matrix/v1")
        self.assertEqual(schema["properties"]["version"]["const"], 1)
        tools = schema["properties"]["tools"]
        self.assertEqual(tools["minItems"], 59)
        self.assertEqual(tools["maxItems"], 59)
        record = schema["$defs"]["tool"]
        self.assertEqual(record["minItems"], 3)
        self.assertEqual(record["maxItems"], 3)
        self.assertEqual(len(record["prefixItems"]), 3)
        self.assertIs(record["items"], False)


if __name__ == "__main__":
    unittest.main()
