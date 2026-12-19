from __future__ import annotations

import unittest

from reaper.bav import BAVError, evaluate_reaper_policy


def make_report(
    *,
    beelzebul: str = "clear",
    beelzebul_risk: int = 0,
    java_guard: str = "clear",
    java_guard_risk: int = 0,
    findings: list[dict] | None = None,
) -> dict:
    findings = findings or []
    return {
        "schema": "bav.security.report.v1",
        "scanner": {"name": "BAV", "version": "1.1.0"},
        "repository": "fixture",
        "verdict": "blocked" if "blocked" in (beelzebul, java_guard)
        else "review" if "review" in (beelzebul, java_guard) or findings
        else "clear",
        "risk_score": max(beelzebul_risk, java_guard_risk),
        "findings_count": len(findings),
        "findings": findings,
        "components": {
            "beelzebul": {
                "verdict": beelzebul,
                "risk_score": beelzebul_risk,
                "findings_count": 0,
                "rules_total": 66,
            },
            "java_guard": {
                "verdict": java_guard,
                "risk_score": java_guard_risk,
                "findings_count": 0,
                "rules_total": 8,
            },
        },
        "policy": {
            "canonical": "security/beelzebul.v1.json",
            "beelzebul_rules": 66,
            "java_guard_rules": 8,
            "secret_values_in_reports": False,
        },
        "scan": {
            "root": "fixture",
            "tracked_paths": 0,
            "text_files_scanned": 0,
            "bytes_scanned": 0,
            "read_only": True,
            "project_code_executed": False,
        },
    }


class ReaperBAVPolicyTests(unittest.TestCase):
    def test_clear_requires_all_engines_clear(self) -> None:
        self.assertEqual(evaluate_reaper_policy(make_report()), ("clear", 0, 0))

    def test_blocked_has_precedence_over_review(self) -> None:
        report = make_report(
            beelzebul="review",
            beelzebul_risk=12,
            java_guard="blocked",
            java_guard_risk=25,
        )
        self.assertEqual(evaluate_reaper_policy(report), ("blocked", 25, 0))

    def test_findings_cannot_be_hidden_by_clear_component_verdicts(self) -> None:
        finding = {
            "rule_id": "BAV-J-002",
            "severity": "high",
            "enforcement": "review",
            "path": "src/Runner.java",
            "line": 7,
            "message": "process execution requires review",
            "remediation": "review the process boundary",
            "component": "java_guard",
        }
        report = make_report(findings=[finding])
        self.assertEqual(evaluate_reaper_policy(report), ("review", 0, 1))

    def test_missing_required_engine_fails_closed(self) -> None:
        report = make_report()
        del report["components"]["java_guard"]
        with self.assertRaises(BAVError):
            evaluate_reaper_policy(report)

    def test_aggregate_risk_mismatch_fails_closed(self) -> None:
        report = make_report(beelzebul="review", beelzebul_risk=12)
        report["risk_score"] = 0
        with self.assertRaises(BAVError):
            evaluate_reaper_policy(report)

    def test_finding_count_mismatch_fails_closed(self) -> None:
        report = make_report()
        report["findings_count"] = 1
        with self.assertRaises(BAVError):
            evaluate_reaper_policy(report)


if __name__ == "__main__":
    unittest.main()
