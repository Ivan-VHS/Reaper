from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class BackendStructuralMarkerContractTests(unittest.TestCase):
    def test_machine_contract_declares_exact_marker_roles_as_specified(self) -> None:
        contract = json.loads(
            (ROOT / "language" / "language-canon.v1.json").read_text(encoding="utf-8")
        )
        markers = contract["surface"]["structural_markers"]
        self.assertEqual(markers["status"], "specified")
        self.assertEqual(
            {item["lexeme"]: item["role"] for item in markers["markers"]},
            {
                "-": "backend-binding",
                ":": "aggregate-constructor",
                "--": "class-stack-prefix",
            },
        )
        self.assertTrue(all(item["status"] == "specified" for item in markers["markers"]))

    def test_feature_registry_keeps_markers_out_of_implemented_state(self) -> None:
        registry = json.loads(
            (ROOT / "language" / "features.json").read_text(encoding="utf-8")
        )
        expected = {"REAPER-BSM-001", "REAPER-BSM-002", "REAPER-BSM-003"}
        features = {item["id"]: item for item in registry["features"]}
        self.assertTrue(expected <= features.keys())
        self.assertTrue(all(features[item]["status"] == "specified" for item in expected))

    def test_spec_has_a_clear_non_executable_boundary(self) -> None:
        spec = (ROOT / "docs" / "BACKEND_STRUCTURAL_MARKERS_V1.md").read_text(
            encoding="utf-8"
        )
        self.assertIn("implemented grammar profile v1 does not accept", spec)
        self.assertIn("No backend may receive a raw marker", spec)
        self.assertIn("Promotion gates", spec)


if __name__ == "__main__":
    unittest.main()
