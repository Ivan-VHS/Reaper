from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter, ParseError, ReaperRuntimeError
from reaper.lexer import tokenize
from reaper.parser import parse
from reaper.typecheck import check_source


class PatternMatchingLexerTests(unittest.TestCase):
    def test_match_case_and_if_are_canonical_keywords(self) -> None:
        tokens = tokenize("match value { case item if item > 0 { yield true } }")
        self.assertEqual(
            [token.kind for token in tokens if token.kind != "NEWLINE"],
            [
                "MATCH", "IDENT", "{", "CASE", "IDENT", "IF", "IDENT",
                ">", "NUMBER", "{", "YIELD", "TRUE", "}", "}", "EOF",
            ],
        )


class PatternMatchingParserTests(unittest.TestCase):
    def test_parses_literal_binding_guard_and_wildcard_patterns(self) -> None:
        tree = parse("""
craft classify(value) {
    match value {
        case 0 { yield "zero" }
        case positive if positive > 0 { yield "positive" }
        case _ { yield "negative" }
    }
}
""")
        match_node = tree.children[0].children[0].children[0]
        self.assertEqual(match_node.kind, "match")
        self.assertEqual(
            [case.value[0] for case in match_node.children[1:]],
            ["literal", "bind", "wildcard"],
        )

    def test_pattern_depth_counter_is_initialized_and_restored(self) -> None:
        tree = parse("match [1] { case [value] { emit value } }")
        self.assertEqual(tree.children[0].kind, "match")

    def test_duplicate_pattern_bindings_are_rejected(self) -> None:
        with self.assertRaisesRegex(ParseError, "binding names must be unique"):
            parse("match [1, 2] { case [value, value] { emit value } }")

    def test_match_requires_at_least_one_case(self) -> None:
        with self.assertRaisesRegex(ParseError, "needs at least one case"):
            parse("match 1 { }")


class PatternMatchingRuntimeTests(unittest.TestCase):
    @staticmethod
    def run_source(source: str) -> list[str]:
        output: list[str] = []
        Interpreter(output=output.append).run(source, engine="treewalk")
        return output

    def test_literal_binding_guard_and_first_accepted_arm(self) -> None:
        self.assertEqual(
            self.run_source("""
craft classify(value) {
    match value {
        case 0 { yield "zero" }
        case positive if positive > 0 { yield "positive" }
        case _ { yield "negative" }
    }
}
emit classify(7)
emit classify(0)
emit classify(-4)
"""),
            ["positive", "zero", "negative"],
        )

    def test_list_pattern_requires_exact_arity(self) -> None:
        self.assertEqual(
            self.run_source("""
craft describe(value) {
    match value {
        case [left, right] { yield left + right }
        case _ { yield -1 }
    }
}
emit describe([20, 22])
emit describe([1, 2, 3])
"""),
            ["42", "-1"],
        )

    def test_map_pattern_matches_required_keys_and_ignores_extras(self) -> None:
        self.assertEqual(
            self.run_source("""
craft user_label(value) {
    match value {
        case {"id": user_id, "active": true} { yield "user-" ++ text(user_id) }
        case _ { yield "unavailable" }
    }
}
emit user_label({"id": 7, "active": true, "theme": "noir"})
emit user_label({"id": 8, "active": false})
"""),
            ["user-7", "unavailable"],
        )

    def test_option_and_result_variants_are_destructured(self) -> None:
        self.assertEqual(
            self.run_source("""
craft option_label(value) {
    match value {
        case Some(item) if item > 10 { yield "large" }
        case Some(item) { yield "small" }
        case None { yield "empty" }
    }
}
craft result_label(value) {
    match value {
        case Ok(item) { yield "ok-" ++ text(item) }
        case Err(problem) { yield "error-" ++ text(problem) }
    }
}
emit option_label(some(11))
emit option_label(some(3))
emit option_label(none())
emit result_label(ok(42))
emit result_label(err("offline"))
"""),
            ["large", "small", "empty", "ok-42", "error-offline"],
        )

    def test_idea_matrix_workbench_example_runs_end_to_end(self) -> None:
        example = Path(__file__).resolve().parents[1] / "examples" / "pattern_matching_workbench.rpr"
        output: list[str] = []
        Interpreter(output=output.append).run(
            example.read_text(encoding="utf-8"),
            filename=str(example),
            engine="treewalk",
        )
        self.assertEqual(output[0], "=== REAPER IDEA MATRIX ===")
        self.assertIn("combinations: 18", output[2])
        self.assertIn("sampled: 7", output[3])
        self.assertIn("must-build", output[7])

    def test_no_matching_arm_fails_explicitly(self) -> None:
        with self.assertRaisesRegex(ReaperRuntimeError, "no match case accepted"):
            self.run_source("""
match 5 {
    case 1 { emit "one" }
    case 2 { emit "two" }
}
""")


class PatternMatchingTypecheckTests(unittest.TestCase):
    def test_exhaustive_option_match_is_accepted(self) -> None:
        result = check_source("""
@mode flow
craft unwrap(value: Option<Int>) -> Int {
    match value {
        case Some(item) { yield item }
        case None { yield 0 }
    }
}
""")
        self.assertTrue(result.ok, result.as_dict())

    def test_non_exhaustive_option_match_is_rejected(self) -> None:
        result = check_source("""
@mode flow
craft unwrap(value: Option<Int>) -> Int {
    match value {
        case Some(item) { yield item }
    }
}
""")
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0021", [item.code for item in result.diagnostics])

    def test_non_boolean_guard_is_rejected_when_type_is_known(self) -> None:
        result = check_source("""
@mode flow
craft classify(value: Int) -> Text {
    match value {
        case item if "always" { yield "yes" }
        case _ { yield "no" }
    }
}
""")
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0019", [item.code for item in result.diagnostics])


if __name__ == "__main__":
    unittest.main()
