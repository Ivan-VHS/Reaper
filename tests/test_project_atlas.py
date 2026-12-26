from __future__ import annotations

import contextlib
import io
import json
import tempfile
import unittest
from pathlib import Path

from reaper.project_atlas import ProjectAtlasError, render_project_atlas, write_project_atlas
from reaper.project_cli import check_project, main as project_main


class ReaperProjectAtlasTests(unittest.TestCase):
    def _project(self, root: Path, *, name: str = "Atlas Fixture",
                 denied_effects: list[str] | None = None) -> Path:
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
            "policy": {"deny_effects": denied_effects or []},
        }
        path = root / "reaper.project.json"
        path.write_text(json.dumps(manifest), encoding="utf-8")
        return path

    def test_atlas_contains_real_import_graph_and_module_fingerprints(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            report = check_project(self._project(Path(temp) / "atlas"))
            page = render_project_atlas(report)

            self.assertIn("Atlas Fixture", page)
            self.assertIn('class="graph-edge"', page)
            self.assertIn("main.rpr", page)
            self.assertIn("policy.rpr", page)
            self.assertIn("SHA-256", page)
            self.assertIn(report["graph_sha256"], page)
            self.assertIn("No network requests", page)
            self.assertIn("Not run by this command", page)

    def test_project_name_is_html_escaped(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            name = '<img src=x onerror="alert(1)">'
            report = check_project(self._project(Path(temp) / "escaped", name=name))
            page = render_project_atlas(report)

            self.assertNotIn(name, page)
            self.assertIn("&lt;img src=x onerror=&quot;alert(1)&quot;&gt;", page)

    def test_atlas_is_deterministic_for_the_same_report(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            report = check_project(self._project(Path(temp) / "stable"))
            self.assertEqual(render_project_atlas(report), render_project_atlas(report))

    def test_write_project_atlas_creates_parent_directory(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            report = check_project(self._project(Path(temp) / "write"))
            output = Path(temp) / "out" / "nested" / "atlas.html"

            result = write_project_atlas(report, output)

            self.assertEqual(result, output.resolve())
            self.assertTrue(output.is_file())
            self.assertIn("PROJECT ATLAS", output.read_text(encoding="utf-8"))

    def test_atlas_refuses_to_overwrite_project_sources(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "protected")
            report = check_project(manifest)

            with self.assertRaises(ProjectAtlasError):
                write_project_atlas(report, manifest.parent / "main.rpr")
            with self.assertRaises(ProjectAtlasError):
                write_project_atlas(report, manifest)

            self.assertTrue(manifest.is_file())
            self.assertIn("import", (manifest.parent / "main.rpr").read_text(encoding="utf-8"))

    def test_atlas_requires_an_html_extension(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            report = check_project(self._project(Path(temp) / "extension"))

            with self.assertRaises(ProjectAtlasError):
                write_project_atlas(report, Path(temp) / "atlas.json")

    def test_cli_atlas_command_writes_a_portable_report(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "cli")
            output = Path(temp) / "reports" / "project.html"
            stdout = io.StringIO()

            with contextlib.redirect_stdout(stdout):
                result = project_main([
                    "atlas", str(manifest), "--output", str(output)
                ])

            self.assertEqual(result, 0)
            self.assertTrue(output.is_file())
            self.assertIn("REAPER_PROJECT_ATLAS_V1:PASS", stdout.getvalue())

    def test_failed_project_still_produces_an_atlas(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(
                Path(temp) / "failed",
                denied_effects=["console"],
            )
            (manifest.parent / "policy.rpr").write_text(
                "export craft notify(message: Text) -> Nothing effects(console) {\n"
                "    say(message)\n"
                "}\n",
                encoding="utf-8",
            )
            report = check_project(manifest)
            page = render_project_atlas(report)

            self.assertFalse(report["ok"])
            self.assertIn("PROJECT FAIL", page)
            self.assertIn("forbidden effect", page)


if __name__ == "__main__":
    unittest.main()
