from __future__ import annotations

import json
import tempfile
import unittest
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path

from reaper.project_cli import ProjectCheckError, check_project, main as project_main, render_project_atlas


class ReaperProjectCheckTests(unittest.TestCase):
    def _project(self, root: Path, *, entrypoints: list[str] | None = None,
                 denied_effects: list[str] | None = None,
                 limits: dict[str, int] | None = None) -> Path:
        root.mkdir(parents=True, exist_ok=True)
        (root / "policy.rpr").write_text(
            "export craft policy_ready() { yield true }\n",
            encoding="utf-8",
        )
        (root / "main.rpr").write_text(
            'import "policy.rpr" as policy\nmake ready := policy["policy_ready"]()\n',
            encoding="utf-8",
        )
        manifest = {
            "schema": "reaper.project/v1",
            "name": "Offline Fixture",
            "entrypoints": entrypoints or ["main.rpr"],
            "policy": {"deny_effects": denied_effects or []},
            "limits": limits or {},
        }
        path = root / "reaper.project.json"
        path.write_text(json.dumps(manifest), encoding="utf-8")
        return path

    def test_valid_project_scans_transitive_import_closure(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "game")
            report = check_project(manifest)
            self.assertTrue(report["ok"])
            self.assertEqual(report["project"], "Offline Fixture")
            self.assertEqual(report["module_count"], 2)
            self.assertEqual(report["effect_closure"], [])
            self.assertEqual(len(report["graph_sha256"]), 64)

    def test_denied_effect_in_imported_module_fails_project(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "game"
            manifest = self._project(root, denied_effects=["console"])
            (root / "policy.rpr").write_text(
                "export craft notify(message: Text) -> Nothing effects(console) {\n"
                "    say(message)\n"
                "}\n",
                encoding="utf-8",
            )
            report = check_project(manifest)
            self.assertFalse(report["ok"])
            self.assertTrue(any("forbidden effect" in error for error in report["errors"]))

    def test_entrypoint_traversal_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "game"
            manifest = self._project(root, entrypoints=["../outside.rpr"])
            with self.assertRaises(ProjectCheckError):
                check_project(manifest)

    def test_duplicate_entrypoints_are_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "game"
            manifest = self._project(root, entrypoints=["main.rpr", "main.rpr"])
            with self.assertRaises(ProjectCheckError):
                check_project(manifest)

    def test_import_cannot_escape_project_root(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "game"
            manifest = self._project(root)
            outside = Path(temp) / "outside.rpr"
            outside.write_text("make secret := true\n", encoding="utf-8")
            (root / "policy.rpr").write_text(
                'import "../outside.rpr" as outside\n',
                encoding="utf-8",
            )
            report = check_project(manifest)
            self.assertFalse(report["ok"])
            self.assertTrue(any("escapes the project" in error for error in report["errors"]))

    def test_import_cycle_fails_closed(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "game"
            manifest = self._project(root)
            (root / "policy.rpr").write_text(
                'import "main.rpr" as main\n',
                encoding="utf-8",
            )
            report = check_project(manifest)
            self.assertFalse(report["ok"])
            self.assertTrue(any("cycle" in error.lower() for error in report["errors"]))

    def test_module_count_is_enforced_during_import_scan(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(
                Path(temp) / "game",
                limits={"max_modules": 1},
            )
            report = check_project(manifest)
            self.assertFalse(report["ok"])
            self.assertTrue(any("module limit" in error for error in report["errors"]))

    def test_total_source_budget_is_enforced(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(
                Path(temp) / "game",
                limits={"max_total_source_bytes": 8},
            )
            report = check_project(manifest)
            self.assertFalse(report["ok"])
            self.assertTrue(any("source closure" in error for error in report["errors"]))


    def test_report_exposes_normalized_module_graph(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "loom")
            report = check_project(manifest)
            modules = {item["path"]: item for item in report["modules"]}
            self.assertEqual(set(modules), {"main.rpr", "policy.rpr"})
            self.assertEqual(modules["main.rpr"]["imports"], ["policy.rpr"])
            self.assertEqual(len(modules["main.rpr"]["source_sha256"]), 64)
            self.assertFalse(Path(modules["main.rpr"]["path"]).is_absolute())

    def test_loom_fingerprint_is_stable_across_checkout_roots(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            first_manifest = self._project(Path(temp) / "checkout-a")
            second_manifest = self._project(Path(temp) / "checkout-b")
            first = check_project(first_manifest)
            second = check_project(second_manifest)
            self.assertEqual(first["loom_sha256"], second["loom_sha256"])
            self.assertEqual(len(first["loom_sha256"]), 64)

    def test_loom_html_is_self_contained_and_deterministic(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "loom")
            report = check_project(manifest)
            first = render_project_atlas(report)
            second = render_project_atlas(report)
            self.assertEqual(first, second)
            self.assertIn("<!doctype html>", first)
            self.assertIn("LOOM", first)
            self.assertIn("main.rpr", first)
            self.assertIn("policy.rpr", first)
            self.assertIn("no program execution", first)
            self.assertNotIn("script src=", first)
            self.assertNotIn("https://", first)

    def test_loom_cli_writes_html_to_requested_path(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "loom")
            output = Path(temp) / "artifacts" / "atlas.html"
            stdout = StringIO()
            with redirect_stdout(stdout):
                status = project_main([
                    "loom", str(manifest), "--output", str(output)
                ])
            self.assertEqual(status, 0)
            self.assertTrue(output.is_file())
            self.assertIn("Offline Fixture", output.read_text(encoding="utf-8"))
            self.assertIn("REAPER_LOOM_V1:COHERENT", stdout.getvalue())

    def test_loom_escapes_untrusted_project_metadata(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "loom")
            data = json.loads(manifest.read_text(encoding="utf-8"))
            data["name"] = '</title><script>alert("loom")</script>'
            manifest.write_text(json.dumps(data), encoding="utf-8")
            report = check_project(manifest)
            page = render_project_atlas(report)
            self.assertNotIn('<script>alert("loom")</script>', page)
            self.assertIn("&lt;script&gt;", page)

    def test_loom_keeps_policy_failures_visible(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(
                Path(temp) / "loom",
                denied_effects=["console"],
            )
            source = manifest.parent / "policy.rpr"
            source.write_text(
                "export craft policy_ready() {\n"
                "    say(\"blocked\")\n"
                "    yield true\n"
                "}\n",
                encoding="utf-8",
            )
            report = check_project(manifest)
            page = render_project_atlas(report)
            self.assertFalse(report["ok"])
            self.assertIn("NEEDS ATTENTION", page)
            self.assertIn("forbidden effect", page)



if __name__ == "__main__":
    unittest.main()
