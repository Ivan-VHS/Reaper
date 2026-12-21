from __future__ import annotations
import copy
import hashlib
import json
import subprocess
import tempfile
import unittest
from pathlib import Path

from reaper.improvement_review import (
    ImprovementReviewError, load_proposal, review_proposal,
    verify_proposal_against_root,
)


class ImprovementReviewTests(unittest.TestCase):
    def valid(self):
        digest = hashlib.sha256(b"base").hexdigest()
        return {
            "schema": "reaper.improvement-proposal.v1",
            "proposal_id": "compiler.null-checks.v1",
            "title": "Add a checked null boundary",
            "problem": "Null input crosses a conversion boundary unchecked.",
            "expected_behavior": "Reject null with a stable diagnostic and preserve input state.",
            "evidence": [{"path": "reaper/conversion.py", "sha256": digest, "observation": "Optional input is not checked."}],
            "scope": {"files": ["reaper/conversion.py"], "max_files": 1, "max_seconds": 60, "max_retries": 1, "effects": []},
            "reasoning": {"hypothesis": "A guard at the conversion boundary prevents invalid state.", "alternatives": ["Reject in parser"], "counter_evidence": ["Callers may already guarantee non-null."], "confidence": "medium"},
            "cost": {"complexity": "same", "rationale": "One branch makes the invariant explicit.", "performance_claim": False, "benchmark": None},
            "compatibility": {"status": "unchanged", "interfaces": ["conversion API"], "notes": "No signature changes."},
            "verification": {"test_ids": ["conversion.null.negative"], "negative_tests": True, "boundary_tests": True, "backends": ["python-reference"]},
            "provenance": {"base_commit": "a" * 40, "source_digests": [{"path": "reaper/conversion.py", "sha256": digest}]},
            "rollback": "Revert the isolated commit and rerun conversion conformance tests.",
        }

    def test_valid_proposal_is_for_human_review_only(self):
        report = review_proposal(self.valid())
        self.assertEqual(report["verdict"], "ready_for_human_review")
        self.assertTrue(report["accepted_for_human_review"])
        self.assertFalse(report["automatic_apply"])
        self.assertFalse(report["automatic_merge"])

    def test_missing_expected_behavior_blocks_white_lens(self):
        proposal = self.valid()
        del proposal["expected_behavior"]
        report = review_proposal(proposal)
        self.assertEqual(report["verdict"], "blocked")
        self.assertEqual(report["lenses"][0]["status"], "blocked")

    def test_red_lens_requires_counter_evidence(self):
        proposal = self.valid()
        proposal["reasoning"]["counter_evidence"] = []
        self.assertEqual(review_proposal(proposal)["lenses"][1]["status"], "blocked")

    def test_high_confidence_requires_two_evidence_records(self):
        proposal = self.valid()
        proposal["reasoning"]["confidence"] = "high"
        codes = {item["code"] for item in review_proposal(proposal)["findings"]}
        self.assertIn("RPR-IMP-0106", codes)

    def test_performance_claim_requires_three_sample_benchmark(self):
        proposal = self.valid()
        proposal["cost"].update(performance_claim=True, benchmark={
            "workload_id": "parse-v1", "environment": "CI linux x64",
            "baseline_ms": 4, "candidate_ms": 3, "samples": 2,
        })
        codes = {item["code"] for item in review_proposal(proposal)["findings"]}
        self.assertIn("RPR-IMP-0208", codes)

    def test_path_traversal_is_blocked(self):
        proposal = self.valid()
        proposal["scope"]["files"] = ["../outside.py"]
        self.assertEqual(review_proposal(proposal)["lenses"][0]["status"], "blocked")

    def test_every_changed_file_requires_base_digest(self):
        proposal = self.valid()
        proposal["provenance"]["source_digests"] = []
        codes = {item["code"] for item in review_proposal(proposal)["findings"]}
        self.assertIn("RPR-IMP-0308", codes)

    def test_unknown_complexity_is_warning_not_false_pass(self):
        proposal = self.valid()
        proposal["cost"]["complexity"] = "unknown"
        report = review_proposal(proposal)
        self.assertEqual(report["verdict"], "review_required")
        self.assertEqual(report["summary"]["warnings"], 1)

    def test_malformed_enum_values_fail_closed_without_exception(self):
        for field_path in (("reasoning", "confidence"), ("cost", "complexity"), ("compatibility", "status")):
            proposal = self.valid()
            proposal[field_path[0]][field_path[1]] = []
            self.assertEqual(review_proposal(proposal)["verdict"], "blocked")

    def test_unknown_contract_fields_are_rejected(self):
        proposal = self.valid()
        proposal["unreviewed_extension"] = True
        codes = {item["code"] for item in review_proposal(proposal)["findings"]}
        self.assertIn("RPR-IMP-0000", codes)

    def test_review_does_not_mutate_input(self):
        proposal = self.valid()
        before = copy.deepcopy(proposal)
        review_proposal(proposal)
        self.assertEqual(proposal, before)

    def test_duplicate_json_keys_are_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "proposal.json"
            path.write_text('{"schema":1,"schema":2}', encoding="utf-8")
            with self.assertRaises(ImprovementReviewError):
                load_proposal(path)

    def test_repository_verification_checks_head_and_hash(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            (root / "sample.py").write_bytes(b"base")
            subprocess.run(["git", "-C", str(root), "-c", "user.name=Test",
                            "-c", "user.email=test@example.invalid", "add", "sample.py"], check=True)
            subprocess.run(["git", "-C", str(root), "-c", "user.name=Test",
                            "-c", "user.email=test@example.invalid", "commit", "-qm", "base"], check=True)
            head = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
            proposal = self.valid()
            proposal["provenance"] = {"base_commit": head, "source_digests": [
                {"path": "sample.py", "sha256": hashlib.sha256(b"base").hexdigest()}]}
            self.assertEqual(verify_proposal_against_root(proposal, root)["status"], "verified")
            (root / "sample.py").write_bytes(b"changed")
            self.assertEqual(verify_proposal_against_root(proposal, root)["status"], "blocked")


if __name__ == "__main__":
    unittest.main()
