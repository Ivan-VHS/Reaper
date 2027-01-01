from __future__ import annotations

import importlib.util
import json
import unittest
from pathlib import Path


ROOT = Path(__file__).parents[1]
SPEC = importlib.util.spec_from_file_location(
    "validate_features", ROOT / "tools" / "validate_features.py"
)
validator = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(validator)


class FeatureRegistryTests(unittest.TestCase):
    def test_repository_registry_is_valid(self) -> None:
        data = json.loads(
            (ROOT / "language" / "features.json").read_text(encoding="utf-8")
        )
        system_data = json.loads(
            (ROOT / "language" / "system_features.v1.json").read_text(encoding="utf-8")
        )
        external_ids = {feature["id"] for feature in system_data["features"]}
        self.assertEqual(
            validator.validate(data, external_ids=external_ids),
            len(data["features"]),
        )

    def test_registry_is_reaper_owned(self) -> None:
        data = json.loads(
            (ROOT / "language" / "features.json").read_text(encoding="utf-8")
        )
        self.assertEqual(data["language"], "REAPER")
        self.assertIn("Russian keyword aliases", data["profile"])
        by_id = {feature["id"]: feature for feature in data["features"]}
        self.assertEqual(by_id["MOST-RU-MOR-001"]["status"], "deprecated")
        self.assertEqual(by_id["MOST-RU-RES-001"]["status"], "deprecated")
        self.assertEqual(by_id["MOST-RU-COMPAT-001"]["status"], "implemented")

    def test_partial_status_is_supported(self) -> None:
        data = {"features": [{"id": "A", "status": "partial", "depends_on": []}]}
        self.assertEqual(validator.validate(data), 1)

    def test_registered_external_dependency_is_accepted(self) -> None:
        data = {
            "features": [
                {"id": "A", "status": "planned", "depends_on": ["SYSTEM-1"]}
            ]
        }
        self.assertEqual(validator.validate(data, external_ids={"SYSTEM-1"}), 1)

    def test_cycle_is_rejected(self) -> None:
        data = {
            "features": [
                {"id": "A", "status": "planned", "depends_on": ["B"]},
                {"id": "B", "status": "planned", "depends_on": ["A"]},
            ]
        }
        with self.assertRaisesRegex(ValueError, "cycle"):
            validator.validate(data)

    def test_unknown_dependency_is_rejected(self) -> None:
        data = {
            "features": [{"id": "A", "status": "planned", "depends_on": ["MISSING"]}]
        }
        with self.assertRaisesRegex(ValueError, "unknown"):
            validator.validate(data)


if __name__ == "__main__":
    unittest.main()
