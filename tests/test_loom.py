from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.loom import (
    REPORT_SCHEMA,
    WORKSPACE_SCHEMA,
    LoomError,
    build_workspace,
    render_dashboard,
    write_artifacts,
)


class ReaperLoomTests(unittest.TestCase):
    def _project(self, root: Path, name: str) -> Path:
        (root / "src").mkdir(parents=True, exist_ok=True)
        (root / "src" / "policy.rpr").write_text(
            "export craft policy_ready() {\n    yield true\n}\n",
            encoding="utf-8",
        )
        (root / "src" / "main.rpr").write_text(
            'import "policy.rpr" as policy\n'
            'make ready := policy["policy_ready"]()\n',
            encoding="utf-8",
        )
        manifest = {
            "schema": "reaper.project/v1",
            "name": name,
            "entrypoints": ["src/main.rpr"],
            "policy": {"deny_effects": ["network", "process", "device", "native", "unsafe"]},
        }
        path = root / "reaper.project.json"
        path.write_text(json.dumps(manifest), encoding="utf-8")
        return path

    def _workspace(self, root: Path, *, name: str = "Loom Fixture", limits=None) -> Path:
        (root / "language").mkdir(parents=True, exist_ok=True)
        (root / "studio").mkdir(parents=True, exist_ok=True)
        self._project(root / "language", "Language Core")
        self._project(root / "studio", "Studio Experience")
        manifest = {
            "schema": WORKSPACE_SCHEMA,
            "name": name,
            "projects": [
                {"id": "language-core", "manifest": "language/reaper.project.json"},
                {"id": "studio", "manifest": "studio/reaper.project.json"},
            ],
        }
        if limits is not None:
            manifest["limits"] = limits
        path = root / "reaper.loom.json"
        path.write_text(json.dumps(manifest), encoding="utf-8")
        return path

    def test_builds_one_workspace_graph_from_multiple_checked_projects(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            manifest = self._workspace(Path(temporary))
            report = build_workspace(manifest)

            self.assertEqual(report["schema"], REPORT_SCHEMA)
            self.assertTrue(report["ok"])
            self.assertEqual(report["summary"]["project_count"], 2)
            self.assertEqual(report["summary"]["passed_projects"], 2)
            self.assertEqual(report["summary"]["module_count"], 4)
            self.assertEqual(report["summary"]["edge_count"], 4)
            self.assertEqual(len(report["graph_sha256"]), 64)
            self.assertTrue(any(edge["kind"] == "entrypoint" for edge in report["edges"]))
            self.assertTrue(any(edge["kind"] == "import" for edge in report["edges"]))

    def test_graph_digest_is_deterministic(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            manifest = self._workspace(Path(temporary))
            first = build_workspace(manifest)
            second = build_workspace(manifest)
            self.assertEqual(first["graph_sha256"], second["graph_sha256"])
            self.assertEqual(first["nodes"], second["nodes"])
            self.assertEqual(first["edges"], second["edges"])

    def test_child_project_failure_is_visible_in_workspace(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            manifest = self._workspace(root)
            broken = root / "studio" / "src" / "policy.rpr"
            broken.write_text(
                "export craft policy_ready() {\n    yield missing_name\n}\n",
                encoding="utf-8",
            )
            report = build_workspace(manifest)
            self.assertFalse(report["ok"])
            self.assertEqual(report["summary"]["failed_projects"], 1)
            self.assertFalse(next(item for item in report["projects"] if item["id"] == "studio")["ok"])

    def test_workspace_rejects_parent_traversal(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self._workspace(root)
            path = root / "reaper.loom.json"
            data = json.loads(path.read_text(encoding="utf-8"))
            data["projects"][0]["manifest"] = "../outside.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaises(LoomError):
                build_workspace(path)

    def test_workspace_rejects_duplicate_project_ids(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            path = self._workspace(root)
            data = json.loads(path.read_text(encoding="utf-8"))
            data["projects"][1]["id"] = data["projects"][0]["id"]
            path.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaises(LoomError):
                build_workspace(path)

    def test_workspace_rejects_duplicate_json_keys(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "reaper.loom.json"
            path.write_text(
                '{"schema":"reaper.loom-workspace/v1","schema":"other",'
                '"projects":[{"id":"one","manifest":"project/reaper.project.json"}]}',
                encoding="utf-8",
            )
            with self.assertRaises(LoomError):
                build_workspace(path)

    def test_workspace_module_budget_stops_following_projects(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            manifest = self._workspace(Path(temporary), limits={"max_total_modules": 1})
            report = build_workspace(manifest)
            self.assertFalse(report["ok"])
            self.assertTrue(any("module graph" in error for error in report["errors"]))
            self.assertEqual(report["projects"][1]["scan_state"], "not-scanned-limit")

    def test_dashboard_escapes_untrusted_manifest_text(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            manifest = self._workspace(Path(temporary), name='</script><script>alert("x")</script>')
            report = build_workspace(manifest)
            dashboard = render_dashboard(report)
            self.assertIn("\\u003c/script\\u003e", dashboard)
            self.assertNotIn("</script><script>alert", dashboard)

    def test_artifacts_are_written_as_json_and_offline_html(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            manifest = self._workspace(root)
            report = build_workspace(manifest)
            json_path, html_path = write_artifacts(report, root / "reaper-loom")
            self.assertTrue(json_path.is_file())
            self.assertTrue(html_path.is_file())
            self.assertEqual(json.loads(json_path.read_text(encoding="utf-8"))["graph_sha256"], report["graph_sha256"])
            self.assertIn("Reaper Loom", html_path.read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
