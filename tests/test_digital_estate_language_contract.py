from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter

ROOT = Path(__file__).resolve().parents[1]
CONTRACT = (ROOT / "backend" / "digital_estate.v1.rpr").resolve()


class DigitalEstateLanguageContractTests(unittest.TestCase):
    def evaluate(self, expression: str) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "policy-check.rpr"
            source = (
                f'import "{CONTRACT.as_posix()}" as policy\n'
                f"emit {expression}\n"
            )
            entry.write_text(source, encoding="utf-8")
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
            return output

    def test_policy_contract_module_executes(self) -> None:
        self.assertTrue(self.evaluate('policy["DIGITAL_ESTATE_SCHEMA"]'))
        self.assertIn("REAPER_DIGITAL_ESTATE_POLICY_V1:PASS", self.evaluate('policy["DIGITAL_ESTATE_SCHEMA"]')[-1])

    def test_scope_and_capabilities_fail_closed(self) -> None:
        self.assertEqual(self.evaluate('policy["digital_estate_scope_valid"]("preservation", "file_archive")')[-1], "true")
        self.assertEqual(self.evaluate('policy["digital_estate_scope_valid"]("immortality", "file_archive")')[-1], "false")
        self.assertEqual(self.evaluate('policy["digital_estate_action_valid"]("network.egress")')[-1], "false")
        self.assertEqual(self.evaluate('policy["digital_estate_action_valid"]("response.draft")')[-1], "true")

    def test_persona_baseline_rejects_device_and_network_authority(self) -> None:
        self.assertEqual(self.evaluate('policy["digital_estate_persona_valid"]("archive.read_metadata", false, false, false, "deny", "not_claimed")')[-1], "true")
        self.assertEqual(self.evaluate('policy["digital_estate_persona_valid"]("device.control", false, false, false, "deny", "not_claimed")')[-1], "false")
        self.assertEqual(self.evaluate('policy["digital_estate_persona_valid"]("response.draft", true, false, false, "deny", "not_claimed")')[-1], "false")


if __name__ == "__main__":
    unittest.main()
