from __future__ import annotations

import hashlib
import json
import unittest

from reaper.apps.common import ApplicationInputError
from reaper.apps.application_forge import run


HEAD = "0123456789abcdef0123456789abcdef01234567"


def request(*, task="analyze", domain="visual", requirements=None, inventory=None):
    return {
        "task": task,
        "project": {
            "id": "visual-workbench",
            "name": "Visual Workbench",
            "domain": domain,
            "version": "0.1.0",
            "targets": ["windows-x86_64", "linux-x86_64"],
        },
        "requirements": requirements if requirements is not None else [{
            "id": "svg-export",
            "title": "Export safe SVG assets",
            "description": "Create deterministic, escaped SVG assets from declarative primitives.",
            "capability_id": "visual.svg-primitives",
            "acceptance": ["Produces valid SVG", "Escapes untrusted text"],
        }],
        "inventory": inventory or {},
    }


class ApplicationForgeTests(unittest.TestCase):
    def test_catalog_exposes_five_domains_and_bounded_recipes(self):
        result = run({"task": "catalog"})
        self.assertEqual(result["schema"], "reaper.application-forge.catalog.v1")
        self.assertEqual([item["id"] for item in result["domains"]], ["publish", "visual", "audio", "motion", "foundry"])
        recipes = {item["id"]: item for item in result["registered_capability_recipes"]}
        self.assertEqual(recipes["visual.svg-primitives"]["maturity"], "bounded")
        self.assertEqual(recipes["motion.ffmpeg-render-plan"]["maturity"], "plan_only")
        self.assertNotIn("audio.ui-sfx-wav", recipes)

    def test_empty_inventory_finds_source_test_ci_and_contract_gaps(self):
        result = run(request())
        self.assertEqual(result["summary"]["blocked"], 1)
        self.assertEqual(result["requirements"][0]["status"], "blocked")
        gaps = {item["code"]: item["action"] for item in result["requirements"][0]["gaps"]}
        self.assertEqual(gaps["missing-source"], "generate-bounded-adapter")
        self.assertIn("missing-test", gaps)
        self.assertIn("missing-current-passing-build-check", gaps)
        self.assertEqual(result["release_decision"], "not-certified")
        self.assertEqual(result["trust_level"], "caller-reported-unattested")

    def test_candidate_requires_artifacts_and_current_passing_checks_for_every_target(self):
        artifacts = [
            {"path": "contracts/svg.json", "kind": "contract", "sha256": "a" * 64, "requirement_ids": ["svg-export"]},
            {"path": "src/svg.rpr", "kind": "source", "sha256": "b" * 64, "requirement_ids": ["svg-export"]},
            {"path": "tests/test_svg.py", "kind": "test", "sha256": "c" * 64, "requirement_ids": ["svg-export"]},
            {"path": "docs/svg.md", "kind": "docs", "sha256": "d" * 64, "requirement_ids": ["svg-export"]},
        ]
        checks = []
        for kind in ("test", "build", "security"):
            for target in ("windows-x86_64", "linux-x86_64"):
                checks.append({
                    "id": f"{kind}-{target}", "kind": kind, "outcome": "passed",
                    "commit_sha": HEAD, "targets": [target], "requirement_ids": ["svg-export"],
                })
        result = run(request(inventory={"head_commit": HEAD, "artifacts": artifacts, "checks": checks}))
        self.assertEqual(result["requirements"][0]["status"], "candidate-for-independent-review")
        self.assertEqual(result["summary"]["evidence_slot_coverage_percent"], 100.0)
        self.assertEqual(result["release_decision"], "not-certified")

    def test_one_target_check_cannot_certify_a_multi_target_requirement(self):
        checks = [
            {"id": "test-linux", "kind": "test", "outcome": "passed", "commit_sha": HEAD,
             "targets": ["linux-x86_64"], "requirement_ids": ["svg-export"]},
            {"id": "build-linux", "kind": "build", "outcome": "passed", "commit_sha": HEAD,
             "targets": ["linux-x86_64"], "requirement_ids": ["svg-export"]},
            {"id": "security-linux", "kind": "security", "outcome": "passed", "commit_sha": HEAD,
             "targets": ["linux-x86_64"], "requirement_ids": ["svg-export"]},
        ]
        result = run(request(inventory={"head_commit": HEAD, "checks": checks}))
        report = result["requirements"][0]
        self.assertEqual(report["status"], "blocked")
        gaps = {item["code"]: item for item in report["gaps"]}
        self.assertEqual(gaps["missing-current-passing-test-check"]["missing_targets"], ["windows-x86_64"])

    def test_stale_and_failed_checks_do_not_count(self):
        result = run(request(inventory={
            "head_commit": HEAD,
            "checks": [
                {"id": "stale", "kind": "test", "outcome": "passed", "commit_sha": "f" * 40,
                 "targets": ["windows-x86_64"], "requirement_ids": ["svg-export"]},
                {"id": "failed", "kind": "build", "outcome": "failed", "commit_sha": HEAD,
                 "targets": ["windows-x86_64"], "requirement_ids": ["svg-export"]},
            ],
        }))
        check_ids = result["requirements"][0]["checks"]
        self.assertEqual(check_ids["test"], [])
        self.assertEqual(check_ids["build"], [])

    def test_dependency_graph_is_ordered_and_cycles_rejected(self):
        requirements = [
            {"id": "export", "title": "Export", "description": "Export files", "acceptance": ["valid output"], "depends_on": ["document"]},
            {"id": "document", "title": "Document", "description": "Create document", "acceptance": ["valid model"]},
        ]
        result = run(request(task="plan", requirements=requirements))
        order = result["plan"]["execution_order"]
        first_document = next(i for i, item in enumerate(order) if item.startswith("document."))
        first_export = next(i for i, item in enumerate(order) if item.startswith("export."))
        self.assertLess(first_document, first_export)
        cyclic = [
            {"id": "a", "title": "A", "depends_on": ["b"]},
            {"id": "b", "title": "B", "depends_on": ["a"]},
        ]
        with self.assertRaisesRegex(ApplicationInputError, "cycle"):
            run(request(requirements=cyclic))

    def test_scaffold_includes_an_empty_workspace_evidence_manifest(self):
        result = run(request(task="scaffold"))
        files = {item["path"]: item for item in result["files"]}
        path = ".reaper/application-forge-evidence.json"
        self.assertIn(path, files)
        evidence = json.loads(files[path]["content"])
        self.assertEqual(evidence, {
            "schema": "reaper.application-forge.evidence.v1",
            "version": 1,
            "artifacts": [],
            "checks": [],
        })
        self.assertEqual(
            files[path]["sha256"],
            hashlib.sha256(files[path]["content"].encode("utf-8")).hexdigest(),
        )

    def test_scaffold_returns_hashed_files_and_only_registered_adapter_code(self):
        result = run(request(task="scaffold"))
        files = {item["path"]: item for item in result["files"]}
        self.assertIn("README.md", files)
        self.assertIn("application.json", files)
        self.assertIn("docs/requirements.md", files)
        self.assertIn("tests/acceptance-matrix.json", files)
        self.assertIn("src/adapters/svg-export.rpr", files)
        self.assertIn("examples/svg-export.json", files)
        adapter = files["src/adapters/svg-export.rpr"]["content"]
        self.assertIn('app_run("content_foundry", payload)', adapter)
        self.assertNotIn("exec(", adapter)
        for item in result["files"]:
            digest = hashlib.sha256(item["content"].encode("utf-8")).hexdigest()
            self.assertEqual(item["sha256"], digest)
        self.assertIn("no-write-performed", result["write_policy"])

    def test_unknown_capability_does_not_receive_generated_source_stub(self):
        req = [{
            "id": "raw-development", "title": "Develop RAW photos",
            "description": "Non-destructive RAW pipeline", "acceptance": ["roundtrip fixture"],
            "capability_id": "visual.raw-development",
        }]
        result = run(request(task="scaffold", requirements=req))
        paths = {item["path"] for item in result["files"]}
        self.assertNotIn("src/adapters/raw-development.rpr", paths)
        actions = {item["action"] for item in result["plan"]["steps"]}
        self.assertIn("implement-domain-engine", actions)

    def test_path_traversal_and_duplicate_evidence_are_rejected(self):
        with self.assertRaisesRegex(ApplicationInputError, "unsafe"):
            run(request(inventory={"artifacts": [{"path": "../escape", "kind": "source", "requirement_ids": ["svg-export"]}]}))
        with self.assertRaisesRegex(ApplicationInputError, "duplicate artifact path"):
            run(request(inventory={"artifacts": [
                {"path": "src/main.rpr", "kind": "source", "requirement_ids": ["svg-export"]},
                {"path": "src/main.rpr", "kind": "test", "requirement_ids": ["svg-export"]},
            ]}))

    def test_unknown_requirement_references_and_target_mismatch_are_rejected(self):
        with self.assertRaisesRegex(ApplicationInputError, "unknown requirement"):
            run(request(inventory={"artifacts": [{"path": "src/a.rpr", "kind": "source", "requirement_ids": ["ghost"]}]}))
        bad = [{"id": "svg-export", "title": "SVG", "targets": ["macos-arm64"]}]
        with self.assertRaisesRegex(ApplicationInputError, "outside the project matrix"):
            run(request(requirements=bad))

    def test_empty_acceptance_criteria_blocks_implementation(self):
        result = run(request(requirements=[{"id": "missing-spec", "title": "Unspecified feature"}]))
        gap_codes = {item["code"] for item in result["requirements"][0]["gaps"]}
        self.assertIn("missing-description", gap_codes)
        self.assertIn("missing-acceptance-criteria", gap_codes)

    def test_request_limits_and_unknown_task_fail_closed(self):
        with self.assertRaisesRegex(ApplicationInputError, "task must be"):
            run({"task": "run-shell"})
        with self.assertRaises(ApplicationInputError):
            run(request(requirements=[{"id": f"r{i}", "title": "too many"} for i in range(513)]))

    def test_minimum_evidence_gates_cannot_be_disabled_by_request(self):
        req = [{
            "id": "bare-feature", "title": "Bare feature", "description": "A fully described feature.",
            "acceptance": ["measurable outcome"], "required_artifacts": [], "required_checks": [],
        }]
        result = run(request(requirements=req))
        codes = {item["code"] for item in result["requirements"][0]["gaps"]}
        self.assertTrue({"missing-contract", "missing-source", "missing-test", "missing-docs"}.issubset(codes))
        self.assertTrue({"missing-current-passing-test-check", "missing-current-passing-build-check", "missing-current-passing-security-check"}.issubset(codes))

    def test_adapter_generation_waits_for_complete_requirement_specification(self):
        req = [{"id": "svg-export", "title": "SVG export", "capability_id": "visual.svg-primitives"}]
        result = run(request(task="scaffold", requirements=req))
        paths = {item["path"] for item in result["files"]}
        self.assertNotIn("src/adapters/svg-export.rpr", paths)
        actions = {item["action"] for item in result["plan"]["steps"]}
        self.assertIn("defer-implementation-until-specification", actions)

    def test_unhashable_or_malformed_values_return_contract_errors(self):
        bad_domain = request()
        bad_domain["project"]["domain"] = []
        with self.assertRaises(ApplicationInputError):
            run(bad_domain)
        bad_kind = request(inventory={"artifacts": [{"path": "src/a.rpr", "kind": [], "requirement_ids": []}]})
        with self.assertRaises(ApplicationInputError):
            run(bad_kind)
        bad_priority = request(requirements=[{"id": "x", "title": "X", "priority": []}])
        with self.assertRaises(ApplicationInputError):
            run(bad_priority)

    def test_request_contract_rejects_unknown_fields_and_duplicate_list_values(self):
        extra = request()
        extra["untrusted_mode"] = True
        with self.assertRaisesRegex(ApplicationInputError, "unsupported field"):
            run(extra)
        duplicate_targets = request()
        duplicate_targets["project"]["targets"] = ["linux-x86_64", "linux-x86_64"]
        with self.assertRaisesRegex(ApplicationInputError, "duplicate value"):
            run(duplicate_targets)


    def test_catalog_contains_the_50_source_profiles_and_feature_inventory(self):
        result = run({"task": "catalog"})
        source = result["offline_content_source_catalog"]
        self.assertEqual(source["schema"], "reaper.offline-content-source-catalog.v1")
        self.assertEqual(len(source["tools"]), 50)
        self.assertEqual(
            {item["id"] for item in source["domains"]},
            {"publish", "visual", "audio", "motion", "foundry"},
        )
        self.assertGreaterEqual(sum(len(item["capabilities"]) for item in source["tools"]), 180)
        self.assertIn("blender-3d", {item["id"] for item in source["tools"]})
        self.assertIn("blender-grease-pencil", {item["id"] for item in source["tools"]})
        self.assertIn("audacity-plugin-stack", {item["id"] for item in source["tools"]})

    def test_decompose_creates_traceable_visual_requirements_and_follow_on_request(self):
        result = run({
            "task": "decompose",
            "project": {
                "id": "visual-suite", "name": "Visual Suite", "domain": "visual",
                "version": "0.1.0", "targets": ["windows-x86_64", "linux-x86_64"],
            },
            "source_tool_ids": ["gimp", "krita"],
        })
        self.assertEqual(result["schema"], "reaper.application-forge.decomposition.v1")
        self.assertEqual({item["id"] for item in result["selected_tools"]}, {"gimp", "krita"})
        self.assertEqual(result["requirement_count"], 9)
        self.assertTrue(all(item["source_tool_id"] in {"gimp", "krita"} for item in result["requirements"]))
        self.assertTrue(all(item["source_feature_id"].startswith("cap-") for item in result["requirements"]))
        self.assertEqual(result["follow_on_request"]["task"], "analyze")
        analysis = run(result["follow_on_request"])
        self.assertEqual(analysis["summary"]["requirement_count"], result["requirement_count"])
        self.assertEqual(analysis["requirements"][0]["source_tool_id"], result["requirements"][0]["source_tool_id"])

    def test_decompose_defaults_to_all_tool_profiles_in_the_selected_domain(self):
        result = run({
            "task": "decompose",
            "project": {"id": "audio-suite", "name": "Audio Suite", "domain": "audio"},
        })
        self.assertEqual(result["domain"], "audio")
        self.assertGreaterEqual(len(result["selected_tools"]), 6)
        self.assertEqual(
            len(result["requirements"]),
            sum(item["capability_count"] for item in result["selected_tools"]),
        )

    def test_source_profile_ids_are_paired_and_deterministic(self):
        project = {
            "id": "visual-suite", "name": "Visual Suite", "domain": "visual",
            "targets": ["linux-x86_64"],
        }
        missing_pair = [{
            "id": "gimp.cap-01", "title": "GIMP: layer support",
            "description": "Implement layer editing.", "acceptance": ["layer state roundtrips"],
            "source_tool_id": "gimp",
        }]
        with self.assertRaisesRegex(ApplicationInputError, "both source_tool_id"):
            run(request(requirements=missing_pair))
        wrong_id = [{
            "id": "wrong-id", "title": "GIMP: layer support",
            "description": "Implement layer editing.", "acceptance": ["layer state roundtrips"],
            "source_tool_id": "gimp", "source_feature_id": "cap-01",
        }]
        with self.assertRaisesRegex(ApplicationInputError, "must equal source_tool_id"):
            run(request(requirements=wrong_id))

    def test_catalog_rejects_decomposition_only_fields(self):
        with self.assertRaisesRegex(ApplicationInputError, "only valid for decompose"):
            run({"task": "catalog", "source_tool_ids": ["gimp"]})

    def test_decompose_rejects_unknown_or_wrong_domain_source_profiles(self):
        base = {"task": "decompose", "project": {"id": "visual-suite", "name": "Visual", "domain": "visual"}}
        with self.assertRaisesRegex(ApplicationInputError, "unknown source tool"):
            run({**base, "source_tool_ids": ["not-a-tool"]})
        with self.assertRaisesRegex(ApplicationInputError, "do not belong to project domain"):
            run({**base, "source_tool_ids": ["audacity-editor"]})

if __name__ == "__main__":
    unittest.main()
