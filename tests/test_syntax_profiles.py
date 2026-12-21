"""Conformance tests for Reaper's versioned multi-syntax front end."""
from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.ide_support import highlight_spans
from reaper.ir import lower
from reaper.language_service import LanguageService
from reaper.native_compiler import compile_source
from reaper.parser import parse
from reaper.runtime import Interpreter
from reaper.syntax_profiles import (
    KA_KEYWORD_ALIASES,
    REAPER_KEYWORD_ALIASES,
    SyntaxProfile,
    SyntaxProfileError,
    available_syntax_profiles,
    register_syntax_profile,
    resolve_syntax_profile,
)


class SyntaxProfileTests(unittest.TestCase):
    def test_builtin_profiles_are_versioned_and_extension_selected(self) -> None:
        profiles = {item.profile_id: item for item in available_syntax_profiles()}
        self.assertIn("reaper", profiles)
        self.assertIn("reaper-flow", profiles)
        self.assertIn("most-ru", profiles)
        self.assertIn("most-uk", profiles)
        self.assertIn("ka", profiles)
        self.assertIn("classic", profiles)
        self.assertEqual(resolve_syntax_profile(filename="main.most").profile_id, "most-ru")
        self.assertEqual(resolve_syntax_profile(filename="main.rclass").profile_id, "classic")
        self.assertEqual(resolve_syntax_profile(filename="main.rflow").profile_id, "reaper-flow")
        self.assertEqual(resolve_syntax_profile(filename="main.most-uk").profile_id, "most-uk")
        self.assertEqual(resolve_syntax_profile(filename="main.ka").profile_id, "ka")
        self.assertEqual(resolve_syntax_profile(filename="main.ka").locale, "uk")
        self.assertTrue(resolve_syntax_profile(filename="main.ka").unicode_identifiers)

    def test_most_and_ka_have_identical_alias_coverage_and_maturity(self) -> None:
        root = Path(__file__).resolve().parents[1]
        most = json.loads((root / "language" / "most_keyword_aliases.json").read_text(encoding="utf-8"))
        ka = json.loads((root / "language" / "ka_keyword_aliases.json").read_text(encoding="utf-8"))
        most_entries = most["aliases"]
        ka_entries = ka["aliases"]

        self.assertEqual(len(most_entries), 102)
        self.assertEqual(len(ka_entries), 102)
        self.assertEqual(len({item["source"] for item in most_entries}), 102)
        self.assertEqual(len({item["source"] for item in ka_entries}), 102)

        maturity = lambda entries: [
            (item["canonical"], item["support"]) for item in entries
        ]
        self.assertEqual(maturity(most_entries), maturity(ka_entries))
        for entries in (most_entries, ka_entries):
            self.assertEqual(
                {state: sum(item["support"] == state for item in entries)
                 for state in ("runtime", "lexical_reserved")},
                {"runtime": 48, "lexical_reserved": 54},
            )

        self.assertEqual(
            REAPER_KEYWORD_ALIASES,
            {item["source"]: item["canonical"] for item in most_entries},
        )
        self.assertEqual(
            KA_KEYWORD_ALIASES,
            {item["source"]: item["canonical"] for item in ka_entries},
        )

        from reaper.lexer import Lexer
        for most_alias, ka_alias in zip(most_entries, ka_entries):
            most_token = Lexer(most_alias["source"], "registry.most").tokenize()[0]
            ka_token = Lexer(ka_alias["source"], "registry.ka").tokenize()[0]
            self.assertEqual(most_token.kind, ka_token.kind)
            self.assertEqual(most_token.kind, most_alias["canonical"].upper())

    def test_explicit_profile_overrides_extension_without_content_guessing(self) -> None:
        profile = resolve_syntax_profile("most-uk", "ordinary.rpr")
        self.assertEqual(profile.profile_id, "most-uk")
        with self.assertRaises(SyntaxProfileError):
            resolve_syntax_profile("not-registered")

    def test_alias_profiles_lower_to_the_same_semantic_ir(self) -> None:
        sources = (
            ("main.rpr", "make total := 40 + 2"),
            ("main.most", "пусть total := 40 + 2"),
            ("main.ka", "нехай total := 40 + 2"),
            ("main.rclass", "let total := 40 + 2"),
        )
        shapes = []
        for filename, source in sources:
            module = lower(parse(source, filename), filename)
            shapes.append(tuple((item.op, item.argument) for item in module.code))
        self.assertEqual(shapes[0], shapes[1])
        self.assertEqual(shapes[0], shapes[2])
        self.assertEqual(shapes[0], shapes[3])

    def test_native_aot_parser_accepts_explicit_syntax_override(self) -> None:
        generated = compile_source(
            "let answer := 42", "source.rpr", syntax="classic"
        )
        self.assertIn("INT64_C(42)", generated)

    def test_ukrainian_most_and_classic_functions_share_runtime_semantics(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "math.rclass").write_text(
                "fn triple(value) { return value * 3 }\nexport triple\n",
                encoding="utf-8",
            )
            entry = root / "main.most-uk"
            source = 'імпорт "math.rclass"\nвивести triple(7)\n'
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
            self.assertEqual(output, ["21"])

    def test_ka_ukrainian_aliases_and_unicode_identifiers_execute(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "main.ka"
            source = (
                "нехай число := 21\n"
                "функція подвоїти(значення) { повернути значення * 2 }\n"
                "вивести подвоїти(число)\n"
            )
            entry.write_text(source, encoding="utf-8")
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
            self.assertEqual(output, ["42"])

        from reaper.lexer import tokenize
        tokens = tokenize("нехай сума := 7", "sample.ka")
        self.assertEqual(tokens[0].kind, "MAKE")
        self.assertEqual(tokens[0].locale, "uk")
        self.assertEqual(tokens[1].kind, "IDENT")
        self.assertEqual(tokens[1].value, "сума")

    def test_classic_frontend_can_import_a_russian_most_module(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "math.most").write_text(
                "функция удвоить(значение) { вернуть значение * 2 }\nэкспорт удвоить\n",
                encoding="utf-8",
            )
            entry = root / "main.rclass"
            source = 'import "math.most"\nprint удвоить(5)\n'
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
            self.assertEqual(output, ["10"])

    def test_editor_indexing_and_highlighting_follow_the_selected_profile(self) -> None:
        service = LanguageService()
        self.addCleanup(service.shutdown)
        uri = "file:///project/main.rclass"
        service.open(uri, "fn greet(name) {\n print name\n}")
        analysis = service.analyze(uri)
        self.assertEqual([(item.name, item.kind) for item in analysis.symbols],
                         [("greet", "function")])
        completions = {item["label"] for item in service.completion(uri, "pr")}
        self.assertIn("print", completions)

        spans = highlight_spans("нехай value := 1", "file:///project/main.most-uk")
        self.assertEqual(spans[0].kind, "keyword")
        ka_spans = highlight_spans("нехай сума := 1", "file:///project/main.ka")
        self.assertEqual(ka_spans[0].kind, "keyword")
        service.open("file:///project/main.ka", "}")
        ka_diagnostics = service.analyze("file:///project/main.ka").diagnostics
        self.assertEqual(ka_diagnostics[0].message, "неочікуваний закривальний роздільник")

    def test_duplicate_extensions_are_rejected(self) -> None:
        with self.assertRaises(SyntaxProfileError):
            register_syntax_profile(SyntaxProfile(
                "test-collision", "1", (".most",), {"let": "make"},
                "Must not take ownership of an existing extension.",
            ))


if __name__ == "__main__":
    unittest.main()
