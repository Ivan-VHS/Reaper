from __future__ import annotations

import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST_PATH = ROOT / "ecosystem" / "repository_federation.v3.json"
EXPECTED_MODULES = {
    "pytyliki": "ecosystem/pytyliki.rpr",
    "oplague": "ecosystem/oplague.rpr",
    "ventusample": "ecosystem/ventusample.rpr",
    "duck": "ecosystem/duck.rpr",
    "kaskad": "ecosystem/kaskad.rpr",
    "ynifed": "ecosystem/ynifed.rpr",
    "memento": "ecosystem/memento.rpr",
    "sam": "ecosystem/sam.rpr",
    "kungen": "ecosystem/kungen.rpr",
}

ROW_RE = re.compile(
    r'^\s+\["([^"]+)", "([^"]+)", "(.+)", "([^"]+)", "([^"]+)", "([^"]+)"\],?$',
    re.MULTILINE,
)


class RepositoryFederationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.manifest = json.loads(MANIFEST_PATH.read_text(encoding="utf-8"))
        cls.smoke = (ROOT / "examples" / "ecosystem_federation_smoke.rpr").read_text(encoding="utf-8")

    def test_manifest_has_nine_peers_and_774_systems(self) -> None:
        self.assertEqual(self.manifest["schema"], "reaper.repository-federation.v3")
        self.assertEqual(self.manifest["repository_count"], 9)
        self.assertEqual(self.manifest["systems_per_repository"], 86)
        self.assertEqual(self.manifest["total_systems"], 774)
        self.assertEqual(len(self.manifest["repositories"]), 9)

    def test_all_774_catalog_entries_bind_unique_reaper_functions(self) -> None:
        all_ids: set[str] = set()
        all_functions: set[str] = set()
        for entry in self.manifest["repositories"]:
            self.assertIn(entry["id"], EXPECTED_MODULES)
            self.assertEqual(entry["module"], EXPECTED_MODULES[entry["id"]])
            self.assertEqual(entry["system_count"], 86)
            self.assertEqual(len(entry["systems"]), 86)
            self.assertEqual(len(entry["system_details"]), 86)
            self.assertIn(len(entry["baseline_revision"]), (40, 64))
            module_path = ROOT / entry["module"]
            source = module_path.read_text(encoding="utf-8")
            rows = ROW_RE.findall(source)
            self.assertEqual(len(rows), 86, entry["id"])
            self.assertIn('export craft systems()', source)
            for system_id, name, description, contract, function, implementation in rows:
                self.assertEqual(implementation, "reference_runtime_contract")
                self.assertRegex(contract, r"^[a-z0-9.-]+$")
                self.assertRegex(function, r"^[a-z][a-z0-9_]+$")
                self.assertIn(f"export craft {function}(", source, f"{entry['id']} {system_id}")
                self.assertIn(f'{entry["id"]}["{function}"]', self.smoke, f"missing smoke call {system_id}")
                call_count = self.smoke.count(f'{entry["id"]}["{function}"]')
                ordinal = int(system_id.rsplit("-", 1)[1])
                if ordinal >= 6:
                    self.assertEqual(call_count, 2, f"{system_id} needs positive+negative calls")
                else:
                    self.assertGreaterEqual(call_count, 1, f"{system_id} must have an executable call")
                self.assertNotIn(system_id, all_ids)
                qualified_function = f'{entry["id"]}:{function}'
                self.assertNotIn(qualified_function, all_functions)
                all_ids.add(system_id)
                all_functions.add(qualified_function)
        self.assertEqual(len(all_ids), 774)
        self.assertEqual(len(all_functions), 774)

    def test_compiler_support_is_scoped_and_explicit(self) -> None:
        support = self.manifest["support_confirmation"]
        self.assertEqual(support["source_parser"], "ci_required_for_all_nine_modules")
        self.assertEqual(support["static_type_checker"], "ci_required_for_all_nine_modules")
        self.assertEqual(support["reference_runtime"], "positive_and_negative_fixture_required_for_each_system")
        self.assertIn("unsupported", support["native_c17"])
        self.assertEqual(support["bytecode_vm"], "not_claimed_until_independent_vm_conformance_is_added")
        self.assertTrue(all(system["native_c17"] == "unsupported"
                            for repo in self.manifest["repositories"]
                            for system in repo["system_details"]))

    def test_effect_boundaries_are_explicit(self) -> None:
        boundaries = self.manifest["effect_boundaries"]
        self.assertTrue(any("network access" in item for item in boundaries))
        self.assertTrue(any("repository writes" in item for item in boundaries))
        self.assertTrue(any("driver installation" in item for item in boundaries))
        self.assertTrue(any("audio renderer" in item for item in boundaries))
        self.assertTrue(any("wall clock" in item for item in boundaries))
        self.assertTrue(any("qualified supervision" in item for item in boundaries))
        self.assertTrue(any("Native C17 parity is not inferred" in item for item in boundaries))

    def test_v3_runtime_smoke_reaches_all_nine_modules(self) -> None:
        for repo_id in EXPECTED_MODULES:
            self.assertIn(f'../ecosystem/{repo_id}.rpr', self.smoke)
        self.assertIn("REAPER_ECOSYSTEM_FEDERATION_V3_774_SYSTEMS:PASS", self.smoke)
        self.assertEqual(self.smoke.count("rejects a mismatched schema"), 81 * 9)
        self.assertGreaterEqual(self.smoke.count("assert(not "), 81 * 9)

    def test_legacy_v2_registry_remains_immutable(self) -> None:
        legacy = json.loads((ROOT / "ecosystem" / "repository_federation.v2.json").read_text(encoding="utf-8"))
        self.assertEqual(legacy["total_systems"], 45)
        self.assertEqual(legacy["schema"], "reaper.repository-federation.v2")
        legacy_source = (ROOT / "backend" / "repository_federation.v2.rpr").read_text(encoding="utf-8")
        self.assertNotIn('import "../ecosystem/', legacy_source)
        self.assertIn('REPOSITORY_FEDERATION_SCHEMA := "reaper.repository-federation.v2"', legacy_source)
        self.assertIn('legacy_federation["validate_repository_federation"]()', self.smoke)


if __name__ == "__main__":
    unittest.main()
