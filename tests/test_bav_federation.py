from __future__ import annotations

import hashlib
import json
import tempfile
import unittest
from pathlib import Path

from reaper.bav import (
    BAVError,
    load_endpoint_report,
    merge_federated_report,
    merge_reports,
)


def repository_report(*, verdict: str = "clear", risk: int = 0) -> dict:
    findings = []
    if verdict == "blocked":
        findings.append({
            "rule_id": "TEST-BLOCK",
            "severity": "critical",
            "enforcement": "block",
            "path": "src/blocked.py",
            "line": 1,
            "message": "blocked by test fixture",
        })
    return merge_reports(
        {"verdict": verdict, "risk_score": risk, "findings": findings,
         "policy": {"rules_total": 66}, "scan": {}},
        {"verdict": "clear", "risk_score": 0, "findings": [],
         "policy": {"rules_total": 8}, "scan": {}},
        Path("/repo"),
    )


def endpoint_payload(**changes) -> dict:
    report = {
        "schema": "beelzebub.scan-report.v1",
        "target": "/mnt/host",
        "files_scanned": 42,
        "bytes_scanned": 65536,
        "skipped": 0,
        "failures": 0,
        "cancelled": False,
        "duration_ms": 123,
        "findings": [],
    }
    report.update(changes)
    return report


class BAVEndpointReportTests(unittest.TestCase):
    def write_report(self, root: Path, report: dict) -> Path:
        destination = root / "endpoint-report.json"
        destination.write_text(
            json.dumps(report, ensure_ascii=False),
            encoding="utf-8",
        )
        return destination

    def test_valid_flat_dak_v1_report_is_loaded_and_hashed(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            raw = endpoint_payload()
            path = self.write_report(root, raw)
            parsed = load_endpoint_report(path)
            self.assertTrue(parsed["complete"])
            self.assertEqual(parsed["files_scanned"], 42)
            expected = hashlib.sha256(path.read_bytes()).hexdigest()
            self.assertEqual(parsed["report_sha256"], expected)

    def test_incomplete_scan_is_not_promoted_to_clear(self) -> None:
        for changes in (
            {"skipped": 1},
            {"failures": 1},
            {"cancelled": True},
        ):
            with self.subTest(changes=changes), tempfile.TemporaryDirectory() as temporary:
                path = self.write_report(Path(temporary), endpoint_payload(**changes))
                parsed = load_endpoint_report(path)
                merged = merge_federated_report(repository_report(), parsed)
                self.assertEqual(merged["schema"], "bav.federated.security.report.v2")
                self.assertEqual(merged["components"]["dak_endpoint"]["verdict"], "unknown")
                self.assertEqual(merged["verdict"], "unknown")

    def test_clean_complete_endpoint_is_the_only_new_clear_path(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            parsed = load_endpoint_report(
                self.write_report(Path(temporary), endpoint_payload())
            )
            merged = merge_federated_report(repository_report(), parsed)
            self.assertEqual(merged["verdict"], "clear")
            self.assertEqual(merged["components"]["dak_endpoint"]["verdict"], "clear")
            self.assertFalse(merged["components"]["dak_endpoint"]["kernel_enforcement"])
            self.assertFalse(merged["components"]["dak_endpoint"]["on_access_interception"])

    def test_endpoint_detection_remains_review_and_preserves_file_evidence(self) -> None:
        finding = {
            "rule_id": "BAV-E-201",
            "path": "/mnt/host/sample.exe",
            "sha256": "a" * 64,
            "name": "Writable executable PE section",
            "severity": "SUSPICIOUS",
            "reason": "section is writable and executable",
            "size": 2048,
        }
        with tempfile.TemporaryDirectory() as temporary:
            report = endpoint_payload(findings=[finding])
            parsed = load_endpoint_report(self.write_report(Path(temporary), report))
            merged = merge_federated_report(repository_report(), parsed)
            self.assertEqual(merged["verdict"], "review")
            endpoint_finding = next(
                item for item in merged["findings"]
                if item["component"] == "dak_endpoint"
            )
            self.assertEqual(endpoint_finding["rule_id"], "BAV-E-201")
            self.assertEqual(endpoint_finding["severity"], "medium")
            self.assertEqual(endpoint_finding["enforcement"], "review")
            self.assertIsNone(endpoint_finding["line"])
            self.assertEqual(endpoint_finding["sha256"], "a" * 64)
            self.assertNotIn("blocked", (merged["verdict"], endpoint_finding["enforcement"]))

    def test_blocked_repository_finding_keeps_precedence(self) -> None:
        finding = {
            "rule_id": "BAV-E-001",
            "path": "/mnt/host/eicar.com",
            "sha256": "b" * 64,
            "name": "EICAR test file",
            "severity": "HIGH",
            "reason": "EICAR marker",
            "size": 68,
        }
        blocked = repository_report(verdict="blocked", risk=100)
        with tempfile.TemporaryDirectory() as temporary:
            parsed = load_endpoint_report(
                self.write_report(Path(temporary), endpoint_payload(findings=[finding]))
            )
            merged = merge_federated_report(blocked, parsed)
            self.assertEqual(merged["verdict"], "blocked")
            self.assertEqual(merged["findings_count"], 1)

    def test_legacy_report_remains_v1_without_endpoint_argument(self) -> None:
        original = repository_report()
        merged = merge_federated_report(original, None)
        self.assertEqual(merged, original)
        self.assertEqual(merged["schema"], "bav.security.report.v1")

    def test_rejects_bad_schema_counters_and_finding_provenance(self) -> None:
        cases = (
            {"schema": "beelzebub.scan-report.v2"},
            {"files_scanned": True},
            {"bytes_scanned": -1},
            {"files_scanned": 100001},
            {"cancelled": "false"},
            {"findings": [{"rule_id": "bad"}]},
            {"findings": [{
                "rule_id": "BAV-E-001", "path": "x", "sha256": "A" * 64,
                "name": "sample", "severity": "HIGH", "reason": "reason", "size": 1,
            }]},
            {"findings": [{
                "rule_id": "BAV-E-001", "path": "x", "sha256": "a" * 64,
                "name": "sample", "severity": "BLOCK", "reason": "reason", "size": 1,
            }]},
        )
        for changes in cases:
            with self.subTest(changes=changes), tempfile.TemporaryDirectory() as temporary:
                path = self.write_report(Path(temporary), endpoint_payload(**changes))
                with self.assertRaises(BAVError):
                    load_endpoint_report(path)

    def test_rejects_symlink_and_oversized_report(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            real = self.write_report(root, endpoint_payload())
            link = root / "symlink.json"
            try:
                link.symlink_to(real)
            except (OSError, NotImplementedError):
                self.skipTest("file symlinks are unavailable")
            with self.assertRaises(BAVError):
                load_endpoint_report(link)

            oversized = root / "oversized.json"
            oversized.write_bytes(b" " * (16 * 1024 * 1024 + 1))
            with self.assertRaises(BAVError):
                load_endpoint_report(oversized)


if __name__ == "__main__":
    unittest.main()
