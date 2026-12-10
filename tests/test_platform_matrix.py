"""Conformance tests for the Reaper platform capability matrix validator."""

from __future__ import annotations

import copy
import importlib.util
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
VALIDATOR_PATH = ROOT / "scripts" / "validate_platform_matrix.py"
SPEC = importlib.util.spec_from_file_location("reaper_platform_matrix_validator", VALIDATOR_PATH)
assert SPEC is not None and SPEC.loader is not None
validator = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(validator)


class PlatformMatrixTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.matrix = json.loads(
            (ROOT / "platform" / "capabilities.v1.json").read_text(encoding="utf-8")
        )

    def test_repository_matrix_is_valid(self) -> None:
        self.assertEqual([], validator.validate_matrix(self.matrix))

    def test_duplicate_domain_ids_are_rejected(self) -> None:
        matrix = copy.deepcopy(self.matrix)
        matrix["domains"].append(copy.deepcopy(matrix["domains"][0]))
        errors = validator.validate_matrix(matrix)
        self.assertTrue(any("duplicate identifier" in error for error in errors))

    def test_unknown_dependency_is_rejected(self) -> None:
        matrix = copy.deepcopy(self.matrix)
        matrix["domains"][0]["depends_on"] = ["domain.does-not-exist"]
        errors = validator.validate_matrix(matrix)
        self.assertTrue(any("unknown domain" in error for error in errors))

    def test_dependency_cycle_is_rejected(self) -> None:
        matrix = copy.deepcopy(self.matrix)
        matrix["domains"][0]["depends_on"] = [matrix["domains"][1]["id"]]
        errors = validator.validate_matrix(matrix)
        self.assertTrue(any("dependency cycle" in error for error in errors))

    def test_implemented_requires_source_and_test_evidence(self) -> None:
        matrix = copy.deepcopy(self.matrix)
        domain = matrix["domains"][0]
        domain["maturity"] = "implemented"
        domain["evidence"]["source"] = []
        domain["evidence"]["tests"] = []
        errors = validator.validate_matrix(matrix)
        self.assertTrue(any("implemented requires source evidence" in error for error in errors))
        self.assertTrue(any("implemented requires test evidence" in error for error in errors))

    def test_duplicate_features_are_rejected(self) -> None:
        matrix = copy.deepcopy(self.matrix)
        features = matrix["domains"][0]["features"]
        features.append(features[0])
        errors = validator.validate_matrix(matrix)
        self.assertTrue(any("duplicate feature entry" in error for error in errors))

    def test_status_policy_must_list_each_status_once(self) -> None:
        matrix = copy.deepcopy(self.matrix)
        matrix["status_policy"].append("planned")
        errors = validator.validate_matrix(matrix)
        self.assertTrue(any("status_policy" in error for error in errors))

    def test_non_string_maturity_is_rejected_without_crashing(self) -> None:
        matrix = copy.deepcopy(self.matrix)
        matrix["domains"][0]["maturity"] = []
        errors = validator.validate_matrix(matrix)
        self.assertTrue(any(".maturity:" in error for error in errors))


if __name__ == "__main__":
    unittest.main()
