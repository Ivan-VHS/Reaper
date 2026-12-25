from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from scripts.architecture_consolidation_audit import audit_register


class ArchitectureConsolidationAuditTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        register = self.root / ".vhs" / "architecture-consolidation-100.v1.json"
        register.parent.mkdir(parents=True)
        self.document = {
            "schema": "vhs.architecture-consolidation-100.v1",
            "version": "1.0.0",
            "repository": "example/project",
            "assessment": {"assessed_entries": 100, "verified_count": 0, "ready": False},
            "threshold": {"minimum_closed": 80},
            "entries": [],
        }
        for number in range(1, 101):
            self.document["entries"].append({
                "number": number,
                "group": "Core",
                "title": f"Item {number}",
                "acceptance": "Observable, bounded behavior with negative tests.",
                "id": f"{number:03d}-item-{number}",
                "applicability": "required",
                "status": "not_assessed",
                "evidence": [],
                "analog": "",
                "next_action": "Inspect implementation and tests.",
            })
        register.write_text(json.dumps(self.document), encoding="utf-8")
        self.register = register

    def tearDown(self) -> None:
        self.temp.cleanup()

    def save(self) -> None:
        self.register.write_text(json.dumps(self.document), encoding="utf-8")

    def test_valid_open_register_is_structurally_valid_but_not_ready(self) -> None:
        report = audit_register(self.root, "example/project")
        self.assertTrue(report["ok"])
        self.assertFalse(report["ready"])
        self.assertEqual(report["closed_count"], 0)
        self.assertEqual(report["entries"], 100)

    def test_closed_status_requires_existing_evidence_file(self) -> None:
        evidence = self.root / "tests" / "test_core.py"
        evidence.parent.mkdir()
        evidence.write_text("# tested", encoding="utf-8")
        self.document["entries"][0]["status"] = "verified"
        self.document["entries"][0]["evidence"] = ["tests/test_core.py"]
        self.document["assessment"]["verified_count"] = 1
        self.save()
        report = audit_register(self.root, "example/project")
        self.assertTrue(report["ok"])
        self.assertEqual(report["closed_count"], 1)
        self.assertFalse(report["ready"])

    def test_missing_verified_evidence_is_an_error(self) -> None:
        self.document["entries"][0]["status"] = "verified"
        self.document["assessment"]["verified_count"] = 1
        self.save()
        report = audit_register(self.root)
        self.assertFalse(report["ok"])
        self.assertTrue(any("without evidence" in item for item in report["errors"]))

    def test_path_traversal_is_rejected(self) -> None:
        self.document["entries"][0]["evidence"] = ["../../outside.txt"]
        self.save()
        report = audit_register(self.root)
        self.assertFalse(report["ok"])
        self.assertTrue(any("unsafe path" in item for item in report["errors"]))

    def test_duplicate_numbers_and_ids_are_rejected(self) -> None:
        self.document["entries"][1]["number"] = 1
        self.document["entries"][1]["id"] = self.document["entries"][0]["id"]
        self.save()
        report = audit_register(self.root)
        self.assertFalse(report["ok"])
        self.assertTrue(any("duplicate entry numbers" in item for item in report["errors"]))
        self.assertTrue(any("duplicate entry ids" in item for item in report["errors"]))

    def test_not_applicable_with_analog_requires_explanation(self) -> None:
        item = self.document["entries"][0]
        item["status"] = "not_applicable"
        item["applicability"] = "not_applicable_with_analog"
        self.save()
        report = audit_register(self.root)
        self.assertFalse(report["ok"])
        self.assertTrue(any("requires a non-empty domain analog" in item for item in report["errors"]))

    def test_metadata_counts_must_match_actual_statuses(self) -> None:
        self.document["assessment"]["verified_count"] = 20
        self.document["assessment"]["ready"] = True
        self.save()
        report = audit_register(self.root)
        self.assertFalse(report["ok"])
        self.assertTrue(any("verified_count" in item for item in report["errors"]))
        self.assertTrue(any("assessment.ready" in item for item in report["errors"]))

    def test_threshold_controls_readiness_without_falsely_closing_items(self) -> None:
        for item in self.document["entries"][:80]:
            item["status"] = "verified_analog"
            item["evidence"] = ["tests/test_core.py"]
        tests = self.root / "tests"
        tests.mkdir()
        (tests / "test_core.py").write_text("# tested", encoding="utf-8")
        self.document["assessment"]["verified_count"] = 80
        self.document["assessment"]["ready"] = True
        self.save()
        report = audit_register(self.root)
        self.assertTrue(report["ok"])
        self.assertTrue(report["ready"])
        self.assertEqual(report["closed_count"], 80)


if __name__ == "__main__":
    unittest.main()
