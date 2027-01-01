import json
import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
MANIFEST = ROOT / "ecosystem" / "github_fleet.v1.json"
FLEET_SOURCE = ROOT / "ecosystem" / "github_fleet.v1.rpr"
POTREBY_SOURCE = ROOT / "ecosystem" / "potreby.rpr"

EXPECTED_REPOSITORIES = {
    "reaper", "pytyliki", "oplague", "ventusample", "dak",
    "kaskad", "sam", "kungen", "potreby", "builder-upt",
    "dind", "noi", "hopeyourise",
}
EXPECTED_PUBLIC_FAMILIES = {
    "jora.framework.kapsul.v1",
    "jora.framework.estromo.v1",
    "jora.framework.pzero.v1",
    "jora.framework.odin-odin.v1",
    "jora.framework.hwgx.v1",
    "jora.framework.zozo.v1",
}


def load_manifest():
    return json.loads(MANIFEST.read_text(encoding="utf-8"))


class GithubFleetManifestTests(unittest.TestCase):
    def test_manifest_schema_and_snapshot(self):
        manifest = load_manifest()
        self.assertEqual(manifest["schema"], "reaper.github-fleet-control.v1")
        self.assertEqual(manifest["snapshot_date"], "2027-01-01")
        self.assertEqual(manifest["control_plane"]["language"], "Reaper")
        self.assertEqual(manifest["control_plane"]["repository"], "Ivan-VHS/Reaper")

    def test_all_thirteen_connected_repositories_are_present_once(self):
        repositories = load_manifest()["repositories"]
        ids = [item["id"] for item in repositories]
        self.assertEqual(set(ids), EXPECTED_REPOSITORIES)
        self.assertEqual(len(ids), len(set(ids)))
        self.assertEqual(len(repositories), 13)
        for item in repositories:
            self.assertRegex(item["head_sha"], re.compile(r"^[0-9a-f]{40,64}$"))
            self.assertEqual(item["default_branch"], "main")

    def test_language_owners_are_known_repositories(self):
        for surface in load_manifest()["language_surfaces"]:
            self.assertTrue(surface["repositories"], surface["name"])
            self.assertTrue(set(surface["repositories"]).issubset(EXPECTED_REPOSITORIES), surface["name"])
        surfaces = {item["name"]: item for item in load_manifest()["language_surfaces"]}
        self.assertEqual(set(surfaces["HTML / CSS / JavaScript"]["repositories"]), {"pytyliki", "oplague"})

    def test_public_framework_registry_stays_at_six_jora_families(self):
        registry = load_manifest()["framework_registry"]
        families = registry["public_families"]
        self.assertEqual(registry["public_framework_count"], 6)
        self.assertEqual({item["id"] for item in families}, EXPECTED_PUBLIC_FAMILIES)
        self.assertEqual(len(families), 6)

    def test_internal_framework_sets_are_not_public_selectors(self):
        sets = load_manifest()["framework_registry"]["internal_source_sets"]
        self.assertEqual(sets["source_readme_family"]["count"], 11)
        self.assertEqual(sets["next10"]["count"], 10)
        self.assertEqual(sets["portfolio_dom"]["count"], 8)
        self.assertEqual(sets["portfolio_standalone"]["count"], 18)
        self.assertEqual(sets["portfolio_federation_metadata"]["count"], 20)
        self.assertEqual(sets["language_subsystems"]["count"], 14)
        self.assertEqual(sets["integration_surfaces"]["count"], 19)
        self.assertEqual(sets["peer_framework_contract"]["count"], 8)
        self.assertIn("Do not sum", load_manifest()["framework_registry"]["counting_rule"])

    def test_audio_and_os_authority_remain_in_owning_projects(self):
        domains = {item["id"]: item for item in load_manifest()["module_domains"]}
        self.assertIn("ventusample", domains["audio-production"]["owners"])
        self.assertIn("Audio implementation modules stay exclusively in VentuSample.",
                      domains["audio-production"]["restriction"])
        self.assertIn("dak", domains["os-platform"]["owners"])
        dak = next(item for item in load_manifest()["repositories"] if item["id"] == "dak")
        self.assertIn("Duck OS", dak["native_authority"])

    def test_legacy_federation_is_not_misrepresented_as_current_fleet(self):
        legacy = load_manifest()["legacy_registry_compatibility"]["legacy_federation"]
        self.assertEqual(legacy["status"], "legacy_compatibility_matrix")
        self.assertIn("includes Ynifed and MEMENTO and omits Potreby", legacy["note"])

    def test_improvement_policy_requires_reaper_source_and_evidence(self):
        policy = load_manifest()["improvement_policy"]
        self.assertEqual(policy["default_source"], "Reaper .rpr")
        self.assertEqual(policy["canonical_repository"], "Ivan-VHS/Reaper")
        self.assertIn("positive/negative/boundary tests", policy["required_outputs"])
        self.assertGreaterEqual(len(policy["promotion_gate"]), 6)

    def test_reaper_sources_include_all_repositories_and_potreby_adapter(self):
        fleet_source = FLEET_SOURCE.read_text(encoding="utf-8")
        potreby_source = POTREBY_SOURCE.read_text(encoding="utf-8")
        self.assertIn("REAPER_GITHUB_FLEET_CONTROL_V1:PASS", fleet_source)
        self.assertIn("FLEET_REPOSITORY_COUNT := 9", fleet_source)
        for repo_id in EXPECTED_REPOSITORIES:
            self.assertIn(f'"{repo_id}"', fleet_source)
        self.assertIn("POTREBY_REAPER_ADAPTER_V1:CONTRACT_ONLY", potreby_source)
        self.assertIn('PRIMARY_RUNTIME := "C++20"', potreby_source)
        self.assertIn('REAPER_EXECUTION_AUTHORITY := "none"', potreby_source)

    def test_all_peers_expose_shared_ui_scene_contract(self):
        module = load_manifest()["framework_registry"]["internal_source_sets"]["peer_framework_contract"]
        self.assertEqual(set(module["repositories"]), EXPECTED_REPOSITORIES - {"reaper"})
        self.assertEqual(module["path"], "frameworks/native_ui_scene_v1.rpr")

    def test_foreign_execution_boundaries_are_explicit(self):
        policy = load_manifest()["control_plane"]["foreign_source_policy"].lower()
        self.assertIn("does not claim to execute", policy)
        surfaces = {item["name"]: item for item in load_manifest()["language_surfaces"]}
        self.assertIn("arbitrary host-code execution", " ".join(surfaces["OPL v1"]["limits"]).lower())
        self.assertIn("not implemented in c#", " ".join(surfaces["C#"]["limits"]).lower())


if __name__ == "__main__":
    unittest.main()
