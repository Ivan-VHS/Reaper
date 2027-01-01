import unittest

from reaper.errors import ReaperRuntimeError
from reaper.runtime_repair import repair_runtime_source


class RuntimeRepairTests(unittest.TestCase):
    def test_unique_unknown_name_typo_is_repaired_and_reexecuted(self):
        source = "make total := 7\nemit totla"
        with self.assertRaisesRegex(ReaperRuntimeError, "unknown name 'totla'") as caught:
            from reaper.runtime import Interpreter
            Interpreter(output=lambda _line: None).run(source, "typo.rpr")

        result = repair_runtime_source(source, "typo.rpr", caught.exception)

        self.assertTrue(result.verified, result.reason)
        self.assertEqual(result.repaired_source, "make total := 7\nemit total")
        self.assertEqual(result.output, ("7",))
        self.assertEqual([step.rule_id for step in result.steps], ["unknown-name-typo"])

    def test_immutable_binding_repair_changes_make_to_vary(self):
        source = "make total := 1\nchange total := 2\nemit total"
        with self.assertRaisesRegex(ReaperRuntimeError, "use 'vary'") as caught:
            from reaper.runtime import Interpreter
            Interpreter(output=lambda _line: None).run(source, "mutable.rpr")

        result = repair_runtime_source(source, "mutable.rpr", caught.exception)

        self.assertTrue(result.verified, result.reason)
        self.assertEqual(result.repaired_source, "vary total := 1\nchange total := 2\nemit total")
        self.assertEqual(result.output, ("2",))
        self.assertEqual([step.rule_id for step in result.steps], ["immutable-binding"])

    def test_ambiguous_unknown_name_is_not_rewritten(self):
        source = "make total := 1\nmake totals := 2\nemit totla"
        error = ReaperRuntimeError("unknown name 'totla'")

        result = repair_runtime_source(source, "ambiguous.rpr", error)

        self.assertFalse(result.verified)
        self.assertIsNone(result.repaired_source)
        self.assertIsNone(result.suggested_source)

    def test_program_with_calls_is_never_replayed_automatically(self):
        source = "make total := 7\nemit totla\nemit external()"
        error = ReaperRuntimeError("unknown name 'totla'")

        result = repair_runtime_source(source, "unsafe.rpr", error)

        self.assertFalse(result.verified)
        self.assertIsNone(result.repaired_source)
        self.assertEqual(result.suggested_source, "make total := 7\nemit total\nemit external()")
        self.assertIn("side effects", result.reason.lower())

    def test_program_with_flow_invocation_is_never_replayed_automatically(self):
        source = "make total := 7\nemit totla\nemit total ~> external"
        error = ReaperRuntimeError("unknown name 'totla'")

        result = repair_runtime_source(source, "flow-unsafe.rpr", error)

        self.assertFalse(result.verified)
        self.assertEqual(
            result.suggested_source,
            "make total := 7\nemit total\nemit total ~> external",
        )
        self.assertIn("side effects", result.reason.lower())

    def test_repair_loop_stops_when_a_followup_failure_is_not_repairable(self):
        source = "make total := 7\nemit totla\nemit 1 / 0"
        error = ReaperRuntimeError("unknown name 'totla'")

        result = repair_runtime_source(source, "second-error.rpr", error)

        self.assertFalse(result.verified)
        self.assertIsNone(result.repaired_source)
        self.assertEqual(result.suggested_source, "make total := 7\nemit total\nemit 1 / 0")
        self.assertIn("division", result.reason.lower())


if __name__ == "__main__":
    unittest.main()
