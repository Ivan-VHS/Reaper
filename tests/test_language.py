from __future__ import annotations

import unittest

from reaper import ExecutionLimitError, Interpreter, LexError, ParseError, ReaperRuntimeError
from reaper.lexer import tokenize
from reaper.parser import parse
from reaper.operator_registry import OPERATOR_COUNT, operator_catalog, glyph_for_id, operator_by_glyph
from reaper.diagnostic_catalog import diagnose_exception
from reaper.typecheck import check_source


class LexerTests(unittest.TestCase):
    def test_mood_vocabulary_stays_contextual_and_exact(self) -> None:
        for modifier in MOOD_MODIFIERS:
            with self.subTest(modifier=modifier):
                tree = parse(f'{modifier} craft marked() {{ yield "ok" }}')
                self.assertEqual(tree.children[0].metadata["mood_modifiers"], (modifier,))
        self.assertEqual(mood_modifier_family("ultra"), "intensity")
        self.assertEqual(mood_modifier_family("melancholic"), "negative")
        self.assertEqual(mood_modifier_family("joyful"), "positive")
        self.assertEqual(mood_modifier_family("superhappy"), "compound")
        self.assertIsNone(mood_modifier_family("joyfull"))

    def test_russian_keyword_aliases(self) -> None:
        tokens = tokenize("""пусть число := истина
переменная сумма := 0
если не ложь и число { вывести сумма }""", "sample.most")
        self.assertEqual(
            [token.kind for token in tokens[:15]],
            ["MAKE", "IDENT", ":=", "TRUE", "NEWLINE", "VARY", "IDENT", ":=", "NUMBER", "NEWLINE", "WHEN", "NOT", "FALSE", "AND", "IDENT"],
        )

    def test_extended_russian_keywords_are_reserved_and_exact(self) -> None:
        aliases = [
            ("попытка", "attempt"),
            ("обработать", "recover"),
            ("наконец", "finally"),
            ("бросить", "throw"),
            ("модуль", "module"),
            ("публичный", "pub"),
            ("процедура", "fn"),
            ("структура", "struct"),
            ("перечисление", "enum"),
            ("типаж", "trait"),
            ("реализация", "impl"),
            ("тип", "type"),
            ("константа", "const"),
            ("связать", "let"),
            ("изменяемый", "mut"),
            ("возврат", "return"),
            ("условие", "if"),
            ("альтернатива", "else"),
            ("выбор", "match"),
            ("область", "region"),
            ("сырой", "raw"),
            ("арена", "arena"),
            ("сигнал", "signal"),
            ("асинхронно", "async"),
            ("ожидать", "await"),
            ("тест", "test"),
            ("вычислить_при_сборке", "comptime"),
            ("требует", "requires"),
            ("гарантирует", "ensures"),
            ("небезопасно", "unsafe"),
            ("внешний", "extern"),
            ("где", "where"),
            ("уничтожить", "drop"),
            ("для_каждого", "for"),
            ("прервать", "break"),
            ("продолжить", "continue"),
            ("отложить", "defer"),
        ]
        words = [alias for alias, _canonical in aliases]
        expected = [canonical.upper() for _alias, canonical in aliases]
        tokens = tokenize(" ".join(words))
        self.assertEqual([token.kind for token in tokens[:-1]], expected)
        self.assertEqual([token.value for token in tokens[:-1]], words)

        # No stemming or automatic case/inflection guessing is performed.
        unknown = tokenize("структуры модулем", "sample.most")
        self.assertEqual([token.kind for token in unknown], ["IDENT", "IDENT", "EOF"])

    def test_reserved_native_vocabulary_has_no_false_runtime_claim(self) -> None:
        # These words are lexed as reserved tokens, but declaration grammar is
        # still acceptance-gated in the native compiler track.
        tokens = tokenize("модуль структура асинхронно вычислить_при_сборке")
        self.assertEqual([token.kind for token in tokens[:-1]], ["MODULE", "STRUCT", "ASYNC", "COMPTIME"])

    def test_keywords_and_unicode_identifiers(self) -> None:
        tokens = tokenize("make утка := true # comment\nemit утка", "sample.most")
        self.assertEqual(
            [token.kind for token in tokens[:-1]],
            ["MAKE", "IDENT", ":=", "TRUE", "NEWLINE", "EMIT", "IDENT"],
        )

    def test_non_ascii_identifiers_require_an_enabled_profile(self) -> None:
        # Localized keyword aliases remain accepted in every surface profile,
        # but arbitrary Unicode names belong to .most/.most-uk/.ka.
        self.assertEqual(tokenize("пусть value0 := 1")[0].kind, "MAKE")
        for source in ("emit утка", "emit λ", "emit 名"):
            with self.subTest(source=source):
                with self.assertRaises(LexError):
                    tokenize(source)

    def test_utf8_is_allowed_inside_strings_and_comments(self) -> None:
        tokens = tokenize('# комментарий\nemit "Привіт 🌍"')
        self.assertEqual(tokens[0].kind, "NEWLINE")
        self.assertEqual(tokens[1].kind, "EMIT")
        self.assertEqual(tokens[2].kind, "STRING")
        self.assertEqual(tokens[2].value, "Привіт 🌍")

    def test_string_escapes(self) -> None:
        self.assertEqual(tokenize('emit "a\\nb"')[1].value, "a\nb")

    def test_unterminated_string_is_reported(self) -> None:
        with self.assertRaises(LexError):
            tokenize('emit "unfinished')

    def test_operator_glyph_run_uses_maximal_munch(self) -> None:
        tokens = tokenize("value ::= 1 :: map(double) +::")
        self.assertEqual(
            [token.value for token in tokens if token.value],
            ["value", "::=", "1", "::", "map", "(", "double", ")", "+::"],
        )

    def test_unknown_glyph_runs_fail_early(self) -> None:
        with self.assertRaisesRegex(LexError, "unregistered"):
            tokenize("value +++++")
        with self.assertRaisesRegex(LexError, "five characters"):
            tokenize("value ::::::")

    def test_2027_operator_prefixes_use_longest_match(self) -> None:
        source = """left :: right
:::
::#quote
::bus
..
...
..=
..<
?.
??
=>
|>>
|=>
-+
--
-
&&&
|||
<<<
>>>
::@
::*
::?
::!"""
        tokens = [
            token for token in tokenize(source)[:-1]
            if token.kind != "NEWLINE"
        ]
        self.assertEqual(
            [(token.kind, token.value) for token in tokens],
            [
                ("IDENT", "left"),
                ("::", "::"),
                ("IDENT", "right"),
                ("CATALOG_OPERATOR", ":::"),
                ("META_TAG", "::#quote"),
                ("DOMAIN_TAG", "::bus"),
                ("..", ".."),
                ("RESERVED_OPERATOR", "..."),
                ("..=", "..="),
                ("..<", "..<"),
                ("?.", "?."),
                ("??", "??"),
                ("RESERVED_OPERATOR", "=>"),
                ("RESERVED_OPERATOR", "|>>"),
                ("RESERVED_OPERATOR", "|=>"),
                ("RESERVED_OPERATOR", "-+"),
                ("RESERVED_OPERATOR", "--"),
                ("-", "-"),
                ("RESERVED_OPERATOR", "&&&"),
                ("RESERVED_OPERATOR", "|||"),
                ("RESERVED_OPERATOR", "<<<"),
                ("RESERVED_OPERATOR", ">>>"),
                ("RESERVED_OPERATOR", "::@"),
                ("RESERVED_OPERATOR", "::*"),
                ("RESERVED_OPERATOR", "::?"),
                ("RESERVED_OPERATOR", "::!"),
            ],
        )
        for token in tokens:
            self.assertEqual(source[token.start:token.end], token.value)

    def test_meta_prefix_requires_an_identifier(self) -> None:
        with self.assertRaisesRegex(LexError, "identifier after"):
            tokenize("::#")

    def test_domain_tags_do_not_shadow_compact_pipelines(self) -> None:
        tokens = tokenize("value::bus")[:-1]
        self.assertEqual(
            [(token.kind, token.value) for token in tokens],
            [("IDENT", "value"), ("::", "::"), ("IDENT", "bus")],
        )

    def test_meta_tags_are_recognized_inside_expressions(self) -> None:
        tokens = tokenize("value::#quote")[:-1]
        self.assertEqual(
            [(token.kind, token.value) for token in tokens],
            [("IDENT", "value"), ("META_TAG", "::#quote")],
        )

    def test_legacy_pipe_spelling_is_rejected_not_split(self) -> None:
        with self.assertRaisesRegex(LexError, r"\|>"):
            tokenize("value |> map(double)")


