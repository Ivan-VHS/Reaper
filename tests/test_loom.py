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
