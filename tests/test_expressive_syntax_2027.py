from __future__ import annotations

import unittest

from reaper.errors import LexError, ParseError
from reaper.lexer import tokenize
from reaper.parser import parse
from reaper.runtime import Interpreter


class ExpressiveSyntax2027Tests(unittest.TestCase):
    def run_both(self, source: str, *, limit: int = 10_000) -> list[list[str]]:
        outputs: list[list[str]] = []
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            interpreter = Interpreter(output=output.append, max_collection_items=limit)
            interpreter.run(source, filename="main.rpr2", engine=engine)
            outputs.append(output)
        return outputs

    def test_profile_is_selected_by_rpr2_extension(self) -> None:
        tokens = tokenize("nothing ?? 7", "main.rpr2")
        self.assertEqual(tokens[0].grammar_id, "reaper-expressive-v2")
        self.assertEqual(tokens[1].kind, "??")

        with self.assertRaises(LexError):
            tokenize("nothing ?? 7", "main.rpr")

    def test_null_coalescing_is_lazy_in_treewalk_and_vm(self) -> None:
        source = """
        emit nothing ?? 7
        emit 7 ?? (1 / 0)
        emit nothing ?? (3 + 4)
        emit false ?? 8
        emit 0 ?? 8
        emit "" ?? 8
        """
        expected = ["7", "7", "7", "false", "0", ""]
        self.assertEqual(self.run_both(source), [expected, expected])

    def test_null_coalescing_is_right_associative(self) -> None:
        tree = parse("emit nothing ?? 2 ?? 3", "main.rpr2")
        expression = tree.children[0].children[0]
        self.assertEqual(expression.kind, "binary")
        self.assertEqual(expression.value, "??")
        self.assertEqual(expression.children[1].kind, "binary")
        self.assertEqual(expression.children[1].value, "??")

    def test_half_open_and_closed_ranges_are_directional(self) -> None:
        source = """
        each value in 1 ..< 4 { emit value }
        each value in 1 ..= 3 { emit value }
        each value in 3 ..< 0 { emit value }
        each value in 3 ..= 1 { emit value }
        each value in 4 ..< 4 { emit value }
        each value in 4 ..= 4 { emit value }
        """
        expected = ["1", "2", "3", "1", "2", "3", "3", "2", "1", "3", "2", "1", "4"]
        self.assertEqual(self.run_both(source), [expected, expected])

    def test_v1_inclusive_range_spelling_remains_unchanged(self) -> None:
        output: list[str] = []
        Interpreter(output=output.append).run(
            "each value in 1 .. 3 { emit value }",
            filename="main.rpr",
        )
        self.assertEqual(output, ["1", "2", "3"])

    def test_range_operators_enforce_collection_limits(self) -> None:
        with self.assertRaisesRegex(Exception, "range item limit"):
            Interpreter(output=lambda _value: None, max_collection_items=2).run(
                "emit 1 ..= 3",
                filename="main.rpr2",
            )

    def test_exponentiation_binds_tighter_than_unary_signs(self) -> None:
        tree = parse("emit -2 ** 2", "main.rpr2")
        expression = tree.children[0].children[0]
        self.assertEqual(expression.kind, "unary")
        self.assertEqual(expression.children[0].kind, "binary")
        self.assertEqual(expression.children[0].value, "**")

    def test_chained_ranges_require_explicit_grouping(self) -> None:
        with self.assertRaises(ParseError):
            parse("emit 1 ..< 2 ..= 3", "main.rpr2")


if __name__ == "__main__":
    unittest.main()
