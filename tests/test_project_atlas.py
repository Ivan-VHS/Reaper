from __future__ import annotations

import io
import json
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

from reaper.project_cli import main as project_main

from reaper.project_atlas import (
    ATLAS_SCHEMA,
    build_atlas,
    failed_atlas,
    render_atlas_html,
    write_atlas,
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

    def test_atlas_exposes_module_nodes_and_import_edges(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            atlas = build_atlas(self._project(Path(temp) / "demo"))
            self.assertEqual(atlas["schema"], ATLAS_SCHEMA)
            self.assertEqual(atlas["status"], "check_passed")
            self.assertEqual(
                {item["path"] for item in atlas["modules"]},
                {"main.rpr", "policy.rpr"},
            )
            self.assertIn(
                {"from": "main.rpr", "to": "policy.rpr"},
                atlas["edges"],
            )
            self.assertEqual(atlas["check"]["module_count"], 2)

    def test_graph_digest_is_stable_across_workspace_roots(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            first = build_atlas(self._project(Path(temp) / "first"))
            second = build_atlas(self._project(Path(temp) / "second"))
            self.assertEqual(
                first["check"]["graph_sha256"],
                second["check"]["graph_sha256"],
            )

    def test_dashboard_is_self_contained_and_labels_unrun_stages(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(
                Path(temp) / "demo",
                name="<Atlas & Friends>",
            )
            document = render_atlas_html(build_atlas(manifest))
            self.assertIn("&lt;Atlas &amp; Friends&gt;", document)
            self.assertIn("Runtime execution", document)
            self.assertIn("NOT RUN", document)
            self.assertIn("No project code was executed", document)
            self.assertNotIn("<script", document.lower())
            self.assertNotIn("https://", document.lower())

    def test_failed_manifest_is_renderable_without_invented_nodes(self) -> None:
        atlas = failed_atlas("missing/reaper.project.json", "manifest missing")
        self.assertEqual(atlas["status"], "invalid")
        self.assertEqual(atlas["modules"], [])
        self.assertFalse(atlas["check"]["ok"])
        self.assertIn("manifest missing", render_atlas_html(atlas))

    def test_project_cli_exposes_atlas_command(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            manifest = self._project(root / "demo")
            output = root / "atlas"
            with redirect_stdout(io.StringIO()):
                exit_code = project_main([
                    "atlas", str(manifest), "--out", str(output),
                ])
            self.assertEqual(exit_code, 0)
            self.assertTrue((output / "index.html").is_file())
            self.assertTrue((output / "project-atlas.json").is_file())

    def test_writer_emits_matching_html_and_json_artifacts(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            atlas = build_atlas(self._project(Path(temp) / "demo"))
            html_path, json_path = write_atlas(atlas, Path(temp) / "out")
            self.assertTrue(html_path.is_file())
            self.assertTrue(json_path.is_file())
            saved = json.loads(json_path.read_text(encoding="utf-8"))
            self.assertEqual(saved, atlas)
            self.assertIn("Reaper Atlas", html_path.read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
