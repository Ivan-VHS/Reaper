from __future__ import annotations

import copy
import json
import tempfile
import unittest
from pathlib import Path

from reaper.ecosystem_synthesis import (
    build_synthesis_plan,
    load_registry,
    rank_synthesis_patterns,
    validate_registry,
)


class EcosystemSynthesisTests(unittest.TestCase):
    def setUp(self) -> None:
        self.registry = load_registry()

    def test_registry_covers_all_nine_connected_repositories(self) -> None:
        self.assertEqual(validate_registry(self.registry), 9)
        self.assertEqual(
            {item["id"] for item in self.registry["repositories"]},
            {"reaper", "dak", "pytyliki", "oplague", "ventusample", "kaskad", "ynifed", "memento", "sam"},
        )

    def test_six_original_patterns_have_valid_participants(self) -> None:
        self.assertEqual(len(self.registry["patterns"]), 6)
        self.assertEqual(validate_registry(self.registry), 9)

    def test_plan_is_deterministic_and_not_executable_by_default(self) -> None:
        first = build_synthesis_plan("proof-carrying-change", self.registry)
        second = build_synthesis_plan("proof-carrying-change", self.registry)
        self.assertEqual(first, second)
        self.assertEqual(len(first["plan_digest"]), 64)
        self.assertFalse(first["execution"]["admitted"])
        self.assertEqual(first["execution"]["foreign_code_state"], "inspect-only")
        self.assertEqual(len(first["participants"]), 4)

    def test_plan_is_detached_from_the_source_registry(self) -> None:
        plan = build_synthesis_plan("proof-carrying-change", self.registry)
        plan["pattern"]["repositories"].clear()
        self.assertEqual(len(self.registry["patterns"][0]["repositories"]), 4)

    def test_pattern_rank_prefers_the_largest_overlap(self) -> None:
        ranked = rank_synthesis_patterns(["reaper", "dak", "pytyliki", "oplague"], self.registry)
        self.assertEqual(ranked[0]["id"], "capability-aware-execution")
        self.assertEqual(ranked[0]["overlap"], 4)

    def test_rank_order_is_stable_for_no_selected_repositories(self) -> None:
        first = rank_synthesis_patterns([], self.registry)
        second = rank_synthesis_patterns([], self.registry)
        self.assertEqual(first, second)
        self.assertEqual([item["id"] for item in first], sorted(item["id"] for item in first))

    def test_unknown_repository_and_pattern_are_rejected(self) -> None:
        with self.assertRaisesRegex(KeyError, "unknown repositories"):
            rank_synthesis_patterns(["not-a-repository"], self.registry)
        with self.assertRaisesRegex(KeyError, "unknown synthesis pattern"):
            build_synthesis_plan("not-a-pattern", self.registry)

    def test_duplicate_participant_and_incomplete_registry_are_rejected(self) -> None:
        broken = copy.deepcopy(self.registry)
        broken["patterns"][0]["repositories"].append(broken["patterns"][0]["repositories"][0])
        with self.assertRaisesRegex(ValueError, "must be unique"):
            validate_registry(broken)
        broken = copy.deepcopy(self.registry)
        broken["repositories"].pop()
        with self.assertRaisesRegex(ValueError, "exactly 9"):
            validate_registry(broken)
        broken = copy.deepcopy(self.registry)
        broken["patterns"][0]["repositories"][0] = ["nested"]
        with self.assertRaisesRegex(ValueError, "non-empty strings"):
            validate_registry(broken)

    def test_non_denied_execution_policy_is_rejected(self) -> None:
        broken = copy.deepcopy(self.registry)
        broken["execution_policy"]["default_admitted"] = True
        with self.assertRaisesRegex(ValueError, "default to denied"):
            validate_registry(broken)

    def test_registry_file_round_trip(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "registry.json"
            path.write_text(json.dumps(self.registry), encoding="utf-8")
            self.assertEqual(load_registry(path), self.registry)

    def test_text_is_not_accepted_as_repository_iterable(self) -> None:
        with self.assertRaisesRegex(TypeError, "not text"):
            rank_synthesis_patterns("dak", self.registry)


if __name__ == "__main__":
    unittest.main()
