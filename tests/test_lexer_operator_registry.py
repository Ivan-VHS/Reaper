from __future__ import annotations

import unittest

from reaper.lexer import Lexer, tokenize


class MultiCharacterOperatorRegressionTests(unittest.TestCase):
    def test_longest_match_table_scans_active_and_reserved_operators(self) -> None:
        self.assertEqual(len(Lexer._MULTI_CHAR), len(set(Lexer._MULTI_CHAR)))
        for operator in Lexer._MULTI_CHAR:
            with self.subTest(operator=operator):
                tokens = tokenize(f"left {operator} right")
                matches = [token for token in tokens if token.value == operator]
                self.assertEqual(len(matches), 1)
                expected_kind = (
                    "RESERVED_OPERATOR"
                    if operator in Lexer._RESERVED_MULTI_CHAR
                    else operator
                )
                self.assertEqual(matches[0].kind, expected_kind)

    def test_contextual_pipeline_and_domain_tags_remain_distinct(self) -> None:
        inline = tokenize("left::right")
        self.assertTrue(any(token.kind == "::" and token.value == "::" for token in inline))

        line_step = tokenize(":: value")
        self.assertEqual((line_step[0].kind, line_step[0].value), ("PIPE", "::"))

        tokens = [
            (token.kind, token.value)
            for token in tokenize("::bus\nvalue::bus")
            if token.kind not in {"NEWLINE", "EOF"}
        ]
        self.assertEqual(
            tokens,
            [
                ("DOMAIN_TAG", "::bus"),
                ("IDENT", "value"),
                ("::", "::"),
                ("IDENT", "bus"),
            ],
        )

    def test_range_and_null_operators_are_scanned_in_core_profile(self) -> None:
        tokens = [
            (token.kind, token.value)
            for token in tokenize("1..=2 3..<4 left?.name left ?? fallback")
            if token.kind != "EOF"
        ]
        self.assertIn(("..=", "..="), tokens)
        self.assertIn(("..<", "..<"), tokens)
        self.assertIn(("?.", "?."), tokens)
        self.assertIn(("??", "??"), tokens)


if __name__ == "__main__":
    unittest.main()
