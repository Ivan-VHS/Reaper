from __future__ import annotations

import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
REGISTRY_PATH = ROOT / "language" / "zig-feature-adoption.v1.json"
ALLOWED_REAPER = {"partial", "planned", "delegated"}
ALLOWED_ADAPTER = {"tested-slice", "partial", "not-started"}


class ZigFeatureAdoptionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.registry = json.loads(REGISTRY_PATH.read_text(encoding="utf-8"))
        cls.features = cls.registry["features"]

    def test_registry_has_exactly_47_unique_stable_ids(self) -> None:
        ids = [feature["id"] for feature in self.features]
        self.assertEqual(len(ids), 47)
        self.assertEqual(len(set(ids)), 47)
        self.assertEqual(ids, [f"ZIG-{index:03d}" for index in range(1, 48)])

    def test_registry_uses_explicit_maturity_states_and_single_owners(self) -> None:
        for feature in self.features:
            with self.subTest(feature=feature["id"]):
                self.assertIn(feature["reaper_status"], ALLOWED_REAPER)
                self.assertIn(feature["zig_adapter_status"], ALLOWED_ADAPTER)
                self.assertIn(feature["owner"], {"Reaper", "Pytyliki", "DAK"})
                self.assertTrue(feature["next_gate"].strip())
                self.assertIn("does not establish", feature["guardrail"])

    def test_every_evidence_and_implementation_path_exists(self) -> None:
        for feature in self.features:
            paths = set(feature["evidence"]) | set(feature["implementation_points"])
            with self.subTest(feature=feature["id"]):
                self.assertTrue(paths)
                for relative in paths:
                    self.assertTrue(
                        (ROOT / relative).is_file(),
                        f"{feature['id']} references missing path: {relative}",
                    )

    def test_tested_adapter_slices_have_real_zig_source_and_tests(self) -> None:
        for feature in self.features:
            if feature["zig_adapter_status"] != "tested-slice":
                continue
            paths = set(feature["evidence"])
            with self.subTest(feature=feature["id"]):
                self.assertIn("zig/src/root.zig", paths)
                self.assertIn(
                    "zig/src/root.zig",
                    feature["implementation_points"],
                )

    def test_aggregate_counts_match_feature_states(self) -> None:
        expected = {
            state: sum(feature["reaper_status"] == state for feature in self.features)
            for state in ALLOWED_REAPER
        }
        self.assertEqual(self.registry["aggregate"], expected)
        self.assertEqual(sum(expected.values()), 47)


if __name__ == "__main__":
    unittest.main()
