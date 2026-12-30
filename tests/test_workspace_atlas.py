from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.workspace_atlas import (
    WorkspaceAtlasError,
    build_workspace_atlas,
    inspect_workspace,
    render_html,
)


class WorkspaceAtlasTests(unittest.TestCase):
    def _workspace(self, root: Path) -> Path:
        for directory in ("src", "studio", "tests", "apps/demo"):
            (root / directory).mkdir(parents=True, exist_ok=True)

        (root / "src/main.rpr").write_text(
            'say("Atlas must index this file, never execute it")\n',
            encoding="utf-8",
        )
        (root / "src/core.py").write_text("VALUE = 7\n", encoding="utf-8")
        (root / "studio/panel.rpr").write_text(
            "export craft panel_ready() { yield true }\n",
            encoding="utf-8",
        )
        (root / "README.md").write_text("# Demo workspace\n", encoding="utf-8")

        manifest = {
            "schema": "reaper.workspace/v1",
            "name": "Atlas Fixture",
            "version": "1.0",
            "components": [
                {
                    "id": "language-core",
                    "title": "Language Core",
                    "role": "Canonical language services.",
                    "roots": ["src"],
                    "consumes": [],
                },
                {
                    "id": "studio",
                    "title": "Studio",
                    "role": "User-facing workbench.",
                    "roots": ["studio"],
                    "consumes": ["language-core"],
                },
                {
                    "id": "verification",
                    "title": "Verification",
                    "role": "Evidence and regression tests.",
                    "roots": ["tests"],
                    "consumes": ["language-core"],
                },
                {
                    "id": "applications",
                    "title": "Applications",
                    "role": "Example Reaper projects and packages.",
                    "roots": ["apps"],
                    "consumes": ["language-core"],
                },
            ],
        }
        (root / "reaper.workspace.json").write_text(json.dumps(manifest), encoding="utf-8")
        (root / "apps/demo/main.rpr").write_text(
            "export craft ready() { yield true }\n", encoding="utf-8"
        )
        project_manifest = {
            "schema": "reaper.project/v1",
            "name": "Atlas Demo",
            "entrypoints": ["main.rpr"],
            "policy": {"deny_effects": []},
            "limits": {},
        }
        (root / "apps/demo/reaper.project.json").write_text(
            json.dumps(project_manifest), encoding="utf-8"
        )
        return root

    def test_inventory_connects_components_and_indexes_rpr_sources(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            report = inspect_workspace(self._workspace(Path(temporary)))
            self.assertEqual(report["workspace"]["name"], "Atlas Fixture")
            self.assertEqual(report["summary"]["component_count"], 4)
            self.assertEqual(report["summary"]["reaper_sources"], 3)
            self.assertEqual(report["summary"]["project_manifests"], 1)
            self.assertEqual(report["summary"]["verified_projects"], 1)
            self.assertEqual(report["components"][1]["consumes"], ["language-core"])
            self.assertIsNotNone(report["workspace_content_sha256"])

    def test_dashboard_is_self_contained_and_escapes_metadata(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            report = inspect_workspace(self._workspace(Path(temporary)))
            page = render_html(report)
            self.assertIn("Reaper Workspace Atlas", page)
            self.assertIn("Filter by path", page)
            self.assertIn("OFFLINE", page)
            self.assertNotIn("https://", page)
            self.assertIn("Atlas Demo", page)

    def test_build_writes_json_and_html_artifacts(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self._workspace(Path(temporary))
            paths = build_workspace_atlas(root)
            html_path = Path(paths["html"])
            json_path = Path(paths["json"])
            self.assertTrue(html_path.is_file())
            self.assertTrue(json_path.is_file())
            report = json.loads(json_path.read_text(encoding="utf-8"))
            self.assertEqual(report["schema"], "reaper.workspace-atlas/v1")
            self.assertEqual(report["workspace"]["name"], "Atlas Fixture")

    def test_component_path_escape_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self._workspace(Path(temporary))
            path = root / "reaper.workspace.json"
            manifest = json.loads(path.read_text(encoding="utf-8"))
            manifest["components"][0]["roots"] = ["../outside"]
            path.write_text(json.dumps(manifest), encoding="utf-8")
            with self.assertRaisesRegex(WorkspaceAtlasError, "relative path"):
                inspect_workspace(root)

    def test_unknown_consumed_component_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self._workspace(Path(temporary))
            path = root / "reaper.workspace.json"
            manifest = json.loads(path.read_text(encoding="utf-8"))
            manifest["components"][1]["consumes"] = ["missing"]
            path.write_text(json.dumps(manifest), encoding="utf-8")
            with self.assertRaisesRegex(WorkspaceAtlasError, "unknown component"):
                inspect_workspace(root)

    def test_component_dependency_cycle_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self._workspace(Path(temporary))
            path = root / "reaper.workspace.json"
            manifest = json.loads(path.read_text(encoding="utf-8"))
            manifest["components"][0]["consumes"] = ["studio"]
            path.write_text(json.dumps(manifest), encoding="utf-8")
            with self.assertRaisesRegex(WorkspaceAtlasError, "dependency cycle"):
                inspect_workspace(root)


if __name__ == "__main__":
    unittest.main()
