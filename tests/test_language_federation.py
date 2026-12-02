from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REGISTRY = ROOT / "federation" / "language-federation.v1.json"
PROFILE = ROOT / "federation" / "language-profile.v1.json"


class LanguageFederationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.registry = json.loads(REGISTRY.read_text(encoding="utf-8"))
        cls.profile = json.loads(PROFILE.read_text(encoding="utf-8"))

    def test_registry_is_versioned_and_names_exactly_four_projects(self) -> None:
        self.assertEqual(self.registry["schema"], "ivan-vhs.language-federation.v1")
        self.assertEqual(self.registry["contract_version"], "1.0.0")
        ids = [item["id"] for item in self.registry["projects"]]
        self.assertEqual(set(ids), {"reaper", "ventusample", "pytyliki", "oplague"})
        self.assertEqual(len(ids), len(set(ids)))

    def test_all_project_profiles_and_language_ids_are_declared(self) -> None:
        projects = {item["id"]: item for item in self.registry["projects"]}
        self.assertEqual(projects["reaper"]["language_ids"], ["reaper"])
        self.assertEqual(projects["ventusample"]["language_ids"], ["ventu", "sonic-language"])
        self.assertEqual(projects["pytyliki"]["language_ids"], ["iron-syntax", "pfl", "system-array"])
        self.assertEqual(projects["oplague"]["language_ids"], ["oplag"])
        self.assertEqual(self.profile["project_id"], "reaper")

    def test_interface_edges_are_unique_and_never_self_edges(self) -> None:
        edges = self.registry["interfaces"]
        ids = [edge["id"] for edge in edges]
        self.assertEqual(len(ids), len(set(ids)))
        for edge in edges:
            self.assertIn(edge["from"], {"reaper", "ventusample", "pytyliki", "oplague"})
            self.assertIn(edge["to"], {"reaper", "ventusample", "pytyliki", "oplague"})
            self.assertNotEqual(edge["from"], edge["to"])
            self.assertTrue(edge["contract"])

    def test_existing_and_future_edges_keep_distinct_maturity(self) -> None:
        edges = {item["id"]: item for item in self.registry["interfaces"]}
        self.assertEqual(edges["reaper-pytyliki-cabi"]["status"], "implemented")
        self.assertEqual(edges["ventu-reaper-audio-chain"]["status"], "specified_only")
        self.assertEqual(edges["pytyliki-ventu-primitives"]["status"], "planned")
        self.assertEqual(edges["ventu-pytyliki-dsp-ownership"]["status"], "not_applicable")
        self.assertEqual(edges["ventu-pack-manifest-oplage"]["status"], "specified_only")

    def test_security_invariants_are_deny_by_default(self) -> None:
        invariants = self.registry["invariants"]
        self.assertTrue(all(value is True for value in invariants.values()))
        safety = self.profile["safety"]
        self.assertTrue(all(value is True for value in safety.values()))


if __name__ == "__main__":
    unittest.main()
