from __future__ import annotations

import unittest

from reaper.errors import LexError
from reaper.lexer import Lexer, tokenize


class MultiCharacterOperatorRegressionTests(unittest.TestCase):
    def test_common_operator_table_is_defined_and_scannable(self) -> None:
        self.assertEqual(len(Lexer._MULTI_CHAR), len(set(Lexer._MULTI_CHAR)))
        for operator in Lexer._MULTI_CHAR:
            with self.subTest(operator=operator):
                tokens = tokenize(f"left {operator} right")
                matches = [token for token in tokens if token.value == operator]
                self.assertEqual(len(matches), 1)
                self.assertEqual(matches[0].kind, operator)

    def test_double_colon_keeps_its_contextual_meaning(self) -> None:
        inline = tokenize("left::right")
        self.assertTrue(any(token.kind == "::" and token.value == "::" for token in inline))

        line_step = tokenize(":: value")
        self.assertEqual(line_step[0].kind, "PIPE")
        self.assertEqual(line_step[0].value, "::")

    def test_null_coalescing_remains_expressive_profile_only(self) -> None:
        with self.assertRaises(LexError):
            tokenize("left ?? right")

        expressive = tokenize("left ?? right", syntax="reaper-expressive-v2")
        self.assertTrue(any(token.kind == "??" and token.value == "??" for token in expressive))


if __name__ == "__main__":
    unittest.main()
