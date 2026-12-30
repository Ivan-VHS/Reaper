from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.project_cli import ProjectCheckError
from reaper.loom import create_loom_artifact, render_loom_html


class ReaperLoomTests(unittest.TestCase):
    def _project(self, root: Path) -> Path:
        root.mkdir(parents=True, exist_ok=True)
        (root / "helpers.rpr").write_text(
            "export craft answer() { yield 42 }\n",
            encoding="utf-8",
        )
        (root / "main.rpr").write_text(
            'import "helpers.rpr" as helpers\n'
            'make result := helpers["answer"]()\n',
            encoding="utf-8",
        )
        manifest = {
            "schema": "reaper.project/v1",
            "name": "Loom Fixture",
            "entrypoints": ["main.rpr"],
            "policy": {"deny_effects": []},
            "limits": {},
        }
        path = root / "reaper.project.json"
        path.write_text(json.dumps(manifest), encoding="utf-8")
        return path

    def test_builds_offline_atlas_with_import_graph_and_fingerprints(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "fixture"
            manifest = self._project(root)
            result = create_loom_artifact(manifest)

            artifact = root / "reaper.loom.html"
            self.assertTrue(result["ok"])
            self.assertTrue(artifact.is_file())
            document = artifact.read_text(encoding="utf-8")
            self.assertIn("Reaper Loom", document)
            self.assertIn("Loom Fixture", document)
            self.assertIn("main.rpr", document)
            self.assertIn("helpers.rpr", document)
            self.assertIn("SOURCE FINGERPRINT", document)
            self.assertIn("module-filter", document)
            self.assertIn("No code execution", document)

    def test_supports_language_platform_v2_workspace_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "v2"
            root.mkdir(parents=True)
            (root / "helpers.rpr").write_text(
                "export craft answer() { yield 42 }\n",
                encoding="utf-8",
            )
            (root / "main.rpr").write_text(
                'import "helpers.rpr" as helpers\n'
                'emit "workspace ready"\n',
                encoding="utf-8",
            )
            manifest = root / "reaper.project.json"
            manifest.write_text(json.dumps({
                "schema": "reaper.project.v2",
                "name": "Loom V2 Workspace",
                "entry": "main.rpr",
                "engine": "treewalk",
                "allowed_effects": ["io", "alloc", "panic"],
                "limits": {"max_steps": 1000},
            }), encoding="utf-8")

            result = create_loom_artifact(manifest)
            document = (root / "reaper.loom.html").read_text(encoding="utf-8")
            self.assertTrue(result["ok"], result["errors"])
            self.assertEqual(result["module_count"], 2)
            self.assertIn("Loom V2 Workspace", document)
            self.assertIn("helpers.rpr", document)

    def test_v2_import_cannot_escape_workspace_root(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            base = Path(temp)
            root = base / "workspace"
            root.mkdir()
            (base / "outside.rpr").write_text("emit 1\n", encoding="utf-8")
            (root / "main.rpr").write_text(
                'import "../outside.rpr" as outside\n',
                encoding="utf-8",
            )
            manifest = root / "reaper.project.json"
            manifest.write_text(json.dumps({
                "schema": "reaper.project.v2",
                "name": "Confined Workspace",
                "entry": "main.rpr",
                "engine": "treewalk",
                "allowed_effects": ["io", "alloc", "panic"],
                "limits": {},
            }), encoding="utf-8")
            with self.assertRaises(ProjectCheckError):
                create_loom_artifact(manifest)
            self.assertFalse((root / "reaper.loom.html").exists())

    def test_supports_reaper_studio_project_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "studio-project"
            source_dir = root / "src"
            source_dir.mkdir(parents=True)
            (source_dir / "main.rpr").write_text(
                "make answer := 42\nsay(answer)\n",
                encoding="utf-8",
            )
            manifest = root / "reaper.project.json"
            manifest.write_text(json.dumps({
                "schema": "reaper.studio-project.v1",
                "project_id": "loom-fixture",
                "name": "Studio Loom Fixture",
                "revision": 1,
                "entrypoint": "src/main.rpr",
            }), encoding="utf-8")

            result = create_loom_artifact(manifest)
            document = (root / "reaper.loom.html").read_text(encoding="utf-8")
            self.assertTrue(result["ok"], result["errors"])
            self.assertEqual(result["entrypoint_count"], 1)
            self.assertIn("Studio Loom Fixture", document)
            self.assertIn("src/main.rpr", document)

    def test_atlas_output_cannot_replace_manifest_or_source(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "fixture"
            manifest = self._project(root)
            with self.assertRaises(ProjectCheckError):
                create_loom_artifact(manifest, root / "main.rpr")
            self.assertTrue(manifest.is_file())
            self.assertTrue((root / "main.rpr").is_file())

    def test_html_symlink_cannot_replace_a_project_source(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "fixture"
            manifest = self._project(root)
            source = root / "main.rpr"
            original = source.read_text(encoding="utf-8")
            alias = root / "atlas.html"
            try:
                alias.symlink_to(source)
            except OSError as error:
                self.skipTest(f"symbolic links are unavailable: {error}")
            with self.assertRaises(ProjectCheckError):
                create_loom_artifact(manifest, alias)
            self.assertEqual(source.read_text(encoding="utf-8"), original)

    def test_rendered_labels_are_html_escaped(self) -> None:
        report = {
            "project": '<script>alert("loom")</script>',
            "manifest": "/tmp/fixture/reaper.project.json",
            "ok": True,
            "entrypoints": [],
            "modules": {
                "<script>.rpr": {
                    "source_sha256": "a" * 64,
                    "size_bytes": 12,
                    "local_effects": [],
                    "imports": [],
                    "diagnostics": [],
                    "ok": True,
                }
            },
            "module_count": 1,
            "total_source_bytes": 12,
            "effect_closure": [],
            "graph_sha256": "b" * 64,
            "errors": [],
        }
        document = render_loom_html(report)
        self.assertIn("&lt;script&gt;alert(&quot;loom&quot;)&lt;/script&gt;", document)
        self.assertNotIn('<script>alert("loom")</script>', document)
        self.assertIn("&lt;script&gt;.rpr", document)


if __name__ == "__main__":
    unittest.main()
