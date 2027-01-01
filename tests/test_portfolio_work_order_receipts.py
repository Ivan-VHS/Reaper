from __future__ import annotations

import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "portfolio_work_order_gate", ROOT / "tools" / "portfolio_work_order_gate.py"
)
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(MODULE)


def make_row():
    commit = "a" * 40
    path = "schemas/example.v1.schema.json"
    return {
        "repository": "Ivan-VHS/Example",
        "task_id": "2027-01-01-duck-zero-na-portfolio-gate",
        "role": "Versioned contract owner for the affected domain.",
        "contribution": "Add a real contract boundary and a deterministic verification receipt for this task.",
        "deliverables": [path, ".portfolio/task.json"],
        "evidence": f"Artifact commit {commit}; required-field contract checks passed.",
        "verification": {
            "source_commit": commit,
            "branch": "feat/2027-01-01-duck-zero-na-portfolio-gate",
            "checks": [{
                "name": "contract assertions",
                "command": "python3 -m unittest discover -s tests -p test_portfolio_work_order_receipts.py -v",
                "result": "passed",
            }],
        },
        "status": "implemented",
    }


def make_remote(row):
    return {
        "schema_version": 1,
        "task_id": row["task_id"],
        "repository": row["repository"],
        "contribution": row["contribution"],
        "deliverables": ["schemas/example.v1.schema.json"],
        "evidence": row["evidence"],
        "verification": dict(row["verification"], portfolio_gate="pending"),
        "status": "implemented",
    }


class PortfolioWorkOrderReceiptTests(unittest.TestCase):
    def test_accepts_complete_row(self):
        self.assertEqual([], MODULE.validate_row_receipt(make_row(), "2027-01-01-duck-zero-na-portfolio-gate"))

    def test_rejects_task_id_mismatch(self):
        row = make_row()
        row["task_id"] = "2027-01-01-another-task"
        self.assertTrue(any("task_id" in item for item in MODULE.validate_row_receipt(row, "2027-01-01-duck-zero-na-portfolio-gate")))

    def test_rejects_missing_artifact_commit_in_evidence(self):
        row = make_row()
        row["evidence"] = "The contract exists and basic checks passed for this task."
        self.assertTrue(any("evidence must contain" in item for item in MODULE.validate_row_receipt(row, row["task_id"])))

    def test_rejects_unpassed_check(self):
        row = make_row()
        row["verification"]["checks"][0]["result"] = "pending"
        self.assertTrue(any("is not passed" in item for item in MODULE.validate_row_receipt(row, row["task_id"])))

    def test_rejects_unsafe_path(self):
        row = make_row()
        row["deliverables"][0] = "../outside.json"
        self.assertTrue(any("unsafe deliverable path" in item for item in MODULE.validate_row_receipt(row, row["task_id"])))

    def test_rejects_omission_marker(self):
        row = make_row()
        row["contribution"] = "Not applicable; this repository made no change for the task."
        self.assertTrue(any("omission marker" in item for item in MODULE.validate_row_receipt(row, row["task_id"])))

    def test_rejects_remote_deliverable_mismatch(self):
        row = make_row()
        remote = make_remote(row)
        remote["deliverables"] = ["schemas/other.v1.schema.json"]
        self.assertTrue(any("do not match" in item for item in MODULE.validate_remote_record(remote, row, row["task_id"])))

    def test_rejects_remote_source_commit_mismatch(self):
        row = make_row()
        remote = make_remote(row)
        remote["verification"]["source_commit"] = "b" * 40
        self.assertTrue(any("source_commit" in item for item in MODULE.validate_remote_record(remote, row, row["task_id"])))

    def test_rejects_remote_task_id_mismatch(self):
        row = make_row()
        remote = make_remote(row)
        remote["task_id"] = "2027-01-01-another-task"
        self.assertTrue(any("task_id" in item for item in MODULE.validate_remote_record(remote, row, row["task_id"])))


if __name__ == "__main__":
    unittest.main()
