"""Regression tests for Reaper's bounded parser recovery and list syntax."""

from __future__ import annotations

import unittest

from reaper.errors import LexError, ParseError
from reaper.parser import Parser, parse, parse_recovering
from reaper.lexer import tokenize


def walk(node):
    pending = [node]
    while pending:
        current = pending.pop()
        yield current
        pending.extend(
            child for child in (current.children or [])
            if hasattr(child, "kind")
        )


class ParserRecoveryTests(unittest.TestCase):
    def test_recovers_after_errors_at_top_level_and_inside_blocks(self) -> None:
        source = (
            "make before := 1\n"
            "make broken :=\n"
            "make after := 2\n"
            "when true {\n"
            "    make inner_broken :=\n"
            "    emit 7\n"
            "}\n"
            "make final := 3\n"
        )

        report = parse_recovering(source, "recovery.rpr")

        self.assertFalse(report.ok)
        self.assertEqual(len(report.diagnostics), 2)
        self.assertEqual(report.diagnostics_dropped, 0)
        self.assertTrue(all(item.code == "RPR-E0013" for item in report.diagnostics))
        self.assertTrue(all(item.stage == "parse" for item in report.diagnostics))

        declarations = [
            node.value[0]
            for node in report.tree.children
            if node.kind == "declare"
        ]
        self.assertEqual(declarations, ["before", "after", "final"])

        when_node = next(node for node in report.tree.children if node.kind == "when")
        then_block = when_node.children[1]
        self.assertEqual([node.kind for node in then_block.children], ["emit"])

    def test_recovery_respects_open_delimiters(self) -> None:
        source = (
            "make broken := invoke(\n"
            "    make not_a_statement := 4\n"
            ")\n"
            "make kept := 5\n"
        )

        report = parse_recovering(source, "delimiter-recovery.rpr")

        self.assertEqual(len(report.diagnostics), 1)
        declarations = [
            node.value[0]
            for node in report.tree.children
            if node.kind == "declare"
        ]
        self.assertEqual(declarations, ["kept"])

    def test_diagnostic_limit_is_bounded_and_reports_dropped_errors(self) -> None:
        source = (
            "make first_bad :=\n"
            "make second_bad :=\n"
            "make third_bad :=\n"
            "emit 9\n"
        )

        report = parse_recovering(source, "diagnostic-limit.rpr", max_diagnostics=1)

        self.assertEqual(len(report.diagnostics), 1)
        self.assertEqual(report.diagnostics_dropped, 2)
        self.assertFalse(report.ok)
        self.assertEqual(report.tree.children[-1].kind, "emit")

    def test_strict_parse_still_raises_on_first_error(self) -> None:
        with self.assertRaises(ParseError):
            parse("make broken :=\nmake later := 2\n", "strict.rpr")

    def test_lexical_errors_are_not_hidden_by_parser_recovery(self) -> None:
        with self.assertRaises(LexError):
            parse_recovering('make value := "unterminated\n', "lexical.rpr")

    def test_parser_rejects_incomplete_or_ambiguous_token_streams(self) -> None:
        with self.assertRaises(ParseError):
            Parser([], "empty.rpr")

        tokens = tokenize("emit 1", "interior-eof.rpr")
        tokens.insert(0, tokens[-1])
        with self.assertRaises(ParseError):
            Parser(tokens, "interior-eof.rpr")


class TrailingCommaTests(unittest.TestCase):
    def test_trailing_commas_in_functions_calls_lists_maps_and_generics(self) -> None:
        source = (
            "craft identity<T,>(value: T,) -> T {\n"
            "    yield value\n"
            "}\n"
            "make values := [1, 2, 3,]\n"
            'make record := {"left": 1, "right": 2,}\n'
            "make result := identity(values[0],)\n"
        )

        tree = parse(source, "trailing-commas.rpr")
        kinds = [node.kind for node in walk(tree)]

        self.assertIn("function", kinds)
        self.assertIn("list", kinds)
        self.assertIn("map", kinds)
        self.assertIn("call", kinds)

    def test_trailing_commas_in_match_patterns(self) -> None:
        tree = parse(
            "match [1, 2] {\n"
            "    case [first, second,] { emit first }\n"
            "    case _ { emit 0 }\n"
            "}\n",
            "pattern-commas.rpr",
        )
        match_node = tree.children[0]
        self.assertEqual(match_node.kind, "match")
        self.assertEqual(match_node.children[1].value, ("list", (("bind", "first"), ("bind", "second"))))


if __name__ == "__main__":
    unittest.main()
