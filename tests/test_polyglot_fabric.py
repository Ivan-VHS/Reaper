from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

from reaper import fabric


class PolyglotFabricTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.path = self.root / ".polyglot-fabric.json"

    def tearDown(self):
        self.temp.cleanup()

    def write(self, tasks, parallelism=None):
        payload = {
            "schema": fabric.SCHEMA,
            "project": "example/project",
            "parallelism": parallelism or {"max_local_workers": 2},
            "tasks": tasks,
        }
        self.path.write_text(json.dumps(payload), encoding="utf-8")

    @staticmethod
    def task(task_id, code, **extra):
        item = {
            "id": task_id, "label": task_id, "language": "Python",
            "runtime": "python", "commands": [[sys.executable, "-c", code]],
        }
        item.update(extra)
        return item

    def test_valid_manifest_and_repo_root(self):
        self.write([self.task("smoke", "print('ok')")])
        data, root = fabric.load_manifest(str(self.path))
        self.assertEqual(data["project"], "example/project")
        self.assertEqual(root, self.root)

    def test_duplicate_ids_are_rejected(self):
        item = self.task("dup", "pass")
        self.write([item, item])
        with self.assertRaises(fabric.FabricError):
            fabric.load_manifest(str(self.path))

    def test_shell_strings_are_rejected(self):
        item = self.task("unsafe", "pass")
        item["commands"] = ["python -c pass"]
        self.write([item])
        with self.assertRaisesRegex(fabric.FabricError, "argv arrays"):
            fabric.load_manifest(str(self.path))

    def test_path_escape_is_rejected(self):
        self.write([self.task("escape", "pass", working_directory="../outside")])
        with self.assertRaisesRegex(fabric.FabricError, "escapes"):
            fabric.load_manifest(str(self.path))

    def test_missing_required_tool_is_blocked(self):
        self.write([self.task("blocked", "pass", requires=["tool-that-does-not-exist-xyz"])])
        data, root = fabric.load_manifest(str(self.path))
        result = fabric.run_task(data["tasks"][0], root, root / "results")
        self.assertEqual(result["status"], "blocked")

    def test_nonzero_command_is_failed(self):
        self.write([self.task("fail", "raise SystemExit(7)")])
        data, root = fabric.load_manifest(str(self.path))
        result = fabric.run_task(data["tasks"][0], root, root / "results")
        self.assertEqual(result["exit_code"], 7)
        self.assertEqual(result["status"], "failed")

    def test_success_writes_json_and_log(self):
        self.write([self.task("ok", "print('fabric-ok')")])
        data, root = fabric.load_manifest(str(self.path))
        report_dir = root / "results"
        result = fabric.run_task(data["tasks"][0], root, report_dir)
        self.assertEqual(result["status"], "passed")
        self.assertTrue((report_dir / "ok.json").exists())
        self.assertIn("fabric-ok", (report_dir / "ok.log").read_text())

    def test_parallelism_is_validated(self):
        self.write([self.task("one", "pass")], {"max_local_workers": -1})
        with self.assertRaisesRegex(fabric.FabricError, "max_local_workers"):
            fabric.load_manifest(str(self.path))


if __name__ == "__main__":
    unittest.main()
