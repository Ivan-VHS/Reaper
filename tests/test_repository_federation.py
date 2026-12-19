from __future__ import annotations

import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MANIFEST_PATH = ROOT / "ecosystem" / "repository_federation.v2.json"

EXPECTED_MODULES = {
    "pytyliki": ("ecosystem/pytyliki.rpr", 5),
    "oplague": ("ecosystem/oplague.rpr", 5),
    "ventusample": ("ecosystem/ventusample.rpr", 5),
    "duck": ("ecosystem/duck.rpr", 5),
    "kaskad": ("ecosystem/kaskad.rpr", 5),
    "ynifed": ("ecosystem/ynifed.rpr", 5),
    "memento": ("ecosystem/memento.rpr", 5),
    "sam": ("ecosystem/sam.rpr", 5),
    "kungen": ("ecosystem/kungen.rpr", 5),
}


class RepositoryFederationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.manifest = json.loads(MANIFEST_PATH.read_text(encoding="utf-8"))

    def test_manifest_has_nine_peers_and_forty_five_systems(self) -> None:
        self.assertEqual(self.manifest["schema"], "reaper.repository-federation.v2")
        self.assertEqual(self.manifest["repository_count"], 9)
        self.assertEqual(self.manifest["systems_per_repository"], 5)
        self.assertEqual(self.manifest["total_systems"], 45)
        self.assertEqual(len(self.manifest["repositories"]), 9)

    def test_every_peer_has_a_pinned_revision_and_five_unique_systems(self) -> None:
        seen_systems: set[str] = set()
        for entry in self.manifest["repositories"]:
            self.assertIn(entry["id"], EXPECTED_MODULES)
            self.assertEqual(entry["module"], EXPECTED_MODULES[entry["id"]][0])
            self.assertEqual(len(entry["systems"]), EXPECTED_MODULES[entry["id"]][1])
            self.assertGreaterEqual(len(entry["baseline_revision"]), 40)
            self.assertIn(len(entry["baseline_revision"]), (40, 64))
            self.assertFalse(seen_systems.intersection(entry["systems"]))
            seen_systems.update(entry["systems"])
            module_path = ROOT / entry["module"]
            self.assertTrue(module_path.is_file(), f"missing Reaper module: {entry['module']}")
        self.assertEqual(len(seen_systems), 45)

    def test_module_surface_exports_five_system_catalog(self) -> None:
        expected_api = {
            "pytyliki": ("validate_profile", "measurement_plan", "validate_measurement", "memory_budget_admit", "abi_compatible"),
            "oplague": ("device_fact_valid", "package_manifest_valid", "hardware_id_relation", "signature_metadata_valid", "inspection_plan"),
            "ventusample": ("session_valid", "timebase_valid", "pack_manifest_valid", "chop_plan", "analysis_valid"),
            "duck": ("boot_contract_valid", "service_graph_valid", "capability_request_valid", "update_gate", "hardware_snapshot_valid"),
            "kaskad": ("k3_groups_valid", "k3_add", "claim_record_valid", "experiment_record_valid", "proof_result_gate"),
            "ynifed": ("decision_record_valid", "yni_graph_valid", "nql_plan_valid", "ynq_record_valid", "proof_admit"),
            "memento": ("sticker_valid", "transition_allowed", "notification_projection", "workspace_valid", "restore_guard"),
            "sam": ("repository_manifest_valid", "checks_gate", "pull_request_gate", "dependency_graph_valid", "auto_merge_plan"),
            "kungen": ("technique_record_valid", "catalog_valid", "practice_session_valid", "safety_gate", "source_reference_valid"),
        }
        for repo_id, api_names in expected_api.items():
            module = ROOT / EXPECTED_MODULES[repo_id][0]
            source = module.read_text(encoding="utf-8")
            self.assertIn("export craft systems()", source)
            for name in api_names:
                self.assertIn(f"export craft {name}(", source, f"{repo_id}: missing {name}")

    def test_effect_boundaries_are_explicit(self) -> None:
        boundaries = self.manifest["effect_boundaries"]
        self.assertTrue(any("network access" in item for item in boundaries))
        self.assertTrue(any("repository writes" in item for item in boundaries))
        self.assertTrue(any("driver installation" in item for item in boundaries))
        self.assertTrue(any("audio renderer" in item for item in boundaries))
        self.assertTrue(any("wall clock" in item for item in boundaries))
        self.assertTrue(any("qualified supervision" in item for item in boundaries))

    def test_reference_smoke_covers_all_peer_modules(self) -> None:
        source = (ROOT / "examples" / "ecosystem_federation_smoke.rpr").read_text(encoding="utf-8")
        for repo_id in EXPECTED_MODULES:
            self.assertIn(f'../ecosystem/{repo_id}.rpr', source)
        self.assertIn("REAPER_ECOSYSTEM_FEDERATION_SMOKE:PASS", source)


if __name__ == "__main__":
    unittest.main()
