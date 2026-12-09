from __future__ import annotations

import unittest

from reaper import Interpreter
from reaper import diptera_runtime


class DipteraPrimitiveTests(unittest.TestCase):
    def test_ommatidator_balances_mapping_and_sequence_facets(self) -> None:
        mapping = {"cpu": 0.7, "memory": 0.8, "io": 0.4}
        facets = diptera_runtime.ommatidator(mapping, 2)
        self.assertEqual([facet["count"] for facet in facets], [2, 1])
        self.assertEqual(facets[0]["value"], {"cpu": 0.7, "memory": 0.8})
        self.assertEqual(facets[1]["offset"], 2)

        sequence = diptera_runtime.ommatidator([1, 2, 3, 4, 5], 3)
        self.assertEqual([facet["value"] for facet in sequence], [[1, 2], [3, 4], [5]])

    def test_ommatidator_rejects_invalid_keys_and_bounds(self) -> None:
        with self.assertRaisesRegex(TypeError, "keys"):
            diptera_runtime.ommatidator({1: "invalid"}, 1)
        with self.assertRaisesRegex(ValueError, "facet_count"):
            diptera_runtime.ommatidator([], 0)
        with self.assertRaisesRegex(ValueError, "collection item limit"):
            diptera_runtime.ommatidator([1, 2, 3], 1, max_items=2)

    def test_saccadator_records_explicit_hypothesis_change(self) -> None:
        transition = diptera_runtime.saccadator(
            "connection_pool", "dns_timeout", "pool metrics did not reproduce the fault"
        )
        self.assertTrue(transition["changed"])
        self.assertEqual(transition["from"], "connection_pool")
        self.assertEqual(transition["to"], "dns_timeout")
        self.assertFalse(
            diptera_runtime.saccadator("dns", "dns", "same hypothesis")["changed"]
        )
        with self.assertRaisesRegex(ValueError, "reason"):
            diptera_runtime.saccadator("dns", "gc", "   ")

    def test_tarsator_normalizes_and_sanitizes_without_losing_unicode(self) -> None:
        cleaned = diptera_runtime.tarsator("  Привет  \r\nlatency\x01\t")
        self.assertEqual(cleaned, "  Привет\nlatency")
        self.assertEqual(diptera_runtime.tarsator("a\x00b"), "ab")
        with self.assertRaisesRegex(ValueError, "text length limit"):
            diptera_runtime.tarsator("long text", max_text_length=4)

    def test_halterator_checks_finite_numeric_drift(self) -> None:
        stable = diptera_runtime.halterator(100, 102, 2)
        self.assertEqual(stable["drift"], 2.0)
        self.assertTrue(stable["stable"])
        self.assertFalse(diptera_runtime.halterator(100, 103, 2)["stable"])
        with self.assertRaisesRegex(ValueError, "finite"):
            diptera_runtime.halterator(1, float("inf"), 0)
        with self.assertRaisesRegex(ValueError, "non-negative"):
            diptera_runtime.halterator(1, 1, -1)

    def test_proboscidator_walks_only_maps_and_numeric_sequence_indexes(self) -> None:
        value = {"request": {"path": "/v1/orders", "samples": [1.2, 1.8]}}
        self.assertEqual(
            diptera_runtime.proboscidator(value, "request.samples.1"), 1.8
        )
        self.assertEqual(
            diptera_runtime.proboscidator(value, "request.missing", "n/a"), "n/a"
        )
        with self.assertRaisesRegex(ValueError, "segments"):
            diptera_runtime.proboscidator(value, "request..path")

    def test_refluxator_is_capped_and_rejects_invalid_integer_arguments(self) -> None:
        self.assertEqual(diptera_runtime.refluxator(0, 100, 2000), 100)
        self.assertEqual(diptera_runtime.refluxator(3, 100, 2000), 800)
        self.assertEqual(diptera_runtime.refluxator(99, 100, 2000), 2000)
        with self.assertRaisesRegex(TypeError, "attempt"):
            diptera_runtime.refluxator(True, 100, 2000)
        with self.assertRaisesRegex(ValueError, "at least"):
            diptera_runtime.refluxator(0, 100, 50)

    def test_dipteral_pool_builds_deterministic_bounded_dispatch_plan(self) -> None:
        plan = diptera_runtime.dipteral_pool(["a", "b", "c"], 2)
        self.assertEqual([item["items"] for item in plan], [["a", "b"], ["c"]])
        empty_workers = diptera_runtime.dipteral_pool(["a"], 3)
        self.assertEqual([item["count"] for item in empty_workers], [1, 0, 0])
        with self.assertRaisesRegex(ValueError, "collection item limit"):
            diptera_runtime.dipteral_pool([1, 2, 3], 1, max_items=2)

    def test_reaper_builtins_match_treewalk_and_vm(self) -> None:
        source = """
make facets := ommatidator(metrics, 2)
emit size(facets)
emit facets[0]["count"]
make transition := saccadator("pool", "dns", "pool hypothesis did not reproduce")
emit transition["changed"]
emit tarsator("first   \\r\\nsecond")
make stability := halterator(100, 102, 2)
emit stability["stable"]
emit proboscidator(trace, "request.p99")
emit refluxator(3, 100, 2000)
make plan := dipteral_pool(["a", "b", "c"], 2)
emit plan[0]["count"]
emit plan[1]["count"]
"""
        expected = ["2", "2", "true", "first\nsecond", "true", "1.8", "800", "2", "1"]
        outputs: dict[str, list[str]] = {}
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            interpreter = Interpreter(output=output.append, max_collection_items=32)
            interpreter.globals.define("metrics", [0.73, 0.84, 0.45])
            interpreter.globals.define("trace", {"request": {"p99": 1.8}})
            interpreter.run(source, engine=engine)
            outputs[engine] = output
        self.assertEqual(outputs["treewalk"], expected)
        self.assertEqual(outputs["vm"], expected)
        self.assertEqual(outputs["vm"], outputs["treewalk"])

    def test_runtime_collection_limits_apply_to_dipteral_builtins(self) -> None:
        interpreter = Interpreter(output=lambda _line: None, max_collection_items=2)
        interpreter.globals.define("values", [1, 2, 3])
        with self.assertRaisesRegex(Exception, "collection item limit"):
            interpreter.run("emit size(ommatidator(values, 1))")


if __name__ == "__main__":
    unittest.main()
