from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]


class SemanticNoveltyEngineTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.module = (ROOT / "stdlib" / "semantic_novelty.rpr").resolve()

    def run_expressions(self, *expressions: str) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "check.rpr"
            source = (
                f'import "{self.module.as_posix()}" as sne\n'
                + "\n".join(f"emit {expression}" for expression in expressions)
                + "\n"
            )
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
            return output

    def test_catalog_and_existing_workframe_are_registered_once(self) -> None:
        output = self.run_expressions(
            'size(sne["sne_catalog"]())',
            'sne["sne_catalog_valid"]()',
            'size(sne["workframe_catalog"]())',
            'sne["sne_workframe_contract"]()[2]',
            'size(sne["workframe_autocreate_many"]([["cpu.workers", "ворк", 2, 8]], 10))',
        )
        self.assertEqual(output, ["12", "true", "60", "reuse-existing", "2"])

    def test_native_window_is_a_capability_request_with_bounded_lifecycle(self) -> None:
        output = self.run_expressions(
            'sne["native_window_create"](["main", "Mora", 1280, 800, 640, 480, ["desktop.window.create"]])[4]',
            'sne["native_window_transition"](sne["native_window_create"](["main", "Mora", 1280, 800, 640, 480, ["desktop.window.create"]]), "show", 0, 0)[4]',
            'sne["native_window_transition"](sne["native_window_transition"](sne["native_window_create"](["main", "Mora", 1280, 800, 640, 480, ["desktop.window.create"]]), "show", 0, 0), "resize", 1440, 900)[5]',
            'sne["native_window_create"](["main", "Mora", 1280, 800, 640, 480, ["filesystem.write"]]) == nothing',
            'sne["native_window_create"](["main", "Mora", 1280, 800, 640, 480, ["desktop.window.create", "filesystem.write"]]) == nothing',
            'sne["native_window_transition"](sne["native_window_transition"](sne["native_window_create"](["main", "Mora", 1280, 800, 640, 480, ["desktop.window.create"]]), "close", 0, 0), "close", 0, 0) == nothing',
        )
        self.assertEqual(output[:2], ["created", "visible"])
        self.assertEqual(output[2], "1440")
        self.assertEqual(output[3:], ["true", "true", "true"])

    def test_service_contract_requires_manager_capability_and_valid_transitions(self) -> None:
        output = self.run_expressions(
            'sne["service_create"](["indexer", "1.0", ["service.manager.control"], []])[5]',
            'sne["service_transition"](sne["service_transition"](sne["service_create"](["indexer", "1.0", ["service.manager.control"], []]), "start"), "ready")[5]',
            'sne["service_transition"](sne["service_transition"](sne["service_transition"](sne["service_create"](["indexer", "1.0", ["service.manager.control"], []]), "start"), "ready"), "stop")[5]',
            'sne["service_create"](["indexer", "1.0", ["filesystem.read"], []]) == nothing',
            'sne["service_create"](["indexer", "1.0", ["service.manager.control", "filesystem.write"], []]) == nothing',
            'sne["service_transition"](sne["service_create"](["indexer", "1.0", ["service.manager.control"], []]), "ready") == nothing',
        )
        self.assertEqual(output, ["stopped", "running", "stopping", "true", "true", "true"])

    def test_pain_score_and_typed_zero(self) -> None:
        output = self.run_expressions(
            'sne["pain_score"](10000, 5000, 0) == 6500',
            'sne["pain_score"](10001, 0, 0) == nothing',
            'sne["zero_matches"](sne["zero_make"]("number"), "number")',
            'sne["zero_matches"](sne["zero_make"]("number"), "text")',
            'sne["zero_add"](42, sne["zero_make"]("number")) == 42',
            'sne["zero_add"](42, sne["zero_make"]("text")) == nothing',
        )
        self.assertEqual(output, ["true", "true", "true", "false", "true", "true"])

    def test_concept_prediction_keeps_evidence_and_contradiction_visible(self) -> None:
        output = self.run_expressions(
            'sne["concept_prediction"](9000, 2000, 5, 5, 7000)[3]',
            'sne["concept_prediction"](9000, 2000, 5, 5, 7000)[4]',
            'sne["concept_prediction"](9000, 2000, 2, 5, 7000)[3]',
            'sne["concept_prediction"](9000, 2000, 2, 5, 7000)[4]',
            'sne["concept_prediction"](9000, 10001, 5, 5, 7000) == nothing',
        )
        self.assertEqual(output, ["candidate", "true", "insufficient-evidence", "false", "true"])

    def test_predicates_fail_closed_and_compose(self) -> None:
        output = self.run_expressions(
            'sne["predicate_test"](7, "gte", 7)',
            'sne["predicate_test"]("seven", "gt", 6) == nothing',
            'sne["predicate_all"]([true, true, false]) == false',
            'sne["predicate_any"]([false, true, false])',
            'sne["predicate_not"](false)',
            'sne["predicate_all"]([true, 1]) == nothing',
        )
        self.assertEqual(output, ["true", "true", "true", "true", "true", "true"])

    def test_duplicate_operations_preserve_first_occurrence_order(self) -> None:
        output = self.run_expressions(
            'size(sne["duplicate_unique"](["a", "b", "a", "c", "b"]))',
            'sne["duplicate_unique"](["a", "b", "a", "c", "b"])[1]',
            'sne["duplicate_find_index"](["a", "b", "a"], "a")',
            'sne["duplicate_count"](["a", "b", "a", "c", "b"])',
            'sne["duplicate_unique"]([1, 2, 3]) == [1, 2, 3]',
            'sne["duplicate_unique"](range(0, 300)) == nothing',
        )
        self.assertEqual(output, ["3", "b", "0", "2", "true", "true"])

    def test_suslik_cache_is_bounded_generation_scoped_and_expiring(self) -> None:
        output = self.run_expressions(
            'sne["suslik_take"](sne["suslik_offer"]([], "plan:abc", "compiled", 4, 10), "plan:abc", 4, 9)[1]',
            'sne["suslik_take"](sne["suslik_offer"]([], "plan:abc", "compiled", 4, 10), "plan:abc", 4, 10) == nothing',
            'sne["suslik_take"](sne["suslik_offer"]([], "plan:abc", "compiled", 4, 10), "plan:abc", 5, 9) == nothing',
            'sne["suslik_offer"]([], "plan:abc", "compiled", -1, 10) == nothing',
            'sne["suslik_cache_valid"]([["same", "a", 4, 10], ["same", "b", 4, 20]]) == false',
            'sne["suslik_prune"]([["old", 1, 3, 10], ["fresh", 2, 4, 10]], 4, 9)[0][0]',
        )
        self.assertEqual(output, ["compiled", "true", "true", "true", "true", "fresh"])

    def test_persona_grooming_uses_explicit_style_dimensions_only(self) -> None:
        output = self.run_expressions(
            'sne["persona_groom"]([3000, 5000, 8000, 2000, 4000], [9000, 7000, 2000, 8000, 10000], 5000)[1][0] == 6000',
            'sne["persona_groom"]([3000, 5000, 8000, 2000, 4000], [9000, 7000, 2000, 8000, 10000], 5000)[1][4] == 7000',
            'sne["persona_groom"]([0, 0, 0, 0, 0], [10001, 0, 0, 0, 0], 5000) == nothing',
        )
        self.assertEqual(output, ["true", "true", "true"])

    def test_taste_enhancer_is_weighted_and_rejects_zero_weight(self) -> None:
        output = self.run_expressions(
            'sne["taste_enhance"]([10000, 5000], [1, 3])[1] == 6250',
            'sne["taste_enhance"]([10000, 5000], [0, 0]) == nothing',
            'sne["taste_enhance"]([10000], [1, 1]) == nothing',
        )
        self.assertEqual(output, ["true", "true", "true"])

    def test_price_durability_uses_conservative_cost_stress(self) -> None:
        output = self.run_expressions(
            'sne["price_durability"]([10000, 6000, 0, 0, 2500])[1] == 4000',
            'sne["price_durability"]([10000, 6000, 0, 0, 2500])[2] == 2000',
            'sne["price_durability"]([10000, 6000, 0, 0, 2500])[3]',
            'sne["price_durability"]([10000, 6000, 5000, 10000, 2500])[1] == -10000',
            'sne["price_durability"]([10000, 6000, 5000, 10000, 2500])[4] == 5000',
            'sne["price_durability"]([10000, 6000, 5000, 10000, 2500])[5] == 12000',
            'sne["price_durability"]([0, 1, 0, 0, 1]) == nothing',
        )
        self.assertEqual(output, ["true", "true", "true", "true", "true", "true", "true"])


if __name__ == "__main__":
    unittest.main()
