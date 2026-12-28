from __future__ import annotations

import unittest

from reaper.errors import LexError, ParseError
from reaper.lexer import Lexer
from reaper.parser import Parser


class FrontendBoundaryTests(unittest.TestCase):
    def test_empty_source_produces_an_empty_program(self) -> None:
        tokens = Lexer("").tokenize()
        program = Parser(tokens).parse()
        self.assertEqual(program.kind, "program")
        self.assertEqual(program.children, [])

    def test_nul_and_invalid_unicode_surrogates_are_rejected(self) -> None:
        for source in ("before\x00after", "\ud800"):
            with self.subTest(source=repr(source)):
                with self.assertRaises(LexError):
                    Lexer(source, filename="bad.rpr").tokenize()

    def test_composition_operator_is_lexed_as_one_token(self) -> None:
        tokens = Lexer("make x := left :: right").tokenize()
        self.assertEqual(sum(token.value == "::" for token in tokens), 1)

    def test_deep_expression_nesting_fails_with_language_error(self) -> None:
        depth = 140
        source = "(" * depth + "1" + ")" * depth
        tokens = Lexer(source, filename="deep.rpr").tokenize()
        with self.assertRaises(ParseError):
            Parser(tokens, filename="deep.rpr").parse()

    def test_source_byte_limit_is_enforced_before_token_growth(self) -> None:
        from reaper.lexer import MAX_SOURCE_BYTES
        source = "a" * (MAX_SOURCE_BYTES + 1)
        with self.assertRaises(LexError):
            Lexer(source, filename="oversized.rpr").tokenize()


if __name__ == "__main__":
    unittest.main()
