"""Conformance tests for Reaper's versioned multi-syntax front end."""
from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.errors import LexError, ParseError
from reaper.ide_support import highlight_spans
from reaper.ir import lower
from reaper.language_service import LanguageService
from reaper.native_compiler import compile_source
from reaper.parser import parse
from reaper.lexer import tokenize
from reaper.errors import ParseError
from reaper.typecheck import check_source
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
        self.assertIn("reaper-expressive-v2", profiles)
        self.assertIn("most-ru", profiles)
        self.assertIn("most-uk", profiles)
        self.assertIn("ka", profiles)
        self.assertIn("classic", profiles)
        self.assertEqual(resolve_syntax_profile(filename="main.most").profile_id, "most-ru")
        self.assertEqual(resolve_syntax_profile(filename="main.rclass").profile_id, "classic")
        self.assertEqual(resolve_syntax_profile(filename="main.rflow").profile_id, "reaper-flow")
        self.assertEqual(resolve_syntax_profile(filename="main.rpr2").profile_id, "reaper-expressive-v2")
        self.assertEqual(resolve_syntax_profile(filename="main.rpr2").grammar_id, "reaper-expressive-v2")
        self.assertEqual(resolve_syntax_profile(filename="main.most-uk").profile_id, "most-uk")
        self.assertEqual(resolve_syntax_profile(filename="main.most-uk").default_locale, "uk")
        self.assertEqual(resolve_syntax_profile(filename="main.ka").profile_id, "ka")
        self.assertEqual(resolve_syntax_profile(filename="main.ka").locale, "uk")
        self.assertTrue(resolve_syntax_profile(filename="main.ka").unicode_identifiers)
        self.assertEqual(resolve_syntax_profile(filename="main.most").locale, "ru")
        self.assertTrue(resolve_syntax_profile(filename="main.most").unicode_identifiers)
        self.assertEqual(resolve_syntax_profile(filename="main.most").version, "1.0.0")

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
            ("main.ka", "нехай total := 40 + 2"),
        )
        shapes = []
        for filename, source in sources:
            module = lower(parse(source, filename), filename)
            shapes.append(tuple((item.op, item.argument) for item in module.code))
        self.assertEqual(shapes[0], shapes[1])
        self.assertEqual(shapes[0], shapes[2])
        self.assertEqual(shapes[0], shapes[3])

    def test_most_and_ka_sources_share_identical_semantics_and_ir(self) -> None:
        sources = (
            ("main.rpr", "craft double(value) { yield value * 2 }\nmake total := [1, 2, 3] :: map(double) :: sum()\nemit total\n"),
            ("main.most", "функция double(value) { вернуть value * 2 }\nобъявить total := [1, 2, 3] :: map(double) :: sum()\nпоказать total\n"),
            ("main.ka", "функція double(value) { повернути value * 2 }\nнехай total := [1, 2, 3] :: map(double) :: sum()\nвивести total\n"),
        )
        shapes = []
        for filename, source in sources:
            module = lower(parse(source, filename), filename)
            shapes.append(tuple((item.op, item.argument) for item in module.code))
            output: list[str] = []
            Interpreter(output=output.append).run(source, filename)
            self.assertEqual(output, ["12"])
        self.assertEqual(shapes[0], shapes[1])
        self.assertEqual(shapes[0], shapes[2])

    def test_profile_aliases_are_exact_and_reserved_words_fail_closed(self) -> None:
        from reaper.lexer import tokenize
        self.assertEqual(tokenize("нехай value := 1", "main.most")[0].kind, "IDENT")
        self.assertEqual(tokenize("объявить value := 1", "main.ka")[0].kind, "IDENT")
        self.assertEqual(tokenize("ритуал handler", "main.most")[0].kind, "FN")
        with self.assertRaises(ParseError):
            parse("ритуал handler {}", "main.most")

    def test_most_and_ka_unicode_identifiers_execute(self) -> None:
        programs = (
            ("main.most", "функция удвоить(значение) { вернуть значение * 2 }\nобъявить сумма := удвоить(21)\nпоказать сумма\n"),
            ("main.ka", "функція подвоїти(значення) { повернути значення * 2 }\nнехай сума := подвоїти(21)\nвивести сума\n"),
        )
        for filename, source in programs:
            output: list[str] = []
            Interpreter(output=output.append).run(source, filename)
            self.assertEqual(output, ["42"])

    def test_unicode_identifiers_follow_the_pinned_xid_contract(self) -> None:
        from reaper.lexer import tokenize

        decomposed_name = "е\u0301мя"
        for filename in ("main.most", "main.ka"):
            tokens = tokenize(f"{decomposed_name} := 1", filename)
            self.assertEqual(tokens[0].kind, "IDENT")
            self.assertEqual(tokens[0].value, decomposed_name)

            for invalid_name in ("😀name", "\u0301name", "Ж★name"):
                with self.subTest(filename=filename, invalid_name=invalid_name):
                    with self.assertRaises(LexError):
                        tokenize(f"{invalid_name} := 1", filename)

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

        unicode_tokens = tokenize(
            "нехай змінна_тест := 1\n"
            "нехай функція_ґ := 2\n"
            "нехай лічильник := 3",
            "unicode.ka",
        )
        identifiers = [
            token.value for token in unicode_tokens if token.kind == "IDENT"
        ]
        self.assertEqual(
            identifiers, ["змінна_тест", "функція_ґ", "лічильник"]
        )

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

        spans = highlight_spans("объявить value := 1", "file:///project/main.most")
        self.assertEqual(spans[0].kind, "keyword")
        ukrainian_spans = highlight_spans("нехай сума := 1", "file:///project/main.most-uk")
        self.assertEqual(ukrainian_spans[0].kind, "keyword")
        ka_spans = highlight_spans("нехай сума := 1", "file:///project/main.ka")
        self.assertEqual(ka_spans[0].kind, "keyword")
        service.open("file:///project/main.ka", "}")
        ka_diagnostics = service.analyze("file:///project/main.ka").diagnostics
        self.assertEqual(ka_diagnostics[0].message, "неочікуваний закривальний роздільник")

    def test_ka_alias_registry_matches_the_reference_frontend(self) -> None:
        registry_path = Path(__file__).resolve().parents[1] / "language" / "ka_keyword_aliases.json"
        registry = json.loads(registry_path.read_text(encoding="utf-8"))
        self.assertEqual(registry["schema"], "ka-keyword-aliases/v1")
        aliases = {item["source"]: item["canonical"] for item in registry["aliases"]}
        self.assertEqual(aliases, KA_KEYWORD_ALIASES)
        self.assertEqual(len(aliases), 108)
        self.assertEqual(sum(item["support"] == "runtime" for item in registry["aliases"]), 51)
        self.assertEqual(sum(item["support"] == "lexical_reserved" for item in registry["aliases"]), 57)
    def test_ka_vscode_language_registration_matches_profile(self) -> None:
        root = Path(__file__).resolve().parents[1]
        package = json.loads((root / "editors" / "vscode" / "package.json").read_text(encoding="utf-8"))
        ka = next(item for item in package["contributes"]["languages"] if item["id"] == "ka")
        self.assertIn(".ka", ka["extensions"])
        grammar = next(item for item in package["contributes"]["grammars"] if item["language"] == "ka")
        self.assertEqual(grammar["scopeName"], "source.ka")
        grammar_path = root / "editors" / "vscode" / grammar["path"].removeprefix("./")
        syntax = json.loads(grammar_path.read_text(encoding="utf-8"))
        keyword_pattern = syntax["repository"]["keywords"]["patterns"][0]["match"]
        for word in ("нехай", "функція", "повернути", "вивести", "і", "у"):
            self.assertIn(word, keyword_pattern)
    def test_ka_example_executes_with_ukrainian_defaults(self) -> None:
        example = Path(__file__).resolve().parents[1] / "examples" / "ka" / "hello.ka"
        source = example.read_text(encoding="utf-8")
        tokens = tokenize(source, str(example))
        ukrainian_words = {"функція", "повернути", "нехай", "вивести"}
        selected = [token for token in tokens if token.value in ukrainian_words]
        self.assertEqual({token.locale for token in selected}, {"uk"})
        self.assertEqual({token.kind for token in selected}, {"CRAFT", "YIELD", "MAKE", "EMIT"})

        output: list[str] = []
        Interpreter(output=output.append).run(source, str(example))
        self.assertEqual(output, ["42"])

    def test_ka_diagnostics_are_ukrainian_without_a_locale_directive(self) -> None:
        checked = check_source('вивести "text" ++ 2', "broken.ka")
        self.assertFalse(checked.ok)
        self.assertEqual(checked.diagnostics[0].locale, "uk")
        self.assertIn("потребує операнди Text", checked.diagnostics[0].message)

        with self.assertRaises(ParseError) as caught:
            parse("вивести )", "broken.ka")
        self.assertEqual(caught.exception.locale, "uk")
        self.assertIn("очікувався вираз", str(caught.exception))

    def test_ka_editor_completion_and_highlighting_use_ukrainian_words(self) -> None:
        service = LanguageService()
        self.addCleanup(service.shutdown)
        uri = "file:///project/main.ka"
        source = "нехай результат := 42\nвивести результат"
        service.open(uri, source)
        labels = {item["label"] for item in service.completion(uri, "ви")}
        self.assertIn("вивести", labels)
        spans = highlight_spans(source, uri)
        self.assertEqual(
            [source[span.start:span.end] for span in spans if span.kind == "keyword"],
            ["нехай", "вивести"],
        )
        self.assertIn(".ka", SOURCE_EXTENSIONS)
        ordinary_spans = highlight_spans("і у нехай", "file:///project/main.rpr")
        self.assertEqual([source for source in ordinary_spans], [])
    def test_duplicate_extensions_are_rejected(self) -> None:
        with self.assertRaises(SyntaxProfileError):
            register_syntax_profile(SyntaxProfile(
                "test-collision", "1", (".most",), {"let": "make"},
                "Must not take ownership of an existing extension.",
            ))


    def test_russian_most_alias_registry_is_exported_and_used_by_lexer(self) -> None:
        from reaper.lexer import KEYWORD_ALIASES
        from reaper.syntax_profiles import MOST_RU_KEYWORD_ALIASES, REAPER_KEYWORD_ALIASES

        self.assertEqual(MOST_RU_KEYWORD_ALIASES, REAPER_KEYWORD_ALIASES)
        self.assertEqual(KEYWORD_ALIASES, MOST_RU_KEYWORD_ALIASES)
        tokens = tokenize(
            "функция удвоить(значение) { вернуть значение * 2 }",
            "sample.most",
        )
        self.assertEqual(tokens[0].kind, "CRAFT")
        self.assertTrue(any(token.kind == "YIELD" for token in tokens))


if __name__ == "__main__":
    unittest.main()
