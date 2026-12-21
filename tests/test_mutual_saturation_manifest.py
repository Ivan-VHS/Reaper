from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "federation" / "mutual-saturation.v1.json"
ADOPTION = ROOT / "language-fabric" / "v2" / "ecosystem-adoption.v1.json"
FEDERATION = ROOT / "federation" / "language-federation.v1.json"


class MutualSaturationManifestTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
        cls.adoption = json.loads(ADOPTION.read_text(encoding="utf-8"))
        cls.federation = json.loads(FEDERATION.read_text(encoding="utf-8"))

    def test_policy_is_explicit_and_fail_closed(self) -> None:
        self.assertEqual(self.manifest["schema"], "vhs.mutual-saturation.v1")
        self.assertEqual(self.manifest["version"], "1.0.0")
        policy = self.manifest["policy"]
        self.assertEqual(policy["discovery"], "explicit_contract_descriptors")
        self.assertEqual(policy["source_scanning"], "disabled")
        self.assertEqual(policy["regex_symbol_lifting"], "disabled")
        self.assertEqual(policy["unverified_import_mode"], "inspect_only")
        self.assertEqual(policy["executable_maturity"], "verified_only")
        self.assertEqual(policy["runtime_dynamic_loading"], "disabled")
        self.assertEqual(policy["runtime_registry_mutation"], "disabled_after_seal")
        self.assertEqual(policy["default_network"], "denied")
        self.assertEqual(policy["default_hardware_access"], "denied")

    def test_all_adopted_repositories_are_mirrored_without_status_inflation(self) -> None:
        expected = {
            item["repository"].split("/", 1)[1].lower(): item
            for item in self.adoption["repositories"]
        }
        actual = {item["id"]: item for item in self.manifest["repositories"]}
        self.assertEqual(set(actual), set(expected) | {"kungen"})
        for repo_id, source in expected.items():
            current = actual[repo_id]
            self.assertEqual(current["repository"], source["repository"])
            self.assertEqual(current["role"], source["role"])
            self.assertEqual(current["source_languages"], source["source_languages"])
            self.assertEqual(current["surfaces"], source["surfaces"])
            self.assertEqual(current["current_status"], source["current_status"])
            self.assertEqual(current["next_gate"], source["next_gate"])

        kungen = actual["kungen"]
        self.assertEqual(kungen["repository"], "Ivan-VHS/Kungen")
        self.assertEqual(kungen["current_status"], "out_of_scope")
        self.assertEqual(kungen["source_languages"], [])

    def test_federation_edges_match_canonical_source(self) -> None:
        expected = {item["id"]: item for item in self.federation["interfaces"]}
        actual = {item["id"]: item for item in self.manifest["contracts"]}
        self.assertEqual(set(actual), set(expected))
        for contract_id, source in expected.items():
            current = actual[contract_id]
            for field in ("from", "to", "contract", "transport", "status", "boundary"):
                self.assertEqual(current[field], source[field], contract_id)

    def test_non_executable_transports_are_not_promoted_by_catalogue_presence(self) -> None:
        policy = self.manifest["policy"]
        self.assertEqual(policy["native_transport_supported_by_runtime"], ["c-abi"])
        self.assertEqual(
            policy["other_transports"],
            "metadata_only_until_a_matching_verified_adapter_exists",
        )
        contracts = {item["id"]: item for item in self.manifest["contracts"]}
        self.assertEqual(contracts["ventu-reaper-audio-chain"]["status"], "specified_only")
        self.assertEqual(contracts["pytyliki-ventu-primitives"]["status"], "planned")
        self.assertEqual(contracts["ventu-pytyliki-dsp-ownership"]["status"], "not_applicable")

    def test_repository_domains_keep_single_owner_boundaries(self) -> None:
        repositories = {item["id"]: item for item in self.manifest["repositories"]}
        self.assertIn("audio", repositories["ventusample"]["role"])
        self.assertIn("read-only", repositories["oplague"]["role"])
        self.assertIn("mathematical", repositories["kaskad"]["role"])
        self.assertIn("OS runtime", repositories["dak"]["role"])
        self.assertIn("documentation", repositories["kungen"]["surfaces"])


if __name__ == "__main__":
    unittest.main()
