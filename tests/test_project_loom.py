from __future__ import annotations

import contextlib
import io
import json
import tempfile
import unittest
from pathlib import Path

from reaper.project_cli import main as project_main
from reaper.project_loom import (
    build_project_loom,
    render_project_loom_html,
    write_project_loom,
)


class ReaperProjectLoomTests(unittest.TestCase):
    def create_project(self, root: Path, *, name: str = "Loom Fixture") -> Path:
        root.mkdir(parents=True, exist_ok=True)
        (root / "README.md").write_text("# Fixture\n", encoding="utf-8")
        (root / "docs").mkdir()
        (root / "docs" / "overview.md").write_text("# Overview\n", encoding="utf-8")
        (root / "tests").mkdir()
        (root / "tests" / "test_smoke.py").write_text("def test_smoke():\n    assert True\n", encoding="utf-8")
        (root / ".github" / "workflows").mkdir(parents=True)
        (root / ".github" / "workflows" / "ci.yml").write_text("name: CI\n", encoding="utf-8")
        (root / "pyproject.toml").write_text("[project]\nname = 'fixture'\n", encoding="utf-8")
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
        }
        (root / "reaper.project.json").write_text(
            json.dumps(manifest), encoding="utf-8"
        )
        return root

    def test_loom_composes_project_graph_and_delivery_evidence(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self.create_project(Path(temporary) / "fixture")
            report = build_project_loom(root)

        self.assertEqual(report["schema"], "reaper.project-loom/v1")
        self.assertEqual(report["state"], "verified")
        self.assertTrue(report["ok"])
        self.assertEqual(report["project"]["name"], "Loom Fixture")
        self.assertEqual(report["language"]["status"], "verified")
        self.assertEqual(report["graph"]["node_count"], 2)
        self.assertEqual(
            report["graph"]["edges"],
            [{"source": "main.rpr", "target": "policy.rpr"}],
        )
        self.assertEqual(report["graph"]["unreferenced_source_files"], [])
        self.assertEqual(report["package"]["status"], "not_configured")
        self.assertEqual(report["evidence"]["tests"]["status"], "present")
        self.assertEqual(report["evidence"]["documentation"]["status"], "present")
        self.assertEqual(report["evidence"]["ci"]["status"], "present")
        self.assertFalse(report["principles"]["source_executed"])
        self.assertFalse(report["principles"]["host_commands_invoked"])

    def test_package_manifest_without_lock_is_visible_as_attention(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self.create_project(Path(temporary) / "fixture")
            package_manifest = {
                "schema": "reaper.package.v1",
                "name": "loom-fixture",
                "version": "1.0.0",
                "edition": "1.0",
                "entry": "main.rpr",
                "files": ["main.rpr", "policy.rpr"],
                "dependencies": {},
            }
            (root / "reaper.package.json").write_text(
                json.dumps(package_manifest), encoding="utf-8"
            )
            report = build_project_loom(root)

        self.assertEqual(report["package"]["status"], "unlocked")
        self.assertEqual(report["state"], "needs_attention")
        self.assertFalse(report["ok"])

    def test_invalid_language_manifest_is_a_blocker_not_a_green_state(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self.create_project(Path(temporary) / "fixture")
            (root / "reaper.project.json").write_text("{not json", encoding="utf-8")
            report = build_project_loom(root)

        self.assertEqual(report["language"]["status"], "invalid")
        self.assertEqual(report["state"], "blocked")
        self.assertFalse(report["ok"])
        self.assertTrue(report["blockers"])

    def test_inventory_only_workspace_is_not_claimed_as_verified(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "bare"
            root.mkdir()
            (root / "main.rpr").write_text("make value := 1\n", encoding="utf-8")
            report = build_project_loom(root)

        self.assertEqual(report["state"], "inventory_only")
        self.assertTrue(report["ok"])
        self.assertEqual(report["inventory"]["source_files"][0]["path"], "main.rpr")
        self.assertEqual(report["language"]["status"], "not_configured")

    def test_html_report_escapes_untrusted_project_text(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self.create_project(
                Path(temporary) / "fixture",
                name="<script>alert('loom')</script> & project",
            )
            report = build_project_loom(root)
            rendered = render_project_loom_html(report)

        self.assertIn("&lt;script&gt;", rendered)
        self.assertIn("&amp; project", rendered)
        self.assertNotIn("<script>alert('loom')</script>", rendered)
        self.assertIn("Module constellation", rendered)

    def test_cli_writes_a_standalone_html_artifact(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self.create_project(Path(temporary) / "fixture")
            destination = root / "build" / "project-loom.html"
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                exit_code = project_main([
                    "loom", str(root), "--format", "html", "--output", str(destination)
                ])

            self.assertEqual(exit_code, 0)
            self.assertTrue(destination.is_file())
            self.assertIn("REAPER_PROJECT_LOOM_V1:VERIFIED", output.getvalue())
            self.assertIn("Module constellation", destination.read_text(encoding="utf-8"))

    def test_artifact_writer_replaces_output_atomically(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            destination = root / "project-loom.html"
            destination.write_text("old", encoding="utf-8")
            written = write_project_loom("<h1>Loom</h1>", destination)

            self.assertEqual(written, destination)
            self.assertEqual(destination.read_text(encoding="utf-8"), "<h1>Loom</h1>\n")


if __name__ == "__main__":
    unittest.main()
