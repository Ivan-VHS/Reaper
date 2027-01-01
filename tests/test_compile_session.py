from __future__ import annotations

import unittest

from reaper.compile_session import compile_session
from reaper.compiler import StaticTypeError


class CompileSessionTests(unittest.TestCase):
    def test_compile_session_is_deterministic_and_verified(self):
        source = "make answer := 20 + 22\nemit answer\n"
        first = compile_session(source, "example.rpr", strict=True)
        second = compile_session(source, "example.rpr", strict=True)
        self.assertEqual(first.unit.source_digest, second.unit.source_digest)
        self.assertEqual(first.unit.ir_digest, second.unit.ir_digest)
        self.assertEqual(first.as_dict()["format"], "quarry-ir")
        self.assertNotIn("optimization", first.as_dict())

    def test_optimization_is_composed_and_reported_once(self):
        result = compile_session(
            "emit (2 + 3) * 4\n",
            "optimized.rpr",
            strict=True,
            optimize_literals=True,
        )
        self.assertIsNotNone(result.optimization)
        self.assertEqual(result.optimization.folded_expressions, 2)
        self.assertEqual(result.as_dict()["optimization"]["nodes_before"],
                         result.optimization.nodes_before)

    def test_strict_type_failure_does_not_publish_a_partial_unit(self):
        with self.assertRaises(StaticTypeError):
            compile_session('emit "count=" ++ 4', "bad.rpr", strict=True)

    def test_non_strict_mode_preserves_diagnostics_for_compatibility(self):
        result = compile_session('emit "count=" ++ 4', "legacy.rpr", strict=False)
        self.assertTrue(result.unit.diagnostics)
        self.assertEqual(len(result.as_dict()["diagnostics"]), len(result.unit.diagnostics))


if __name__ == "__main__":
    unittest.main()
