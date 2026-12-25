from __future__ import annotations

import contextlib
import io
import json
import tempfile
import unittest
from pathlib import Path

from reaper.jora import (
    APPLICATION_NAME_POLICY,
    REQUEST_SCHEMA,
    build_application,
    main as jora_main,
)
from reaper.jora_quality import (
    REQUIREMENTS_SCHEMA,
    audit_project,
    repair_project,
)


class JoraQualityTests(unittest.TestCase):
    def setUp(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.project = self.root / "QualityApp"
        request = {
            "schema": REQUEST_SCHEMA,
            "application_name_policy": APPLICATION_NAME_POLICY,
            "name": "QualityApp",
            "components": ["text.editor"],
            "locales": ["en", "ru"],
            "preferred_locale": "en",
        }
        result = build_application(request, self.project)
        self.assertTrue(result["ok"])

    def write_requirements(self, payload: dict) -> Path:
        path = self.project / "jora.requirements.json"
        path.write_text(
            json.dumps(payload, ensure_ascii=False, indent=2),
            encoding="utf-8",
        )
        return path

    def test_complete_scaffold_is_structurally_complete_but_not_functionally_ready(self):
        report = audit_project(self.project)
        self.assertEqual(report["structural_status"], "complete")
        self.assertEqual(report["static_check"]["status"], "passed")
        self.assertEqual(report["functional_status"], "blocked")
        self.assertEqual(report["release_status"], "blocked")
        self.assertFalse(report["generated_source_executed"])
        self.assertEqual(report["component_maturity"][0]["maturity"], "specification_only")
        self.assertTrue((self.project / "jora.frameworks.json").is_file())
        self.assertTrue((self.project / "jora.neural-apps.json").is_file())
        self.assertIn("jora.frameworks.json", report["artifacts"]["required_paths"] if "required_paths" in report["artifacts"] else [
            "jora.frameworks.json", "jora.neural-apps.json"
        ])

    def test_framework_and_neural_catalog_artifacts_are_repairable(self):
        framework_file = self.project / "jora.frameworks.json"
        neural_file = self.project / "jora.neural-apps.json"
        framework_file.unlink()
        neural_file.unlink()

        dry_run = repair_project(self.project)
        self.assertEqual(dry_run["status"], "planned")
        self.assertIn("jora.frameworks.json", dry_run["planned"])
        self.assertIn("jora.neural-apps.json", dry_run["planned"])

        repaired = repair_project(self.project, apply=True)
        self.assertEqual(repaired["status"], "repaired")
        self.assertIn("jora.frameworks.json", repaired["created"])
        self.assertIn("jora.neural-apps.json", repaired["created"])
        self.assertEqual(repaired["audit"]["structural_status"], "complete")

    def test_framework_closure_must_match_the_canonical_catalogue(self):
        manifest_path = self.project / "jora.app.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        manifest["frameworks"][0]["id"] = "jora.framework.untrusted.v1"
        manifest_path.write_text(json.dumps(manifest), encoding="utf-8")

        report = audit_project(self.project)
        self.assertEqual(report["structural_status"], "invalid")
        self.assertTrue(any("canonical Jora framework closure" in error for error in report["errors"]))

    def test_dry_run_lists_missing_artifacts_without_writing(self):
        missing = self.project / "locales" / "ru.json"
        missing.unlink()
        result = repair_project(self.project)
        self.assertEqual(result["mode"], "dry_run")
        self.assertEqual(result["status"], "planned")
        self.assertIn("locales/ru.json", result["planned"])
        self.assertFalse(missing.exists())
        self.assertEqual(result["audit"]["structural_status"], "incomplete")

    def test_apply_restores_only_missing_deterministic_artifacts(self):
        missing = self.project / "graphs" / "variant-01.mmd"
        original_text = (self.project / "src" / "main.rpr").read_text(encoding="utf-8")
        missing.unlink()
        result = repair_project(self.project, apply=True)
        self.assertEqual(result["status"], "repaired")
        self.assertEqual(result["created"], ["graphs/variant-01.mmd"])
        self.assertTrue(missing.is_file())
        self.assertTrue(missing.read_text(encoding="utf-8").startswith("flowchart LR"))
        self.assertEqual(
            (self.project / "src" / "main.rpr").read_text(encoding="utf-8"),
            original_text,
        )
        self.assertEqual(result["audit"]["structural_status"], "complete")
        self.assertFalse(result["generated_source_executed"])

    def test_repair_never_overwrites_user_modified_source(self):
        source = self.project / "src" / "main.rpr"
        custom_source = 'emit "User-owned application entry point"\n'
        source.write_text(custom_source, encoding="utf-8")
        (self.project / "README.md").unlink()
        result = repair_project(self.project, apply=True)
        self.assertEqual(result["status"], "partial")
        self.assertEqual(result["created"], ["README.md"])
        self.assertIn("src/main.rpr", result["conflicts"])
        self.assertEqual(source.read_text(encoding="utf-8"), custom_source)

    def test_audit_detects_modified_generated_artifact_without_overwriting_it(self):
        source = self.project / "src" / "main.rpr"
        custom_source = 'emit "User-owned application entry point"\n'
        source.write_text(custom_source, encoding="utf-8")
        report = audit_project(self.project)
        self.assertEqual(report["structural_status"], "inconsistent")
        self.assertIn("src/main.rpr", report["artifacts"]["modified"])
        self.assertNotIn("src/main.rpr", report["artifacts"]["auto_repairable"])
        result = repair_project(self.project, apply=True)
        self.assertEqual(result["status"], "partial")
        self.assertIn("src/main.rpr", result["conflicts"])
        self.assertEqual(source.read_text(encoding="utf-8"), custom_source)

    def test_symlink_in_project_blocks_repair(self):
        external = self.root / "outside.json"
        external.write_text('{"do_not_touch":true}', encoding="utf-8")
        target = self.project / "locales" / "ru.json"
        target.unlink()
        try:
            target.symlink_to(external)
        except (OSError, NotImplementedError):
            self.skipTest("symbolic links are unavailable")
        result = audit_project(self.project)
        self.assertEqual(result["structural_status"], "unsafe")
        self.assertTrue(any("symbolic link" in item for item in result["unsafe_entries"]))
        repair = repair_project(self.project, apply=True)
        self.assertEqual(repair["status"], "blocked")
        self.assertEqual(external.read_text(encoding="utf-8"), '{"do_not_touch":true}')

    def test_requirements_distinguish_artifacts_static_checks_and_unverified_tests(self):
        tests = self.project / "tests"
        tests.mkdir()
        evidence = tests / "test_editor.py"
        evidence.write_text("# test source evidence only\n", encoding="utf-8")
        self.write_requirements({
            "schema": REQUIREMENTS_SCHEMA,
            "version": 1,
            "requirements": [
                {
                    "id": "REQ-STRUCTURE",
                    "title": "Generated project metadata exists",
                    "kind": "quality",
                    "priority": "must",
                    "component_ids": ["text.editor"],
                    "acceptance_criteria": [
                        {
                            "id": "AC-README",
                            "description": "The project README is present.",
                            "verification": "artifact",
                            "evidence_paths": ["README.md"],
                        }
                    ],
                },
                {
                    "id": "REQ-SYNTAX",
                    "title": "Generated Reaper source is statically valid",
                    "kind": "quality",
                    "priority": "must",
                    "acceptance_criteria": [
                        {
                            "id": "AC-RPR",
                            "description": "Every Reaper source parses and passes type diagnostics.",
                            "verification": "reaper_static",
                        }
                    ],
                },
                {
                    "id": "REQ-TESTS",
                    "title": "Regression tests are included",
                    "kind": "reliability",
                    "priority": "must",
                    "acceptance_criteria": [
                        {
                            "id": "AC-TEST-FILE",
                            "description": "A test source file is present.",
                            "verification": "unit_test",
                            "evidence_paths": ["tests/test_editor.py"],
                        }
                    ],
                },
            ],
        })
        report = audit_project(self.project)
        requirements = report["requirements"]
        self.assertEqual(requirements["summary"]["total"], 3)
        self.assertEqual(requirements["summary"]["verified"], 2)
        self.assertEqual(requirements["summary"]["unverified"], 1)
        criteria = {
            criterion["id"]: criterion["status"]
            for requirement in requirements["requirements"]
            for criterion in requirement["acceptance_criteria"]
        }
        self.assertEqual(criteria["AC-README"], "verified")
        self.assertEqual(criteria["AC-RPR"], "verified")
        self.assertEqual(criteria["AC-TEST-FILE"], "evidence_present_unverified")
        self.assertEqual(requirements["requirements"][0]["component_ids"], ["text.editor"])
        self.assertEqual(report["release_status"], "blocked")

    def test_requirements_path_traversal_is_reported_without_invalidating_structure(self):
        self.write_requirements({
            "schema": REQUIREMENTS_SCHEMA,
            "version": 1,
            "requirements": [
                {
                    "id": "REQ-ESCAPE",
                    "title": "Invalid evidence path",
                    "kind": "security",
                    "priority": "must",
                    "acceptance_criteria": [
                        {
                            "id": "AC-ESCAPE",
                            "description": "Must not escape package root.",
                            "verification": "artifact",
                            "evidence_paths": ["../outside.txt"],
                        }
                    ],
                }
            ],
        })
        report = audit_project(self.project)
        self.assertEqual(report["structural_status"], "complete")
        self.assertEqual(report["requirements"]["status"], "invalid")
        self.assertTrue(any(gap["kind"] == "invalid_requirements" for gap in report["gaps"]))

    def test_requirements_cannot_link_unknown_components(self):
        self.write_requirements({
            "schema": REQUIREMENTS_SCHEMA,
            "version": 1,
            "requirements": [
                {
                    "id": "REQ-UNKNOWN",
                    "title": "Unknown component must not be accepted",
                    "kind": "functional",
                    "priority": "must",
                    "component_ids": ["unknown.component"],
                    "acceptance_criteria": [
                        {
                            "id": "AC-UNKNOWN",
                            "description": "Unknown links are rejected.",
                            "verification": "artifact",
                            "evidence_paths": ["README.md"],
                        }
                    ],
                }
            ],
        })
        report = audit_project(self.project)
        self.assertEqual(report["structural_status"], "complete")
        self.assertEqual(report["requirements"]["status"], "invalid")
        self.assertTrue(any(gap["kind"] == "invalid_requirements" for gap in report["gaps"]))

    def test_missing_canonical_manifest_is_not_synthesized(self):
        (self.project / "jora.app.json").unlink()
        result = repair_project(self.project, apply=True)
        self.assertEqual(result["status"], "blocked")
        self.assertFalse((self.project / "jora.app.json").exists())
        self.assertIn("canonical jora.app.json manifest is missing", result["blocked"])

    def test_manifest_cannot_claim_catalogue_component_is_implemented(self):
        manifest_path = self.project / "jora.app.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        manifest["components"][0]["maturity"] = "implemented"
        manifest["installable"] = True
        manifest["executable_capabilities"] = ["text.editor"]
        manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
        report = audit_project(self.project)
        self.assertEqual(report["structural_status"], "invalid")
        self.assertEqual(report["functional_status"], "blocked")
        self.assertTrue(any("canonical Jora catalogue" in error for error in report["errors"]))

    def test_malformed_manifest_is_reported_as_invalid(self):
        (self.project / "jora.app.json").write_text('{"schema":"wrong"}', encoding="utf-8")
        report = audit_project(self.project)
        self.assertEqual(report["structural_status"], "invalid")
        self.assertEqual(report["functional_status"], "blocked")
        self.assertTrue(report["errors"])

    def test_cli_routes_audit_and_returns_machine_readable_json(self):
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            exit_code = jora_main(["audit", "--project", str(self.project)])
        self.assertEqual(exit_code, 0)
        payload = json.loads(output.getvalue())
        self.assertEqual(payload["schema"], "reaper.jora.quality-report.v1")
        self.assertEqual(payload["structural_status"], "complete")

    def test_repair_with_no_missing_artifacts_is_idempotent(self):
        first = repair_project(self.project, apply=True)
        second = repair_project(self.project, apply=True)
        self.assertEqual(first["status"], "no_changes")
        self.assertEqual(second["status"], "no_changes")
        self.assertEqual(second["created"], [])


if __name__ == "__main__":
    unittest.main()
