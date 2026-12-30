from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.project_atlas import build_atlas_model, render_atlas_html, write_project_atlas


ROOT = Path(__file__).resolve().parents[1]


class ReaperProjectAtlasTests(unittest.TestCase):
    def report(self) -> dict:
        return {
            "schema": "reaper.project-check-report/v1",
            "project": "Sample Atlas",
            "ok": True,
            "entrypoints": [{"entrypoint": "main.rpr", "ok": True}],
            "module_count": 2,
            "total_source_bytes": 128,
            "effect_closure": ["console"],
            "denied_effects": ["network"],
            "graph_sha256": "a" * 64,
            "errors": [],
            "modules": [
                {"path": "main.rpr", "imports": ["lib/policy.rpr"], "local_effects": [],
                 "size_bytes": 80, "source_sha256": "b" * 64, "ok": True, "entrypoint": True},
                {"path": "lib/policy.rpr", "imports": [], "local_effects": ["console"],
                 "size_bytes": 48, "source_sha256": "c" * 64, "ok": True, "entrypoint": False},
            ],
        }

    def test_model_preserves_import_graph_and_health(self) -> None:
        model = build_atlas_model(self.report())
        self.assertEqual(model["schema"], "reaper.project-atlas.v1")
        self.assertEqual(model["state"], "READY")
        self.assertEqual(model["module_count"], 2)
        self.assertEqual(model["modules"][1]["path"], "main.rpr")
        self.assertEqual(model["modules"][1]["imports"], ["lib/policy.rpr"])

    def test_unknown_graph_edge_is_rejected(self) -> None:
        report = self.report()
        report["modules"][0]["imports"] = ["missing.rpr"]
        with self.assertRaisesRegex(ValueError, "missing graph node"):
            build_atlas_model(report)

    def test_html_is_offline_and_escapes_untrusted_text(self) -> None:
        report = self.report()
        report["project"] = "<img src=x onerror=alert(1)>"
        markup = render_atlas_html(build_atlas_model(report))
        self.assertIn("&lt;img", markup)
        self.assertIn("\\u003cimg", markup)
        self.assertNotIn("https://", markup)
        self.assertIn("module-search", markup)

    def test_writer_creates_html_and_json(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            outputs = write_project_atlas(self.report(), Path(temp) / "atlas")
            html_path, json_path = Path(outputs["html"]), Path(outputs["json"])
            self.assertTrue(html_path.is_file())
            self.assertTrue(json_path.is_file())
            payload = json.loads(json_path.read_text(encoding="utf-8"))
            self.assertEqual(payload["module_count"], 2)
            self.assertIn("Project Atlas", html_path.read_text(encoding="utf-8"))

    def test_reference_rpr_project_passes_static_check(self) -> None:
        from reaper.project_cli import check_project

        manifest = ROOT / "projects" / "reaper-atlas" / "reaper.project.json"
        report = check_project(manifest)
        self.assertTrue(report["ok"], report["errors"])
        self.assertEqual(report["module_count"], 3)


if __name__ == "__main__":
    unittest.main()
