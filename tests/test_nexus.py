from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.nexus import (
    GRAPH_SCHEMA,
    REPORT_SCHEMA,
    build_nexus_report,
    write_artifacts,
)


class ReaperNexusTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name) / "project"
        self.root.mkdir()

    def test_single_rpr_source_builds_offline_artifacts_without_execution(self) -> None:
        source = self.root / "main.rpr"
        source.write_text("make answer := 42\n", encoding="utf-8")

        report = build_nexus_report(source)
        self.assertEqual(report["schema"], REPORT_SCHEMA)
        self.assertTrue(report["ok"])
        self.assertFalse(report["execution_performed"])
        self.assertEqual(report["project"]["entrypoints"], ["main.rpr"])
        self.assertEqual(report["summary"]["rpr_sources"], 1)
        self.assertEqual(report["checks"]["compiler"], "passed")

        artifacts = write_artifacts(report, self.root / "build" / "nexus")
        self.assertTrue(Path(artifacts["dashboard"]).is_file())
        self.assertTrue(Path(artifacts["report"]).is_file())
        self.assertTrue(Path(artifacts["graph"]).is_file())
        self.assertIn("REAPER NEXUS", Path(artifacts["dashboard"]).read_text(encoding="utf-8"))
        self.assertEqual(
            json.loads(Path(artifacts["report"]).read_text(encoding="utf-8"))["schema"],
            REPORT_SCHEMA,
        )
        self.assertEqual(
            json.loads(Path(artifacts["graph"]).read_text(encoding="utf-8"))["schema"],
            GRAPH_SCHEMA,
        )

    def test_v1_project_manifest_resolves_imports_into_one_graph(self) -> None:
        (self.root / "policy.rpr").write_text(
            "export craft policy_ready() { yield true }\n",
            encoding="utf-8",
        )
        (self.root / "main.rpr").write_text(
            'import "policy.rpr" as policy\nmake ready := policy["policy_ready"]()\n',
            encoding="utf-8",
        )
        manifest = {
            "schema": "reaper.project/v1",
            "name": "Nexus Fixture",
            "entrypoints": ["main.rpr"],
            "policy": {"deny_effects": []},
            "limits": {},
        }
        (self.root / "reaper.project.json").write_text(json.dumps(manifest), encoding="utf-8")

        report = build_nexus_report(self.root)
        self.assertEqual(report["status"], "ready")
        self.assertEqual(report["project"]["name"], "Nexus Fixture")
        self.assertEqual(report["summary"]["modules"], 2)
        self.assertEqual(report["summary"]["edges"], 1)
        self.assertIn("main.rpr", [item["path"] for item in report["modules"]])

    def test_v2_workspace_manifest_uses_existing_platform_compiler(self) -> None:
        (self.root / "main.rpr").write_text("make answer := 42\n", encoding="utf-8")
        manifest = {
            "schema": "reaper.project.v2",
            "name": "Nexus V2",
            "entry": "main.rpr",
            "engine": "treewalk",
            "allowed_effects": ["io", "alloc", "panic"],
            "limits": {"max_steps": 10000},
        }
        (self.root / "reaper.project.json").write_text(json.dumps(manifest), encoding="utf-8")

        report = build_nexus_report(self.root)
        self.assertEqual(report["status"], "ready")
        self.assertEqual(report["project"]["name"], "Nexus V2")
        self.assertEqual(report["checks"]["compiler"], "passed")

    def test_source_inventory_does_not_follow_symlinks(self) -> None:
        source = self.root / "main.rpr"
        source.write_text("make answer := 42\n", encoding="utf-8")
        outside = Path(self.temporary.name) / "outside.rpr"
        outside.write_text("make secret := true\n", encoding="utf-8")
        link = self.root / "linked.rpr"
        try:
            link.symlink_to(outside)
        except (OSError, NotImplementedError):
            self.skipTest("symbolic links are unavailable on this host")

        report = build_nexus_report(source)
        paths = [item["path"] for item in report["sources"]]
        self.assertIn("main.rpr", paths)
        self.assertNotIn("linked.rpr", paths)
        self.assertFalse(report["execution_performed"])

    def test_unconfigured_directory_is_indexed_without_guessing_an_entrypoint(self) -> None:
        (self.root / "library.rpr").write_text("make answer := 42\n", encoding="utf-8")
        report = build_nexus_report(self.root)
        self.assertEqual(report["status"], "indexed")
        self.assertEqual(report["project"]["entrypoints"], [])
        self.assertEqual(report["summary"]["rpr_sources"], 1)
        self.assertEqual(report["checks"]["compiler"], "not-configured")

    def test_symlinked_project_manifest_is_rejected(self) -> None:
        (self.root / "main.rpr").write_text("make answer := 42\n", encoding="utf-8")
        outside = Path(self.temporary.name) / "outside-project.json"
        outside.write_text(json.dumps({
            "schema": "reaper.project/v1",
            "name": "Outside",
            "entrypoints": ["../project/main.rpr"],
            "policy": {"deny_effects": []},
            "limits": {},
        }), encoding="utf-8")
        manifest_link = self.root / "reaper.project.json"
        try:
            manifest_link.symlink_to(outside)
        except (OSError, NotImplementedError):
            self.skipTest("symbolic links are unavailable on this host")

        report = build_nexus_report(self.root)
        self.assertEqual(report["status"], "issues")
        self.assertEqual(report["checks"]["manifest"], "invalid")
        self.assertTrue(report["diagnostics"])

    def test_snapshot_is_deterministic_and_workspace_portable(self) -> None:
        (self.root / "main.rpr").write_text("make answer := 42\n", encoding="utf-8")
        first = build_nexus_report(self.root)
        relocated = Path(self.temporary.name) / "relocated" / self.root.name
        relocated.mkdir(parents=True)
        (relocated / "main.rpr").write_text("make answer := 42\n", encoding="utf-8")
        second = build_nexus_report(relocated)
        self.assertEqual(
            first["provenance"]["snapshot_sha256"],
            second["provenance"]["snapshot_sha256"],
        )

    def test_unsupported_manifest_fails_closed_and_is_reported(self) -> None:
        (self.root / "main.rpr").write_text("make answer := 42\n", encoding="utf-8")
        (self.root / "reaper.project.json").write_text(
            '{"schema":"reaper.project.v99","name":"Unsupported"}',
            encoding="utf-8",
        )
        report = build_nexus_report(self.root)
        self.assertEqual(report["status"], "issues")
        self.assertFalse(report["ok"])
        self.assertTrue(report["diagnostics"])


if __name__ == "__main__":
    unittest.main()
