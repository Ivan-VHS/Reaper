from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter

ROOT = Path(__file__).resolve().parents[1]
CONTRACT = (ROOT / "backend" / "life_continuity.v1.rpr").resolve()


class LifeContinuityLanguageContractTests(unittest.TestCase):
    def evaluate(self, expression: str) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "lco-check.rpr"
            source = (
                f'import "{CONTRACT.as_posix()}" as lco\n'
                f"emit {expression}\n"
            )
            entry.write_text(source, encoding="utf-8")
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
            return output

    def test_lco_contract_executes_and_exports_stage_order(self) -> None:
        output = self.evaluate('lco["LCO_WORKFLOW_SCHEMA"]')
        self.assertIn("REAPER_LCO_CP_WORKFLOW_V1:PASS", output)
        self.assertEqual(output[-1], "reaper.life-continuity-workflow/v1")

    def test_sasv_status_is_protocol_scoped_and_fail_closed(self) -> None:
        self.assertEqual(self.evaluate('lco["lco_sasv_verdict_valid"]("PASS", lco["LCO_SASV_SCOPE"], true, true, true, false)')[-1], "true")
        self.assertEqual(self.evaluate('lco["lco_sasv_verdict_valid"]("PASS", lco["LCO_SASV_SCOPE"], false, true, true, false)')[-1], "false")
        self.assertEqual(self.evaluate('lco["lco_sasv_verdict_valid"]("INDETERMINATE", lco["LCO_SASV_SCOPE"], false, true, true, false)')[-1], "true")
        self.assertEqual(self.evaluate('lco["lco_sasv_verdict_valid"]("PASS", "clinical_authorization", true, true, true, false)')[-1], "false")

    def test_actuation_and_human_enrollment_are_forbidden(self) -> None:
        for action in ("cryogenic.control", "sensor.write", "human.enroll", "device.control"):
            with self.subTest(action=action):
                self.assertEqual(self.evaluate(f'lco["lco_action_valid"]("{action}")')[-1], "false")
        self.assertEqual(self.evaluate('lco["lco_action_valid"]("observation.query")')[-1], "true")

if __name__ == "__main__":
    unittest.main()
