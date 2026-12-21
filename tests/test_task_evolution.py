from __future__ import annotations

import json
from pathlib import Path
import tempfile
import unittest

from reaper.task_evolution import (
    JOURNAL_SCHEMA,
    TaskEvolutionError,
    load_summary,
    record_task,
    verify_journal,
)


class TaskEvolutionTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.manifest = self.root / "task.json"
        self.result = self.root / "result.json"
        self.journal = self.root / "journal.json"
        self.manifest.write_text(json.dumps({
            "schema": "vhs.task-language-plan.v1",
            "task_id": "society-task-v1",
            "repository": "Ivan-VHS/Reaper",
            "task_kind": "code",
            "primary_workstream": "language-engineering",
            "primary_language": "reaper",
            "selected_languages": ["c", "python", "reaper"],
            "rationale": "Reaper coordinates policy while C provides a tested native evidence boundary.",
        }), encoding="utf-8")

    def tearDown(self) -> None:
        self.temp.cleanup()

    def write_result(self, outcome: str = "passed", status: str = "passed") -> None:
        self.result.write_text(json.dumps({
            "schema": "reaper.task-result.v1",
            "outcome": outcome,
            "revision": "abc123",
            "checks": [{"id": "native-tests", "status": status, "command": "ctest --output-on-failure"}],
            "observations": ["Regression suite completed."],
        }), encoding="utf-8")

    def test_records_append_to_verified_hash_chain(self) -> None:
        self.write_result()
        first = record_task(self.manifest, self.result, self.journal)
        second = record_task(self.manifest, self.result, self.journal)
        self.assertEqual(first["event"]["sequence"], 1)
        self.assertEqual(second["event"]["sequence"], 2)
        self.assertEqual(second["event"]["previous_hash"], first["event"]["event_hash"])
        self.assertEqual(verify_journal(self.journal)["events"], 2)
        self.assertEqual(load_summary(self.journal)["languages"]["reaper"]["runs"], 2)

    def test_repeated_failures_create_a_review_suggestion(self) -> None:
        self.write_result("failed", "failed")
        record_task(self.manifest, self.result, self.journal)
        record = record_task(self.manifest, self.result, self.journal)
        self.assertTrue(any("Recurring failure" in item for item in record["event"]["insights"]))

    def test_tampering_is_detected(self) -> None:
        self.write_result()
        record_task(self.manifest, self.result, self.journal)
        data = json.loads(self.journal.read_text(encoding="utf-8"))
        data["events"][0]["outcome"] = "failed"
        self.journal.write_text(json.dumps(data), encoding="utf-8")
        with self.assertRaises(TaskEvolutionError):
            verify_journal(self.journal)

    def test_code_manifest_requires_c_anchor(self) -> None:
        data = json.loads(self.manifest.read_text(encoding="utf-8"))
        data["selected_languages"] = ["python", "reaper"]
        self.manifest.write_text(json.dumps(data), encoding="utf-8")
        self.write_result()
        with self.assertRaises(TaskEvolutionError):
            record_task(self.manifest, self.result, self.journal)

    def test_passed_task_cannot_contain_failed_check(self) -> None:
        self.write_result("passed", "failed")
        with self.assertRaises(TaskEvolutionError):
            record_task(self.manifest, self.result, self.journal)

    def test_journal_cannot_overwrite_inputs(self) -> None:
        self.write_result()
        with self.assertRaises(TaskEvolutionError):
            record_task(self.manifest, self.result, self.manifest)

    def test_empty_summary_has_valid_schema(self) -> None:
        summary = load_summary(self.journal)
        self.assertEqual(summary["events"], 0)
        self.assertEqual(summary["promotion"], "review-only; no automatic source or language-profile changes")
        self.assertEqual(JOURNAL_SCHEMA, "reaper.language-society-journal.v1")


if __name__ == "__main__":
    unittest.main()