class ParserTests(unittest.TestCase):
    def test_reserved_2027_forms_fail_as_single_tokens(self) -> None:
        for spelling in (
            "...", "=>", "|>>", "|=>", "-+", "--", "&&&", "|||",
            "<<<", ">>>", "::@", "::*", "::?", "::!",
        ):
            with self.subTest(spelling=spelling):
                with self.assertRaisesRegex(ParseError, "reserved operator"):
                    parse(f"emit {spelling}")

        for spelling in ("::#quote", "::bus"):
            with self.subTest(spelling=spelling):
                with self.assertRaisesRegex(ParseError, "directive tag"):
                    parse(f"emit {spelling}")

        with self.assertRaisesRegex(ParseError, "catalogue operator is reserved"):
            parse("emit :::")

    def test_ranges_are_non_associative(self) -> None:
        with self.assertRaisesRegex(ParseError, "range operators are non-associative"):
            parse("emit 1..2..3")

    def test_mood_modifier_combinations_are_validated(self) -> None:
        tree = parse("ultra happy craft ready() { yield true }")
        declaration = tree.children[0]
        self.assertEqual(declaration.metadata["mood_modifiers"], ("ultra", "happy"))
        self.assertEqual(declaration.metadata["mood_profile"]["result_contract"], "truthy")
        with self.assertRaisesRegex(ParseError, "positive and negative"):
            parse("happy sad craft conflicted() { yield true }")
        with self.assertRaisesRegex(ParseError, "only one intensity"):
            parse("ultra hyper craft overloaded() { yield true }")

    def test_mood_words_remain_valid_identifiers(self) -> None:
        tree = parse("happy()")
        self.assertEqual(tree.children[0].children[0].value, "happy")

    def test_malformed_declaration_has_location(self) -> None:
        with self.assertRaisesRegex(ParseError, r"<memory>:1:"):
            parse("make x = 2")

    def test_attempt_requires_recover_or_finally(self) -> None:
        with self.assertRaisesRegex(ParseError, "needs a 'recover' or 'finally'"):
            parse('attempt { emit "body" }')

    def test_list_and_map_literals_parse_into_distinct_nodes(self) -> None:
        tree = parse(
            'make values := [1, 2, 3]\n'
            'make metadata := {"name": "Reaper", "version": 1}\n'
        )
        found: list[object] = []

        def visit(node: object) -> None:
            if getattr(node, "kind", None) in {"list", "map"}:
                found.append(node)
            for child in getattr(node, "children", None) or []:
                visit(child)

        visit(tree)
        self.assertEqual([node.kind for node in found], ["list", "map"])
        self.assertEqual(len(found[0].children or []), 3)
        self.assertEqual(len(found[1].children or []), 4)

    def test_nested_collection_literals_parse(self) -> None:
        parse(
            'make value := [1, {"inner": [2, 3]}, 4]\n'
        )


