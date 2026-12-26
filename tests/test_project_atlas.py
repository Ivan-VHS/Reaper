from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.project_atlas import (
    PROJECT_ATLAS_SCHEMA,
    ProjectAtlasError,
    inspect_project,
    write_project_atlas,
)


class ReaperProjectAtlasTests(unittest.TestCase):
    def _project(self, root: Path, *, name: str = "Atlas Fixture") -> Path:
        root.mkdir(parents=True, exist_ok=True)
        (root / "policy.rpr").write_text(
            "export craft policy_ready() { yield true }\n",
            encoding="utf-8",
        )
        (root / "main.rpr").write_text(
            'import "policy.rpr" as policy\n'
            'make ready := policy["policy_ready"]()\n',
            encoding="utf-8",
        )
        manifest = {
            "schema": "reaper.project/v1",
            "name": name,
            "entrypoints": ["main.rpr"],
            "policy": {"deny_effects": []},
            "limits": {},
        }
        path = root / "reaper.project.json"
        path.write_text(json.dumps(manifest), encoding="utf-8")
        return path

    def test_project_manifest_produces_module_inventory_and_edges(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            root, report = inspect_project(manifest)
            self.assertEqual(root, manifest.parent.resolve())
            self.assertTrue(report["ok"])
            self.assertEqual(report["module_count"], 2)
            self.assertEqual(report["project_module_count"], 2)
            self.assertEqual(
                {item["path"] for item in report["modules"]},
                {"main.rpr", "policy.rpr"},
            )
            self.assertEqual(report["edges"], [{"from": "main.rpr", "to": "policy.rpr"}])

    def test_studio_project_manifest_is_adapted_without_rewriting_it(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "studio-project"
            root.mkdir()
            (root / "src").mkdir()
            (root / "src" / "main.rpr").write_text("make answer := 42\n", encoding="utf-8")
            manifest = root / "reaper.project.json"
            original = {
                "schema": "reaper.studio-project.v1",
                "project_id": "studio-demo",
                "name": "Studio Demo",
                "revision": 7,
                "entrypoint": "src/main.rpr",
            }
            manifest.write_text(json.dumps(original), encoding="utf-8")

            _, report = inspect_project(manifest)

            self.assertTrue(report["ok"])
            self.assertEqual(report["manifest_schema"], "reaper.studio-project.v1")
            self.assertEqual(report["project_id"], "studio-demo")
            self.assertEqual(report["revision"], 7)
            self.assertEqual(report["entrypoints"][0]["entrypoint"], "src/main.rpr")
            self.assertEqual(json.loads(manifest.read_text(encoding="utf-8")), original)

    def test_single_rpr_file_is_a_valid_atlas_input(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "main.rpr"
            source.write_text("make answer := 42\n", encoding="utf-8")

            root, report = inspect_project(source)

            self.assertEqual(root, source.parent.resolve())
            self.assertTrue(report["ok"])
            self.assertEqual(report["manifest_schema"], "single-source")
            self.assertEqual(report["entrypoints"][0]["entrypoint"], "main.rpr")

    def test_directory_input_finds_project_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            _, report = inspect_project(manifest.parent)
            self.assertTrue(report["ok"])
            self.assertEqual(Path(report["manifest"]), manifest.resolve())

    def test_html_is_self_contained_and_contains_static_evidence(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            output, report = write_project_atlas(manifest)
            html = output.read_text(encoding="utf-8")

            self.assertTrue(output.is_file())
            self.assertTrue(report["ok"])
            self.assertIn("REAPER PROJECT ATLAS", html)
            self.assertIn("Dependency constellation", html)
            self.assertIn("main.rpr", html)
            self.assertIn("policy.rpr", html)
            self.assertIn("Not assessed by Project Atlas", html)
            self.assertIn(PROJECT_ATLAS_SCHEMA, html)
            self.assertNotIn("https://", html)
            self.assertEqual(output.parent, manifest.parent / ".reaper" / "reports")

    def test_hostile_project_name_is_escaped_in_html_and_json_payload(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(
                Path(temp) / "project",
                name='<img src=x onerror="alert(1)">',
            )
            output, _ = write_project_atlas(manifest)
            html = output.read_text(encoding="utf-8")

            self.assertNotIn('<img src=x onerror="alert(1)">', html)
            self.assertIn("&lt;img", html)
            self.assertIn(r"\u003cimg", html)

    def test_atlas_cannot_overwrite_source_or_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            with self.assertRaises(ProjectAtlasError):
                write_project_atlas(manifest, manifest.parent / "main.rpr")
            with self.assertRaises(ProjectAtlasError):
                write_project_atlas(manifest, manifest)

    def test_duplicate_manifest_keys_are_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            manifest.write_text(
                '{"schema":"reaper.project/v1","schema":"reaper.project/v1"}',
                encoding="utf-8",
            )
            with self.assertRaises(ProjectAtlasError):
                inspect_project(manifest)

    def test_studio_manifest_rejects_unsafe_entrypoint(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "project"
            root.mkdir()
            manifest = root / "reaper.project.json"
            manifest.write_text(
                json.dumps({
                    "schema": "reaper.studio-project.v1",
                    "project_id": "demo",
                    "name": "Demo",
                    "revision": 1,
                    "entrypoint": "../outside.rpr",
                }),
                encoding="utf-8",
            )
            with self.assertRaises(ProjectAtlasError):
                inspect_project(manifest)


if __name__ == "__main__":
    unittest.main()
