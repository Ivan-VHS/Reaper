from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.project_cli import ProjectCheckError, check_project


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
            self.assertEqual(set(report["modules"]), {"main.rpr", "policy.rpr"})
            self.assertEqual(report["modules"]["main.rpr"]["imports"], ["policy.rpr"])
            self.assertEqual(report["edges"], [{"from": "main.rpr", "to": "policy.rpr"}])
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


if __name__ == "__main__":
    unittest.main()
