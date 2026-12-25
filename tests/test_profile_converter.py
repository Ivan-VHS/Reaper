from __future__ import annotations
import unittest
from reaper.profile_converter import convert_source, ProfileConversionError

class ProfileConverterIntegrationTests(unittest.TestCase):
    def test_ka_round_trip_preserves_canonical_ast_and_trivia(self):
        from reaper.lexer import tokenize
        from reaper.parser import parse
        from reaper.syntax_profiles import resolve_syntax_profile
        source = 'craft double(value) { yield value * 2 }\nmake label := "make yield emit" # keep this comment\nemit double(21)\n'
        to_ka = convert_source(source, "demo.rpr", "ka", tokenizer=tokenize, parser=parse, profile_resolver=resolve_syntax_profile)
        self.assertIn("функція double", to_ka.converted)
        self.assertIn('"make yield emit"', to_ka.converted)
        self.assertIn("# keep this comment", to_ka.converted)
        back = convert_source(to_ka.converted, "demo.ka", "reaper", source_profile_id="ka",
                              tokenizer=tokenize, parser=parse, profile_resolver=resolve_syntax_profile)
        self.assertEqual(back.semantic_sha256, to_ka.semantic_sha256)
    def test_unknown_profile_is_rejected(self):
        from reaper.lexer import tokenize
        from reaper.parser import parse
        from reaper.syntax_profiles import resolve_syntax_profile
        with self.assertRaises(Exception):
            convert_source("make x := 1", "demo.rpr", "unknown", tokenizer=tokenize,
                           parser=parse, profile_resolver=resolve_syntax_profile)

if __name__ == "__main__":
    unittest.main()