class OperatorRegistryTests(unittest.TestCase):
    def test_catalog_has_666_unique_round_trippable_ids(self) -> None:
        catalog = operator_catalog()
        self.assertEqual(len(catalog), OPERATOR_COUNT)
        self.assertEqual(len({item.glyph for item in catalog}), OPERATOR_COUNT)
        self.assertEqual([item.id for item in catalog], list(range(1, OPERATOR_COUNT + 1)))
        for operator_id in (1, 3, 48, 49, 120, 121, 240, 241, 360, 361, 480, 481, 580, 581, 666):
            self.assertEqual(operator_by_glyph(glyph_for_id(operator_id)).id, operator_id)
        self.assertEqual(glyph_for_id(49), ":::::")
        self.assertEqual(operator_by_glyph(":::::").status, "reserved")

    def test_catalog_has_exact_family_ranges(self) -> None:
        catalog = operator_catalog()
        self.assertEqual(sum(item.family == "memory" for item in catalog), 120)
        self.assertEqual(sum(item.family == "flow" for item in catalog), 120)
        self.assertEqual(sum(item.family == "binding" for item in catalog), 120)
        self.assertEqual(sum(item.family == "arithmetic" for item in catalog), 120)
        self.assertEqual(sum(item.family == "metric" for item in catalog), 100)
        self.assertEqual(sum(item.family == "system" for item in catalog), 86)


