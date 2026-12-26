from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.project_atlas import build_atlas_report, main, render_atlas_html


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
        }
        path = root / "reaper.project.json"
        path.write_text(json.dumps(manifest), encoding="utf-8")
        return path

    def test_report_exposes_normalized_module_graph(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "game")
            report = build_atlas_report(manifest)

            self.assertTrue(report["ok"])
            self.assertEqual(set(report["modules"]), {"main.rpr", "policy.rpr"})
            self.assertEqual(report["modules"]["main.rpr"]["imports"], ["policy.rpr"])
            self.assertEqual(len(report["modules"]["main.rpr"]["source_sha256"]), 64)

    def test_graph_digest_is_independent_of_absolute_project_path(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            first = build_atlas_report(self._project(Path(temp) / "first"))
            second = build_atlas_report(self._project(Path(temp) / "second"))

            self.assertTrue(first["ok"])
            self.assertTrue(second["ok"])
            self.assertEqual(first["graph_sha256"], second["graph_sha256"])

    def test_html_has_searchable_module_cards_and_dependency_anchor(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "game")
            html = render_atlas_html(build_atlas_report(manifest))

            self.assertIn("Reaper Nexus", html)
            self.assertIn("Module atlas", html)
            self.assertIn('id="module-search"', html)
            self.assertIn('href="#module-', html)
            self.assertIn("policy.rpr", html)
            self.assertIn("IMPORT GRAPH SHA-256", html)
            self.assertNotIn("cdn.", html)

    def test_project_name_is_html_escaped(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(
                Path(temp) / "game",
                name='<script>alert("x")</script>',
            )
            html = render_atlas_html(build_atlas_report(manifest))

            self.assertNotIn('<script>alert("x")</script>', html)
            self.assertIn("&lt;script&gt;", html)

    def test_cli_writes_standalone_html(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "game"
            manifest = self._project(root)
            output = root / "build" / "atlas.html"

            exit_code = main([str(manifest), "--output", str(output)])

            self.assertEqual(exit_code, 0)
            self.assertTrue(output.is_file())
            self.assertIn("Atlas Fixture", output.read_text(encoding="utf-8"))

    def test_invalid_manifest_still_renders_diagnostics(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "broken"
            root.mkdir()
            manifest = root / "reaper.project.json"
            manifest.write_text("{not-json", encoding="utf-8")

            report = build_atlas_report(manifest)
            html = render_atlas_html(report)

            self.assertFalse(report["ok"])
            self.assertIn("Diagnostics", html)
            self.assertIn("not valid UTF-8 JSON", html)
            self.assertIn("NEEDS ATTENTION", html)


if __name__ == "__main__":
    unittest.main()
