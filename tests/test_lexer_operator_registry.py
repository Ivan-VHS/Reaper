from __future__ import annotations

import unittest

from reaper.errors import LexError
from reaper.lexer import Lexer, tokenize


class LexerOperatorRegistryTests(unittest.TestCase):
    def test_runtime_registries_are_defined_and_unique(self) -> None:
        self.assertTrue(Lexer._GLYPH_CHARS)
        self.assertEqual(Lexer._DOMAIN_TAGS, frozenset({"bus"}))
        self.assertEqual(len(Lexer._MULTI_CHAR), len(set(Lexer._MULTI_CHAR)))
        self.assertEqual(tuple(sorted(
            Lexer._MULTI_CHAR, key=lambda value: (-len(value), value)
        )), Lexer._MULTI_CHAR)

    def test_reserved_compounds_are_kept_as_single_tokens(self) -> None:
        reserved = (
            "...", "=>", "|>>", "|=>", "-+", "--", "&&&", "|||",
            "<<<", ">>>", "::@", "::*", "::?", "::!",
        )
        for spelling in reserved:
            with self.subTest(spelling=spelling):
                tokens = [
                    (token.kind, token.value)
                    for token in tokenize(f"left {spelling} right")
                    if token.kind != "EOF"
                ]
                self.assertEqual(tokens[1], ("RESERVED_OPERATOR", spelling))

    def test_context_tags_and_inline_domain_text_keep_their_meaning(self) -> None:
        line_tag = [
            (token.kind, token.value)
            for token in tokenize("::bus")
            if token.kind not in {"NEWLINE", "EOF"}
        ]
        self.assertEqual(line_tag, [("DOMAIN_TAG", "::bus")])

        inline = [
            (token.kind, token.value)
            for token in tokenize("value::bus")
            if token.kind != "EOF"
        ]
        self.assertEqual(inline, [
            ("IDENT", "value"), ("::", "::"), ("IDENT", "bus")
        ])

        metadata = [
            (token.kind, token.value)
            for token in tokenize("value::#quote")
            if token.kind != "EOF"
        ]
        self.assertEqual(metadata, [
            ("IDENT", "value"), ("META_TAG", "::#quote")
        ])

    def test_profile_gated_operators_remain_gated(self) -> None:
        with self.assertRaises(LexError):
            tokenize("left ?? right")
        expressive = tokenize("left ?? right", syntax="reaper-expressive-v2")
        self.assertIn(("??", "??"), [(token.kind, token.value) for token in expressive])

        core_range = [
            (token.kind, token.value)
            for token in tokenize("1..=2")
            if token.kind != "EOF"
        ]
        self.assertNotIn(("..=", "..="), core_range)
        self.assertIn(("..", ".."), core_range)
        self.assertIn(("=", "="), core_range)

        expressive_range = tokenize("1..=2", syntax="reaper-expressive-v2")
        self.assertIn(("..=", "..="), [
            (token.kind, token.value) for token in expressive_range
        ])


if __name__ == "__main__":
    unittest.main()
