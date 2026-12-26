from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.project_atlas import (
    ATLAS_SCHEMA,
    build_project_atlas,
    main,
    render_project_atlas_html,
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
            'make ready := policy["policy_ready"]()\n'
            "emit ready\n",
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

    def test_atlas_unifies_rpr_modules_imports_formats_and_exports(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            atlas = build_project_atlas(self._project(Path(temp) / "demo"))
            self.assertEqual(atlas["schema"], ATLAS_SCHEMA)
            self.assertEqual(atlas["summary"]["status"], "validated")
            self.assertEqual(atlas["summary"]["entrypoints"], 1)
            self.assertEqual(atlas["summary"]["modules"], 2)
            self.assertEqual(atlas["summary"]["import_edges"], 1)

            by_path = {item["path"]: item for item in atlas["modules"]}
            self.assertEqual(by_path["main.rpr"]["format"]["format_id"], "reaper.source")
            self.assertEqual(by_path["main.rpr"]["format"]["backend"], "reaper")
            self.assertTrue(by_path["main.rpr"]["entrypoint"])
            self.assertEqual(by_path["policy.rpr"]["exports"][0]["name"], "policy_ready")
            self.assertEqual(
                atlas["edges"],
                [{"from": "main.rpr", "to": "policy.rpr", "kind": "module-import"}],
            )

    def test_atlas_is_deterministic_for_unchanged_project(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "demo")
            first = build_project_atlas(manifest)
            second = build_project_atlas(manifest)
            self.assertEqual(first, second)

    def test_html_escapes_untrusted_project_names_and_is_self_contained(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(
                Path(temp) / "demo",
                name="<script>bad()</script>",
            )
            html_report = render_project_atlas_html(build_project_atlas(manifest))
            self.assertIn("&lt;script&gt;bad()&lt;/script&gt;", html_report)
            self.assertNotIn("<h1><script>bad()</script></h1>", html_report)
            self.assertIn("Module inventory", html_report)
            self.assertIn("Dependency map", html_report)
            self.assertIn("main.rpr", html_report)
            self.assertNotIn("https://", html_report)

    def test_cli_writes_html_artifact(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "demo"
            manifest = self._project(root)
            output = Path(temp) / "artifacts" / "atlas.html"
            result = main([str(manifest), "--output", str(output)])
            self.assertEqual(result, 0)
            self.assertTrue(output.is_file())
            self.assertIn("Reaper Project Atlas", output.read_text(encoding="utf-8"))

    def test_cli_cannot_overwrite_source_or_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "demo"
            manifest = self._project(root)
            result = main([str(manifest), "--output", str(root / "main.rpr")])
            self.assertEqual(result, 2)
            self.assertIn("import", (root / "main.rpr").read_text(encoding="utf-8"))

    def test_invalid_project_still_produces_a_failed_atlas(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "demo"
            manifest = self._project(root)
            (root / "policy.rpr").write_text(
                "export craft policy_ready() { yield missing_name }\n",
                encoding="utf-8",
            )
            atlas = build_project_atlas(manifest)
            self.assertEqual(atlas["summary"]["status"], "blocked")
            self.assertFalse(atlas["verification"]["ok"])
            self.assertTrue(atlas["verification"]["errors"])
            html_report = render_project_atlas_html(atlas)
            self.assertIn("missing_name", html_report)


if __name__ == "__main__":
    unittest.main()