class RuntimeTests(unittest.TestCase):
    def test_mood_modifiers_work_in_treewalk_and_vm(self) -> None:
        source = """
        happy craft greeting() { yield "hello" }
        sad craft empty_result() { yield nothing }
        super craft boolean_result() { yield true }
        superhappy craft ready() { yield true }
        supersad craft blocked() { yield false }
        ultra joyful craft energetic() { yield "bright" }
        melancholic craft rainy() { yield "rain" }
        emit mood_of(greeting)["valence"]
        emit mood_of(energetic)["intensity"]
        emit mood_of(rainy)["descriptors"][0]
        emit mood_of(ready)["result_contract"]
        """
        expected = ["positive", "ultra", "melancholic", "true"]
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            Interpreter(output=output.append).run(source, engine=engine)
            self.assertEqual(output, expected, engine)

    def test_mood_result_contracts_are_enforced_in_both_engines(self) -> None:
        invalid_sources = (
            'happy craft not_happy() { yield "" }\nemit not_happy()',
            'sad craft not_sad() { yield true }\nemit not_sad()',
            'super craft not_boolean() { yield 1 }\nemit not_boolean()',
            'superhappy craft not_true() { yield false }\nemit not_true()',
            'supersad craft not_false() { yield true }\nemit not_false()',
        )
        for engine in ("treewalk", "vm"):
            for source in invalid_sources:
                with self.subTest(engine=engine, source=source):
                    with self.assertRaisesRegex(ReaperRuntimeError, "mood contract"):
                        Interpreter(output=lambda _line: None).run(source, engine=engine)

    def test_descriptors_do_not_change_return_values(self) -> None:
        source = 'melancholic craft text_value() { yield "still text" }\nemit text_value()'
        self.assertEqual(self.capture(source), ["still text"])

    def capture(self, source: str, max_steps: int = 100_000) -> list[str]:
        output: list[str] = []
        Interpreter(output=output.append, max_steps=max_steps).run(source)
        return output


    def test_russian_program_subset_executes(self) -> None:
        source = """
        функция удвоить(значение) {
            вернуть значение * 2
        }
        пусть значение := 5
        переменная итог := 0
        для элемент в range(1, 4) {
            изменить итог := итог + удвоить(элемент)
        }
        если итог == 12 {
            вывести "готово"
        } иначе {
            вывести "ошибка"
        }
        """
        output: list[str] = []
        Interpreter(output=output.append).run(source, "program.most")
        self.assertEqual(output, ["готово"])

    def test_hello_and_string_join(self) -> None:
        self.assertEqual(
            self.capture('make who := "world"\nemit "hello " ++ who'),
            ["hello world"],
        )

    def test_function_and_lexical_scope(self) -> None:
        source = """
        make factor := 3
        craft scale(value) {
            yield value * factor
        }
        emit scale(7)
        """
        self.assertEqual(self.capture(source), ["21"])

    def test_make_is_immutable(self) -> None:
        with self.assertRaisesRegex(ReaperRuntimeError, "cannot be changed"):
            self.capture("make x := 1\nchange x := 2")

    def test_vary_can_change(self) -> None:
        self.assertEqual(
            self.capture("vary x := 1\nchange x := x + 4\nemit x"),
            ["5"],
        )

    def test_condition_and_otherwise(self) -> None:
        source = """
        make n := 4
        when n > 5 {
            emit "large"
        } otherwise {
            emit "small"
        }
        """
        self.assertEqual(self.capture(source), ["small"])

    def test_attempt_recover_finally_match_both_engines(self) -> None:
        source = """
        attempt {
            emit 10 / 0
        } recover failure {
            emit contains(failure, "division by zero")
        } finally {
            emit "cleanup"
        }
        """
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            Interpreter(output=output.append).run(source, engine=engine)
            self.assertEqual(output, ["true", "cleanup"], engine)

    def test_attempt_success_skips_recover_and_runs_finally(self) -> None:
        source = """
        attempt {
            emit "body"
        } recover failure {
            emit "wrong"
        } finally {
            emit "done"
        }
        """
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            Interpreter(output=output.append).run(source, engine=engine)
            self.assertEqual(output, ["body", "done"], engine)

    def test_attempt_finally_runs_when_error_is_not_recovered(self) -> None:
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            interpreter = Interpreter(output=output.append)
            with self.assertRaisesRegex(ReaperRuntimeError, "division by zero"):
                interpreter.run(
                    'attempt { emit 1 / 0 } finally { emit "cleanup" }',
                    engine=engine,
                )
            self.assertEqual(output, ["cleanup"], engine)

    def test_attempt_cannot_recover_execution_budget_error(self) -> None:
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            interpreter = Interpreter(output=output.append, max_steps=25)
            source = """
            attempt {
                loop while true { emit "tick" }
            } recover failure {
                emit "caught"
            }
            """
            with self.assertRaises(ExecutionLimitError):
                interpreter.run(source, engine=engine)
            self.assertNotIn("caught", output, engine)

    def test_attempt_finally_runs_before_function_return_in_both_engines(self) -> None:
        source = """
        craft answer() {
            attempt {
                yield 42
            } recover failure {
                yield -1
            } finally {
                emit "closed"
            }
        }
        emit answer()
        """
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            Interpreter(output=output.append).run(source, engine=engine)
            self.assertEqual(output, ["closed", "42"], engine)

    def test_russian_attempt_recover_finally_aliases_execute(self) -> None:
        source = """
        попытка { бросить "сбой" }
        обработать ошибка { вывести contains(ошибка, "thrown: сбой") }
        наконец { вывести "закрыто" }
        """
        output: list[str] = []
        Interpreter(output=output.append).run(source, "errors.most")
        self.assertEqual(output, ["true", "закрыто"])

    def test_throw_is_recoverable_in_both_engines(self) -> None:
        source = """
        attempt { throw "manual failure" }
        recover failure { emit contains(failure, "thrown: manual failure") }
        """
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            Interpreter(output=output.append).run(source, engine=engine)
            self.assertEqual(output, ["true"], engine)

    def test_typed_recovery_accepts_as_binding_form_in_both_engines(self) -> None:
        source = """
        attempt {
            glitch("temporary upstream timeout")
        } recover glitch as failure {
            emit error_kind(failure)
            emit error_code(failure)
        } finally {
            emit "cleanup"
        }
        """
        expected = ["glitch", "RPR-G0100", "cleanup"]
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            Interpreter(output=output.append).run(source, engine=engine)
            self.assertEqual(output, expected, engine)

    def test_typed_recovery_rejects_unknown_failure_kinds(self) -> None:
        with self.assertRaisesRegex(ParseError, "unknown recover failure kind"):
            parse(
                'attempt { bug("x") } recover unknown_kind failure { emit "never" }'
            )

    def test_typed_recovery_matches_only_its_failure_kind_in_both_engines(self) -> None:
        source = """
        attempt {
            glitch("temporary upstream timeout")
        } recover bug bug_failure {
            emit "wrong-handler"
        } recover glitch failure {
            emit error_kind(failure)
            emit error_code(failure)
            emit error_retryable(failure)
            emit error_severity(failure)
            emit error_action(failure)
        } recover failure {
            emit "catch-all"
        } finally {
            emit "cleanup"
        }
        """
        expected = [
            "glitch",
            "RPR-G0100",
            "true",
            "warning",
            "retry-with-bounded-backoff",
            "cleanup",
        ]
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            Interpreter(output=output.append).run(source, engine=engine)
            self.assertEqual(output, expected, engine)

    def test_typed_failure_constructors_have_distinct_semantics(self) -> None:
        cases = {
            "error": ("RPR-R0100", "false", "inspect"),
            "bug": ("RPR-B0100", "false", "inspect-source"),
            "mistake": ("RPR-M0100", "false", "correct-input"),
            "fault": ("RPR-F0100", "true", "restore-resource-or-environment"),
            "flaw": ("RPR-L0100", "false", "review-invariant-or-design"),
            "defect": ("RPR-D0100", "false", "repair-component-contract"),
            "blunder": ("RPR-U0100", "false", "correct-call-sequence"),
            "screwup": ("RPR-S0100", "false", "correct-procedure"),
            "issue": ("RPR-I0100", "false", "triage-condition"),
        }
        for kind, (code, retryable, action) in cases.items():
            source = f'''
            attempt {{ {kind}("sample {kind}") }}
            recover {kind} failure {{
                emit error_kind(failure)
                emit error_code(failure)
                emit error_retryable(failure)
                emit error_action(failure)
            }}
            '''
            for engine in ("treewalk", "vm"):
                output: list[str] = []
                Interpreter(output=output.append).run(source, engine=engine)
                self.assertEqual(output, [kind, code, retryable, action], (kind, engine))

    def test_typed_failure_codes_and_severities_reach_diagnostic_catalog(self) -> None:
        expected = {
            "error": ("RPR-R0100", "error"),
            "bug": ("RPR-B0100", "error"),
            "glitch": ("RPR-G0100", "warning"),
            "mistake": ("RPR-M0100", "error"),
            "fault": ("RPR-F0100", "error"),
            "flaw": ("RPR-L0100", "error"),
            "defect": ("RPR-D0100", "error"),
            "blunder": ("RPR-U0100", "error"),
            "screwup": ("RPR-S0100", "error"),
            "issue": ("RPR-I0100", "warning"),
        }
        for kind, (code, severity) in expected.items():
            with self.assertRaises(ReaperRuntimeError) as raised:
                Interpreter().run(f'{kind}("diagnostic check")')
            diagnostic = diagnose_exception(raised.exception)
            self.assertEqual(diagnostic.code, code, kind)
            self.assertEqual(diagnostic.severity, severity, kind)

    def test_typed_recovery_does_not_swallow_other_failure_kinds(self) -> None:
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            with self.assertRaisesRegex(ReaperRuntimeError, "glitch: offline"):
                Interpreter(output=output.append).run(
                    'attempt { glitch("offline") } recover bug failure { emit "wrong" } '
                    'finally { emit "cleanup" }',
                    engine=engine,
                )
            self.assertEqual(output, ["cleanup"], engine)

    def test_typed_recovery_catch_all_must_be_last(self) -> None:
        with self.assertRaisesRegex(ParseError, "catch-all"):
            parse(
                'attempt { bug("x") } recover failure { emit "all" } '
                'recover bug specific { emit "bug" }'
            )

    def test_raise_and_fail_are_english_aliases_for_throw(self) -> None:
        for keyword in ("raise", "fail"):
            for engine in ("treewalk", "vm"):
                output: list[str] = []
                source = f'''
                attempt {{ {keyword} "manual failure" }}
                recover failure {{ emit error_kind(failure) }}
                '''
                Interpreter(output=output.append).run(source, engine=engine)
                self.assertEqual(output, ["error"], (keyword, engine))

    def test_throw_requires_a_value(self) -> None:
        with self.assertRaisesRegex(ParseError, "expected a value after 'throw'"):
            parse("throw")

    def test_fixed_width_declarations_match_treewalk_and_vm(self) -> None:
        source = """
        make count: i8 := 127
        emit count
        """
        self.assert_both_engines(source, ["127"])
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine), self.assertRaisesRegex(
                ReaperRuntimeError, "outside the i8 range"
            ):
                self.run_source("make count: i8 := 128", engine)

    def test_each_and_range(self) -> None:
        source = """
        vary total := 0
        each n in range(1, 5) {
            change total := total + n
        }
        emit total
        """
        self.assertEqual(self.capture(source), ["10"])

    def test_while_loop(self) -> None:
        source = """
        vary n := 0
        loop while n < 3 {
            change n := n + 1
        }
        emit n
        """
        self.assertEqual(self.capture(source), ["3"])

    def test_flow_map_keep_fold(self) -> None:
        source = """
        craft double(x) { yield x * 2 }
        craft large(x) { yield x >= 6 }
        craft add(a, b) { yield a + b }
        emit [1, 2, 3, 4] :: map(double) :: keep(large) :: fold(0, add)
        """
        self.assertEqual(self.capture(source), ["14"])

    def test_canonical_pipeline_operator_executes_across_lines(self) -> None:
        source = """
        craft double(value) { yield value * 2 }
        emit [1, 2, 3]
            :: map(double)
            :: sum()
        """
        self.assertEqual(self.capture(source), ["12"])

    def test_function_return_arrow_remains_supported(self) -> None:
        parse("craft identity(value) -> Number { yield value }")
    def test_old_flow_operator_is_rejected(self) -> None:
        with self.assertRaises(LexError):
            tokenize("emit [1, 2] |> size()")

    def test_pipeline_accepts_single_argument_call(self) -> None:
        self.assertEqual(self.capture("emit [1, 2, 3] :: size()"), ["3"])

    def test_strict_definition_and_semicolon_separator(self) -> None:
        self.assertEqual(self.capture("make value ::= 7; emit value"), ["7"])

    def test_prefix_increment_mutates_only_vary_bindings(self) -> None:
        self.assertEqual(self.capture("vary count ::= 4\nemit :++count\nemit count"), ["5", "5"])
        with self.assertRaisesRegex(ReaperRuntimeError, "cannot be changed"):
            self.capture("make fixed ::= 4\nemit :++fixed")

    def test_list_concatenation_is_bounded(self) -> None:
        self.assertEqual(self.capture("emit [1, 2] ++: [3]"), ["[1, 2, 3]"])
        interpreter = Interpreter(output=lambda _line: None, max_collection_items=2)
        with self.assertRaisesRegex(ReaperRuntimeError, "collection item limit"):
            interpreter.run("emit [1] ++: [2, 3]")

    def test_contract_equal_uses_strict_structural_equality(self) -> None:
        self.assertEqual(
            self.capture("emit [true] =:: [1]\nemit [1, 2] =:: [1, 2]"),
            ["false", "true"],
        )

    def test_old_flow_spelling_is_rejected(self) -> None:
        with self.assertRaises(LexError):
            tokenize("emit [1, 2] |> size()")

    def test_registered_reserved_operator_reports_its_id(self) -> None:
        with self.assertRaisesRegex(ParseError, "RPR_OP_011"):
            parse("1 ::: 2")

    def test_indexing(self) -> None:
        self.assertEqual(self.capture("make xs := [10, 20]\nemit xs[1]"), ["20"])

    def test_nested_bracket_closers_are_not_catalogue_operators(self) -> None:
        self.assertEqual(self.capture('emit [["value"]][0][0]'), ["value"])

    def test_division_by_zero_has_location(self) -> None:
        with self.assertRaisesRegex(ReaperRuntimeError, "division by zero"):
            self.capture("emit 4 / 0")

    def test_euclidean_division_for_all_sign_combinations(self) -> None:
        self.assertEqual(
            self.capture(
                "emit divmod_euclidean(-7, 3)\n"
                "emit divmod_euclidean(7, -3)\n"
                "emit divmod_euclidean(-7, -3)"
            ),
            ["[-3, 2]", "[-2, 1]", "[3, 2]"],
        )

    def test_division_helpers_and_exactness(self) -> None:
        self.assertEqual(
            self.capture(
                "emit quotient(-17, 5)\n"
                "emit remainder(-17, 5)\n"
                "emit is_divisible(42, 7)\n"
                "emit is_divisible(43, 7)"
            ),
            ["-4", "3", "true", "false"],
        )

    def test_division_helpers_reject_zero_and_non_integer_inputs(self) -> None:
        with self.assertRaisesRegex(ReaperRuntimeError, "division by zero"):
            self.capture("emit remainder(5, 0)")
        with self.assertRaisesRegex(ReaperRuntimeError, "whole number"):
            self.capture("emit quotient(5.5, 2)")
        with self.assertRaisesRegex(ReaperRuntimeError, "whole number"):
            self.capture("emit quotient(true, 2)")

    def test_balanced_partition_and_text_split(self) -> None:
        self.assertEqual(
            self.capture(
                "emit partition([1, 2, 3, 4, 5, 6, 7], 3)\n"
                'emit split("abcdef", 4)'
            ),
            ["[[1, 2, 3], [4, 5], [6, 7]]", '["ab", "cd", "ef", ""]'],
        )

    def test_equal_and_proportional_distribution(self) -> None:
        self.assertEqual(
            self.capture(
                "emit distribute(10, 3)\n"
                "emit distribute(-7, 3)\n"
                "emit proportional_split(10, [1, 2, 3])"
            ),
            ["[4, 3, 3]", "[-2, -2, -3]", "[2, 3, 5]"],
        )

    def test_distribution_limits_and_invalid_weights(self) -> None:
        interpreter = Interpreter(output=lambda _line: None, max_collection_items=2)
        with self.assertRaisesRegex(ReaperRuntimeError, "collection item limit"):
            interpreter.run("emit partition([1, 2], 3)")
        with self.assertRaisesRegex(ReaperRuntimeError, "positive"):
            self.capture("emit distribute(10, 0)")
        with self.assertRaisesRegex(ReaperRuntimeError, "positive"):
            self.capture("emit proportional_split(10, [0, 0])")
        with self.assertRaisesRegex(ReaperRuntimeError, "non-negative"):
            self.capture("emit proportional_split(10, [1, -1])")

    def test_zero_to_negative_power_is_a_language_error(self) -> None:
        with self.assertRaisesRegex(ReaperRuntimeError, "numeric operation failed"):
            self.capture("emit 0 ** -1")

    def test_complex_power_result_is_rejected(self) -> None:
        with self.assertRaisesRegex(ReaperRuntimeError, "real numbers"):
            self.capture("emit (-1) ** 0.5")

    def test_execution_budget_stops_infinite_loop(self) -> None:
        with self.assertRaises(ExecutionLimitError):
            self.capture("loop while true {\n    emit 1\n}", max_steps=20)

    def test_strict_text_concatenation(self) -> None:
        with self.assertRaisesRegex(ReaperRuntimeError, "joins text"):
            self.capture('emit "count=" ++ 5')

    def test_collection_limit_rejects_large_list_literal(self) -> None:
        interpreter = Interpreter(output=lambda _line: None, max_collection_items=2)
        with self.assertRaisesRegex(ReaperRuntimeError, "collection item limit"):
            interpreter.run("emit [1, 2, 3]")

    def test_collection_limit_rejects_large_range_before_iteration(self) -> None:
        interpreter = Interpreter(output=lambda _line: None, max_collection_items=2)
        with self.assertRaisesRegex(ReaperRuntimeError, "collection item limit"):
            interpreter.run("each n in range(0, 3) {\n    emit n\n}")

    def test_push_cannot_exceed_collection_limit(self) -> None:
        interpreter = Interpreter(output=lambda _line: None, max_collection_items=2)
        with self.assertRaisesRegex(ReaperRuntimeError, "collection item limit"):
            interpreter.run("emit [1, 2] :: push(3)")

    def test_text_concatenation_limit(self) -> None:
        interpreter = Interpreter(output=lambda _line: None, max_text_length=4)
        with self.assertRaisesRegex(ReaperRuntimeError, "text length limit"):
            interpreter.run('emit "abc" ++ "de"')

    def test_resource_limits_must_be_positive(self) -> None:
        with self.assertRaisesRegex(ValueError, "must be positive"):
            Interpreter(max_collection_items=0)
        with self.assertRaisesRegex(ValueError, "must be positive"):
            Interpreter(max_text_length=0)

    def test_assert_builtin(self) -> None:
        self.assertEqual(
            self.capture('assert(2 + 2 == 4)\nemit "ok"'),
            ["ok"],
        )

    def test_yield_outside_function_is_a_language_error(self) -> None:
        with self.assertRaisesRegex(ReaperRuntimeError, "inside a craft"):
            self.capture("yield 1")

    def test_recursive_functions(self) -> None:
        source = """
        craft factorial(n) {
            when n <= 1 {
                yield 1
            }
            yield n * factorial(n - 1)
        }
        emit factorial(6)
        """
        self.assertEqual(self.capture(source), ["720"])

    def test_recursive_call_depth_is_bounded(self) -> None:
        interpreter = Interpreter(
            output=lambda _line: None,
            max_steps=10_000,
            max_call_depth=12,
        )
        with self.assertRaisesRegex(ReaperRuntimeError, "call-depth limit"):
            interpreter.run(
                "craft descend(n) { yield descend(n + 1) }\nemit descend(0)"
            )

    def test_nested_list_equality_is_strict(self) -> None:
        self.assertEqual(
            self.capture("emit [true] == [1]\nemit [1, 2] == [1, 2]"),
            ["false", "true"],
        )

    def test_when_without_otherwise_can_be_followed_by_statement(self) -> None:
        source = 'when false {\n    emit "wrong"\n}\nemit "right"'
        self.assertEqual(self.capture(source), ["right"])


    def test_russian_keyword_aliases_preserve_source_spelling(self) -> None:
        tokens = tokenize("пусть счётчик := 1\nфункция удвоить(значение) {\n вернуть значение * 2\n}\nвывести удвоить(счётчик)", "sample.most")
        pairs = {(token.value, token.kind) for token in tokens}
        self.assertIn(("пусть", "MAKE"), pairs)
        self.assertIn(("функция", "CRAFT"), pairs)
        self.assertIn(("вернуть", "YIELD"), pairs)
        self.assertIn(("вывести", "EMIT"), pairs)
        self.assertIn(("счётчик", "IDENT"), pairs)
        self.assertIn(("значение", "IDENT"), pairs)

    def test_russian_surface_executes_with_existing_semantics(self) -> None:
        source = """
        пусть основа := 21
        функция удвоить(значение) {
            вернуть значение * 2
        }
        если истина и не ложь {
            вывести удвоить(основа)
        } иначе {
            вывести 0
        }
        """
        output: list[str] = []
        Interpreter(output=output.append).run(source, "surface.most")
        self.assertEqual(output, ["42"])

    def test_russian_iteration_and_mutation_aliases(self) -> None:
        source = """
        переменная сумма := 0
        для значение среди [1, 2, 3, 4] {
            изменить сумма := сумма + значение
        }
        цикл пока сумма < 11 {
            изменить сумма := сумма + 1
        }
        вывести сумма
        """
        output: list[str] = []
        Interpreter(output=output.append).run(source, "iteration.most")
        self.assertEqual(output, ["11"])



    def test_match_patterns_and_guards_work_in_both_engines(self) -> None:
        source = """
        make enabled := true
        match enabled {
            case true if false { emit "wrong-guard" }
            case true { emit "selected" }
            case false { emit "other" }
        }
        """
        checked = check_source(source, "match.rpr")
        self.assertTrue(checked.ok, [item.message for item in checked.diagnostics])
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            Interpreter(output=output.append).run(source, engine=engine)
            self.assertEqual(output, ["selected"], engine)



    def test_russian_match_aliases_execute_in_both_engines(self) -> None:
        source = """
        пусть enabled := истина
        выбор enabled {
            случай истина при_условии enabled { вывести "selected" }
            случай ложь { вывести "other" }
        }
        """
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            Interpreter(output=output.append).run(source, "match.most", engine=engine)
            self.assertEqual(output, ["selected"], engine)



    def test_typed_recovery_program_passes_static_analysis(self) -> None:
        source = """
        attempt {
            glitch("temporary upstream timeout")
        } recover bug bug_failure {
            emit error_kind(bug_failure)
        } recover glitch failure {
            emit error_code(failure)
        } recover failure {
            emit "fallback"
        } finally {
            emit "cleanup"
        }
        """
        checked = check_source(source, "recover.rpr")
        self.assertTrue(checked.ok, [item.message for item in checked.diagnostics])



    def test_arrow_pipeline_alias_executes_across_lines(self) -> None:
        source = """
        craft double(value) { yield value * 2 }
        emit [1, 2, 3]
            -> map(double)
            -> sum()
        """
        self.assertEqual(self.capture(source), ["12"])


if __name__ == "__main__":
    unittest.main()
