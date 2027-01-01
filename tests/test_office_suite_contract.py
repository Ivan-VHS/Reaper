from __future__ import annotations

import json
import subprocess
import sys
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CONFORMANCE = ROOT / "domains" / "office_suite" / "conformance.rpr"
SCHEMA = ROOT / "schemas" / "reaper.office-suite.v1.schema.json"
README = ROOT / "domains" / "office_suite" / "README.md"
PASS_MARKER = "OFFICE_SUITE_CONTRACT:PASS"
EXPECTED_MODULES = ["writer", "sheets", "slides", "pdf", "forms", "notes", "automation", "collaboration"]


class OfficeSuiteContractTests(unittest.TestCase):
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

    def test_contract_passes_treewalk_runtime(self) -> None:
        result = self.run_reaper()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn(PASS_MARKER, result.stdout.splitlines())

    def test_contract_passes_bytecode_vm(self) -> None:
        result = self.run_reaper("--engine", "vm")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn(PASS_MARKER, result.stdout.splitlines())

    def test_schema_has_stable_module_ids_and_explicit_maturity(self) -> None:
        schema = json.loads(SCHEMA.read_text(encoding="utf-8"))
        self.assertEqual(schema["properties"]["schema"]["const"], "reaper.office-suite/v1")
        self.assertEqual(schema["properties"]["version"]["const"], 1)
        modules = schema["properties"]["modules"]
        self.assertEqual((modules["minItems"], modules["maxItems"]), (8, 8))
        module = modules["items"]
        self.assertEqual(module["properties"]["id"]["enum"], EXPECTED_MODULES)
        self.assertIn("planned", module["properties"]["maturity"]["enum"])
        self.assertIn("blocked", module["properties"]["maturity"]["enum"])
        self.assertEqual(schema["properties"]["audio_owner"]["const"], "VentuSample")

    def test_release_document_does_not_claim_unimplemented_parity(self) -> None:
        readme = README.read_text(encoding="utf-8")
        self.assertIn("not a complete office implementation", readme)
        self.assertIn("DOCX/ODT/XLSX/ODS/PPTX/ODP engines", readme)
        self.assertIn("Collaboration", readme)
        self.assertIn("VentuSample", readme)


if __name__ == "__main__":
    unittest.main()
