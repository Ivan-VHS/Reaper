"""Conformance tests for Reaper's versioned multi-syntax front end."""
from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.ide_support import SOURCE_EXTENSIONS, highlight_spans
from reaper.ir import lower
from reaper.language_service import LanguageService
from reaper.native_compiler import compile_source
from reaper.parser import parse
from reaper.lexer import tokenize
from reaper.errors import LexError, ParseError
from reaper.typecheck import check_source
from reaper.runtime import Interpreter
from reaper.syntax_profiles import (
    KA_KEYWORD_ALIASES,
    MOST_UK_KEYWORD_ALIASES,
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
        self.assertIn("reaper-unicode", profiles)
        self.assertIn("reaper-flow", profiles)
        self.assertIn("reaper-expressive-v2", profiles)
        self.assertIn("most-ru", profiles)
        self.assertIn("most-uk", profiles)
        self.assertIn("ka", profiles)
        self.assertIn("classic", profiles)
        self.assertEqual(resolve_syntax_profile(filename="main.most").profile_id, "most-ru")
        self.assertEqual(resolve_syntax_profile(filename="main.rclass").profile_id, "classic")
        self.assertEqual(resolve_syntax_profile(filename="main.rflow").profile_id, "reaper-flow")
        self.assertEqual(resolve_syntax_profile(filename="main.rpru").profile_id, "reaper-unicode")
        self.assertTrue(profiles["reaper-unicode"].unicode_identifiers)
        self.assertEqual(resolve_syntax_profile(filename="main.rpr2").profile_id, "reaper-expressive-v2")
        self.assertEqual(resolve_syntax_profile(filename="main.rpr2").grammar_id, "reaper-expressive-v2")
        self.assertEqual(resolve_syntax_profile(filename="main.most-uk").profile_id, "most-uk")
        self.assertEqual(resolve_syntax_profile(filename="main.most-uk").default_locale, "uk")
        self.assertEqual(resolve_syntax_profile(filename="main.ka").profile_id, "ka")
        self.assertEqual(resolve_syntax_profile(filename="main.ka").default_locale, "uk")
        self.assertTrue(profiles["ka"].unicode_identifiers)
        self.assertFalse(profiles["reaper"].unicode_identifiers)

    def test_reaper_unicode_identifiers_execute_in_both_reference_engines(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "main.rpru"
            source = (
                "craft удвоїти(значення) { yield значення * 2 }\n"
                "make café := 21\n"
                "make 结果 := удвоїти(café)\n"
                "emit 结果\n"
            )
            entry.write_text(source, encoding="utf-8")

            for engine in ("treewalk", "vm"):
                output: list[str] = []
                Interpreter(output=output.append).run(
                    source, str(entry), engine=engine
                )
                self.assertEqual(output, ["42"])

        tokens = tokenize(
            "make café := 1\nmake e\u0301 := 2", "exact.rpru"
        )
        identifiers = [token.value for token in tokens if token.kind == "IDENT"]
        self.assertEqual(identifiers, ["café", "e\u0301"])

        # The canonical .rpr profile remains ASCII-first and is not widened.
        with self.assertRaises(LexError):
            tokenize("make café := 1", "legacy.rpr")

        # Unicode punctuation, emoji and a leading combining mark are not names.
        for invalid_name in ("😀name", "\u0301name", "a\u200Bname"):
            with self.subTest(invalid_name=invalid_name):
                with self.assertRaises(LexError):
                    tokenize(f"make {invalid_name} := 1", "invalid.rpru")

    def test_unicode_profile_is_recorded_in_machine_readable_language_contract(self) -> None:
        root = Path(__file__).resolve().parents[1]
        contract = json.loads(
            (root / "language" / "language-canon.v1.json").read_text(encoding="utf-8")
        )
        profile = next(
            item for item in contract["profiles"]
            if item["id"] == "reaper-unicode"
        )
        self.assertEqual(profile["kind"], "unicode-identifiers")
        self.assertEqual(profile["source_extension"], ".rpru")
        self.assertEqual(profile["grammar_id"], "reaper-core-v1")
        self.assertFalse(profile["implementation"]["native_c17_lexer"])
        self.assertFalse(profile["implementation"]["native_aot"])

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
        self.assertIn(".rpru", SOURCE_EXTENSIONS)
        unicode_spans = highlight_spans(
            "craft удвоїти(значення) { yield значення }",
            "file:///project/main.rpru",
        )
        self.assertTrue(unicode_spans)
        ordinary_spans = highlight_spans("і у нехай", "file:///project/main.rpr")
        self.assertEqual([source for source in ordinary_spans], [])
    def test_duplicate_extensions_are_rejected(self) -> None:
        with self.assertRaises(SyntaxProfileError):
            register_syntax_profile(SyntaxProfile(
                "test-collision", "1", (".most",), {"let": "make"},
                "Must not take ownership of an existing extension.",
            ))



    def test_ka_pattern_matching_aliases_run_in_both_engines(self) -> None:
        source = (
            "нехай стан := істина\n"
            "вибір стан {\n"
            "    випадок істина за_умови стан { вивести \"так\" }\n"
            "    випадок хиба { вивести \"ні\" }\n"
            "}\n"
        )
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "match.ka"
            for engine in ("treewalk", "vm"):
                output: list[str] = []
                Interpreter(output=output.append).run(source, str(entry), engine=engine)
                self.assertEqual(output, ["так"], engine)
        checked = check_source(source, "match.ka")
        self.assertTrue(checked.ok, [item.message for item in checked.diagnostics])



    def test_ka_recovery_aliases_execute_in_both_engines(self) -> None:
        source = (
            "спробувати { кинути \"boom\" }\n"
            "обробити failure { вивести \"caught\" }\n"
            "нарешті { вивести \"done\" }\n"
        )
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            Interpreter(output=output.append).run(source, "recover.ka", engine=engine)
            self.assertEqual(output, ["caught", "done"], engine)


if __name__ == "__main__":
    unittest.main()
