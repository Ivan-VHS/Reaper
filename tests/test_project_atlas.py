from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.project_atlas import (
    build_project_atlas,
    main,
    render_html,
    write_project_atlas,
)


class ReaperProjectAtlasTests(unittest.TestCase):
    def _project(self, root: Path, *, name: str = "Offline Fixture") -> Path:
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
        path.write_text(json.dumps(manifest, ensure_ascii=False), encoding="utf-8")
        return path

    def test_atlas_contains_entrypoints_modules_and_import_edges(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "game")
            atlas = build_project_atlas(manifest)

            self.assertTrue(atlas["ok"])
            self.assertEqual(atlas["schema"], "reaper.project-atlas/v1")
            self.assertEqual(atlas["entrypoints"], ["main.rpr"])
            self.assertEqual({item["path"] for item in atlas["modules"]}, {
                "main.rpr", "policy.rpr"
            })
            self.assertEqual(atlas["edges"], [{"from": "main.rpr", "to": "policy.rpr"}])
            self.assertEqual(atlas["stats"]["module_count"], 2)
            self.assertEqual(len(atlas["integrity"]["digest"]), 64)

    def test_fingerprint_is_independent_of_checkout_directory(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            first = build_project_atlas(self._project(root / "one"))
            second = build_project_atlas(self._project(root / "two"))
            self.assertEqual(first["integrity"]["digest"], second["integrity"]["digest"])

    def test_html_is_standalone_and_escapes_embedded_project_text(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(
                Path(temp) / "game", name='</script><img src=x onerror="boom">'
            )
            html = render_html(build_project_atlas(manifest))
            self.assertIn("REAPER / PROJECT ATLAS", html)
            self.assertIn("Module dependency map", html)
            self.assertIn(r"\u003c/script\u003e", html)
            self.assertNotIn('</script><img src=x onerror="boom">', html)
            self.assertNotIn("https://", html)

    def test_writer_emits_html_and_json_sidecar(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            manifest = self._project(root / "game")
            html_path = root / "out" / "atlas.html"
            atlas = write_project_atlas(manifest, html_path)
            json_path = html_path.with_suffix(".json")

            self.assertTrue(html_path.is_file())
            self.assertTrue(json_path.is_file())
            self.assertIn("Project Atlas", html_path.read_text(encoding="utf-8"))
            payload = json.loads(json_path.read_text(encoding="utf-8"))
            self.assertEqual(payload["integrity"]["digest"], atlas["integrity"]["digest"])

    def test_writer_refuses_to_overwrite_source(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "game")
            source = manifest.parent / "main.rpr"
            with self.assertRaises(ValueError):
                write_project_atlas(manifest, source)

    def test_cli_writes_artifacts_and_returns_success(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            manifest = self._project(root / "game")
            output = root / "atlas.html"
            code = main([str(manifest), "--output", str(output)])
            self.assertEqual(code, 0)
            self.assertTrue(output.is_file())
            self.assertTrue(output.with_suffix(".json").is_file())


if __name__ == "__main__":
    unittest.main()
