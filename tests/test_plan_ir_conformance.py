from __future__ import annotations

import copy
import json
import unittest
from pathlib import Path

from reaper.plan_ir import PlanIRValidationError, canonical_plan_bytes, validate_plan


ROOT = Path(__file__).resolve().parents[1]
CORPUS = ROOT / "conformance" / "plan-ir"
MANIFEST = CORPUS / "manifest.v1.json"


class PlanIRConformanceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
        if cls.manifest.get("schema") != "reaper.plan-ir-conformance/v1":
            raise AssertionError("unexpected Plan IR corpus schema")

    def test_every_manifest_case(self) -> None:
        seen: set[str] = set()
        for case in self.manifest["cases"]:
            with self.subTest(case=case["id"]):
                self.assertNotIn(case["id"], seen)
                seen.add(case["id"])
                payload = json.loads((CORPUS / case["file"]).read_text(encoding="utf-8"))
                if case["expected"] == "valid":
                    self.assertEqual(validate_plan(payload), tuple(case["topological_order"]))
                else:
                    with self.assertRaises(PlanIRValidationError) as raised:
                        validate_plan(payload)
                    self.assertEqual(raised.exception.code, case["error_code"])

    def test_topological_order_is_stable(self) -> None:
        payload = json.loads((CORPUS / "valid-release-plan.json").read_text(encoding="utf-8"))
        first = validate_plan(payload)
        for _ in range(20):
            self.assertEqual(validate_plan(copy.deepcopy(payload)), first)
        self.assertEqual(first, ("inspect-source", "verify-pytyliki-abi", "release-policy", "admit-release", "emit-report"))

    def test_canonical_serialization_is_repeatable(self) -> None:
        payload = json.loads((CORPUS / "valid-release-plan.json").read_text(encoding="utf-8"))
        expected = canonical_plan_bytes(payload)
        for _ in range(20):
            self.assertEqual(canonical_plan_bytes(copy.deepcopy(payload)), expected)

    def test_boolean_is_not_accepted_as_integer_budget(self) -> None:
        payload = json.loads((CORPUS / "valid-release-plan.json").read_text(encoding="utf-8"))
        payload["budgets"]["max_steps"] = True
        with self.assertRaises(PlanIRValidationError) as raised:
            validate_plan(payload)
        self.assertEqual(raised.exception.code, "RPR-PLAN-0005")

    def test_unknown_fields_are_rejected_at_each_contract_boundary(self) -> None:
        payload = json.loads((CORPUS / "valid-release-plan.json").read_text(encoding="utf-8"))
        payload["surprise"] = "ignored fields are not v1"
        with self.assertRaises(PlanIRValidationError) as raised:
            validate_plan(payload)
        self.assertEqual(raised.exception.code, "RPR-PLAN-0001")

        payload = json.loads((CORPUS / "valid-release-plan.json").read_text(encoding="utf-8"))
        payload["nodes"][0]["cost"]["hidden"] = 1
        with self.assertRaises(PlanIRValidationError) as raised:
            validate_plan(payload)
        self.assertEqual(raised.exception.code, "RPR-PLAN-0005")



if __name__ == "__main__":
    unittest.main()
