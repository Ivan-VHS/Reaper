from __future__ import annotations

import unittest

from reaper.lexer import Lexer


class LexerOperatorRegistryTests(unittest.TestCase):
    def test_glyph_operators_use_the_maximal_munch_registry(self) -> None:
        source = "make value := 1\nmake result := value :: fn ?? 2\nmake slice := value ... 3"
        tokens = Lexer(source, "tests/lexer_operator_registry.rpr").tokenize()
        values = {token.value for token in tokens}

        self.assertIn(":=", values)
        self.assertIn("::", values)
        self.assertIn("??", values)
        self.assertIn("...", values)

    def test_reserved_multi_character_table_is_available(self) -> None:
        self.assertIn("...", Lexer._MULTI_CHAR)
        self.assertIn("::@", Lexer._MULTI_CHAR)
        self.assertIn("=>", Lexer._RESERVED_MULTI_CHAR)
        self.assertNotIn("::", Lexer._RESERVED_MULTI_CHAR)


if __name__ == "__main__":
    unittest.main()
