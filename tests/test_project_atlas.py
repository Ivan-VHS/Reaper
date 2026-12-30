from __future__ import annotations

import json
import tempfile
import unittest
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path

from reaper.project_atlas import create_project_atlas, render_project_atlas_html
from reaper.project_cli import check_project, main


class ReaperProjectAtlasTests(unittest.TestCase):
    def _project(self, root: Path, *, name: str = "Atlas Fixture") -> Path:
        root.mkdir(parents=True, exist_ok=True)
        (root / "policy.rpr").write_text(
            "export craft allowed() { yield true }\n",
            encoding="utf-8",
        )
        (root / "main.rpr").write_text(
            'import "policy.rpr" as policy\nmake ready := policy["allowed"]()\n',
            encoding="utf-8",
        )
        manifest = {
            "schema": "reaper.project/v1",
            "name": name,
            "entrypoints": ["main.rpr"],
            "policy": {"deny_effects": ["network", "process"]},
        }
        path = root / "reaper.project.json"
        path.write_text(json.dumps(manifest), encoding="utf-8")
        return path

    def test_atlas_contains_checked_modules_and_import_edges(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            atlas = create_project_atlas(check_project(manifest))

        self.assertEqual(atlas["schema"], "reaper.project-atlas/v1")
        self.assertEqual(atlas["status"], "PASS")
        self.assertEqual(atlas["summary"]["module_count"], 2)
        self.assertEqual(
            atlas["edges"],
            [{"source": "main.rpr", "target": "policy.rpr"}],
        )
        self.assertEqual(len(atlas["modules"]["main.rpr"]["source_sha256"]), 64)

    def test_atlas_document_and_html_are_deterministic(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            report = check_project(manifest)
            first = create_project_atlas(report)
            second = create_project_atlas(check_project(manifest))

        self.assertEqual(
            json.dumps(first, sort_keys=True),
            json.dumps(second, sort_keys=True),
        )
        html = render_project_atlas_html(first)
        self.assertIn("REAPER / PROJECT ATLAS", html)
        self.assertIn("Dependency map", html)
        self.assertIn("main.rpr", html)
        self.assertIn("policy.rpr", html)
        self.assertIn("Graph SHA-256", html)

    def test_project_name_is_escaped_in_html(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(
                Path(temp) / "project",
                name='<script>alert("atlas")</script>',
            )
            html = render_project_atlas_html(
                create_project_atlas(check_project(manifest))
            )

        self.assertIn("&lt;script&gt;", html)
        self.assertNotIn('<script>alert("atlas")</script>', html)

    def test_cli_writes_html_and_protects_existing_output(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "project"
            manifest = self._project(root)
            output = root / "atlas.html"
            stdout = StringIO()
            with redirect_stdout(stdout):
                result = main(["atlas", str(manifest), "--output", str(output)])
            self.assertEqual(result, 0)
            self.assertIn("REAPER_PROJECT_ATLAS_V1:PASS", stdout.getvalue())
            self.assertIn("REAPER / PROJECT ATLAS", output.read_text(encoding="utf-8"))

            output.write_text("keep this file", encoding="utf-8")
            stdout = StringIO()
            with redirect_stdout(stdout):
                result = main(["atlas", str(manifest), "--output", str(output)])
            self.assertEqual(result, 2)
            self.assertEqual(output.read_text(encoding="utf-8"), "keep this file")

            with redirect_stdout(StringIO()):
                result = main(["atlas", str(manifest), "--output", str(output), "--force"])
            self.assertEqual(result, 0)
            self.assertIn("REAPER / PROJECT ATLAS", output.read_text(encoding="utf-8"))

    def test_output_cannot_replace_a_project_source(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "project"
            manifest = self._project(root)
            source_before = (root / "main.rpr").read_text(encoding="utf-8")
            with redirect_stdout(StringIO()):
                result = main([
                    "atlas", str(manifest),
                    "--output", str(root / "main.rpr"),
                    "--force",
                ])
            self.assertEqual(result, 2)
            self.assertEqual(
                (root / "main.rpr").read_text(encoding="utf-8"),
                source_before,
            )

    def test_output_cannot_replace_an_unreferenced_rpr_file(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "project"
            manifest = self._project(root)
            extra_source = root / "unused.rpr"
            extra_source.write_text("make untouched := true\n", encoding="utf-8")
            source_before = extra_source.read_text(encoding="utf-8")
            with redirect_stdout(StringIO()):
                result = main([
                    "atlas", str(manifest),
                    "--output", str(extra_source),
                    "--force",
                ])
            self.assertEqual(result, 2)
            self.assertEqual(extra_source.read_text(encoding="utf-8"), source_before)

    def test_json_mode_writes_to_stdout_without_an_output_path(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            stdout = StringIO()
            with redirect_stdout(stdout):
                result = main(["atlas", str(manifest), "--format", "json"])
        self.assertEqual(result, 0)
        document = json.loads(stdout.getvalue())
        self.assertEqual(document["schema"], "reaper.project-atlas/v1")


if __name__ == "__main__":
    unittest.main()
