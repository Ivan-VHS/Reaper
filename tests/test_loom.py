from __future__ import annotations

import contextlib
import io
import json
import tempfile
import unittest
from pathlib import Path

from reaper.loom import inspect_project, main, render_dashboard
from reaper.project_cli import check_project


class ReaperLoomTests(unittest.TestCase):
    def _project(self, root: Path, *, missing_import: bool = False) -> Path:
        root.mkdir(parents=True, exist_ok=True)
        if missing_import:
            source = 'import "missing.rpr" as missing\n'
        else:
            (root / "policy.rpr").write_text(
                "export craft policy_ready() { yield true }\n",
                encoding="utf-8",
            )
            source = (
                'import "policy.rpr" as policy\n'
                'make ready := policy["policy_ready"]()\n'
            )
        (root / "main.rpr").write_text(source, encoding="utf-8")
        manifest = {
            "schema": "reaper.project/v1",
            "name": "Loom Fixture",
            "entrypoints": ["main.rpr"],
        }
        path = root / "reaper.project.json"
        path.write_text(json.dumps(manifest), encoding="utf-8")
        return path

    def test_source_input_builds_a_checked_module_graph(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "workspace"
            self._project(root)
            report, project_root = inspect_project(root / "main.rpr")

            self.assertTrue(report["ok"])
            self.assertEqual(project_root, root)
            self.assertEqual(report["module_count"], 2)
            self.assertEqual(set(report["modules"]), {"main.rpr", "policy.rpr"})
            self.assertEqual(report["modules"]["main.rpr"]["imports"], ["policy.rpr"])
            self.assertEqual(len(report["modules"]["policy.rpr"]["source_sha256"]), 64)
            self.assertFalse(list(root.glob(".reaper-loom-*.json")))

    def test_dashboard_contains_graph_registry_and_snapshot_identity(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "workspace"
            manifest = self._project(root)
            report, project_root = inspect_project(manifest)
            dashboard = render_dashboard(report, project_root)

            self.assertIn("<svg", dashboard)
            self.assertIn("main.rpr", dashboard)
            self.assertIn("policy.rpr", dashboard)
            self.assertIn("PROJECT VERIFIED", dashboard)
            self.assertIn(report["graph_sha256"], dashboard)
            self.assertIn("Исходники не исполнялись", dashboard)

    def test_invalid_import_graph_is_visible_as_attention_state(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "workspace"
            manifest = self._project(root, missing_import=True)
            report, project_root = inspect_project(manifest)
            dashboard = render_dashboard(report, project_root)

            self.assertFalse(report["ok"])
            self.assertIn("PROJECT NEEDS ATTENTION", dashboard)
            self.assertIn("main.rpr", dashboard)

    def test_cli_writes_a_standalone_dashboard(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "workspace"
            manifest = self._project(root)
            output = root / "artifacts" / "loom.html"
            stdout = io.StringIO()

            with contextlib.redirect_stdout(stdout):
                exit_code = main([str(manifest), "--output", str(output)])

            self.assertEqual(exit_code, 0)
            self.assertTrue(output.is_file())
            self.assertIn("REAPER_LOOM_V1:PASS", stdout.getvalue())
            self.assertIn("Reaper Loom", output.read_text(encoding="utf-8"))

    def test_project_check_keeps_module_details_opt_in(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "workspace"
            manifest = self._project(root)

            ordinary_report = check_project(manifest)
            loom_report = check_project(manifest, include_modules=True)

            self.assertNotIn("modules", ordinary_report)
            self.assertEqual(set(loom_report["modules"]), {"main.rpr", "policy.rpr"})


if __name__ == "__main__":
    unittest.main()
