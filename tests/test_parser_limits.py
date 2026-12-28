"""Bounded nesting and source-span tests for the shared Reaper parser."""

from __future__ import annotations

import unittest

from reaper.errors import ParseError
from reaper.parser import MAX_BLOCK_DEPTH, MAX_EXPRESSION_DEPTH, MAX_TYPE_DEPTH, Parser, parse
from reaper.lexer import tokenize


class ParserBoundTests(unittest.TestCase):
    def test_expression_nesting_is_bounded_and_localized_for_ka(self) -> None:
        depth = MAX_EXPRESSION_DEPTH + 1
        source = "(" * depth + "1" + ")" * depth
        with self.assertRaises(ParseError) as caught:
            parse(source, "deep.ka")
        self.assertIn("перевищено межу вкладеності виразів", str(caught.exception))
        self.assertEqual(caught.exception.locale, "uk")

    def test_block_nesting_is_bounded_and_localized_for_ka(self) -> None:
        depth = MAX_BLOCK_DEPTH + 1
        source = "якщо істина {" * depth + "вивести 1" + "}" * depth
        with self.assertRaises(ParseError) as caught:
            parse(source, "deep.ka")
        self.assertIn("перевищено межу вкладеності блоків", str(caught.exception))
        self.assertEqual(caught.exception.locale, "uk")

    def test_ka_function_calls_and_blocks_keep_complete_source_spans(self) -> None:
        source = (
            "функція f(x) {\n"
            "    повернути x\n"
            "}\n"
            "нехай n := f(21)\n"
            "вивести n"
        )
        tree = parse(source, "span.ka")
        pending = [tree]
        calls = []
        blocks = []
        while pending:
            node = pending.pop()
            if node.kind == "call":
                calls.append(node)
            if node.kind == "block":
                blocks.append(node)
            pending.extend(
                child for child in (node.children or [])
                if hasattr(child, "kind")
            )
        self.assertEqual(len(calls), 1)
        self.assertEqual(len(blocks), 1)
        for node in (calls[0], blocks[0]):
            self.assertIsNotNone(node.span)
            self.assertEqual(node.span.source_id, "span.ka")
            self.assertLess(node.span.start, node.span.end)

    def test_nested_generic_types_are_bounded(self) -> None:
        depth = MAX_TYPE_DEPTH + 1
        source = "Box<" * depth + "Number" + ">" * depth
        parser = Parser(tokenize(source, "deep-type.rpr"), "deep-type.rpr")
        with self.assertRaises(ParseError) as caught:
            parser._type_expression()
        self.assertIn("type nesting exceeds maximum depth", str(caught.exception))

    def test_attempt_recover_finally_uses_the_restored_block_parser(self) -> None:
        tree = parse(
            "attempt { emit 1 } recover error { emit 2 } finally { emit 3 }",
            "attempt.rpr",
        )
        self.assertEqual(tree.children[0].kind, "attempt")
        self.assertEqual(len(tree.children[0].children), 3)


if __name__ == "__main__":
    unittest.main()
