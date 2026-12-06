from __future__ import annotations

import unittest

from reaper.ide_support import highlight_spans


class MoraReaperSyntaxTests(unittest.TestCase):
    def _roles(self, source: str) -> dict[str, list[str]]:
        result: dict[str, list[str]] = {}
        for span in highlight_spans(source, filename="sample.rpr"):
            result.setdefault(span.role or span.kind, []).append(source[span.start:span.end])
        return result

    def test_declarations_control_imports_literals_and_builtins_have_distinct_roles(self) -> None:
        source = 'craft double(value) {\n  make count := 42\n  when true { emit text("ready") }\n  import "stdlib" as core\n}\nreg total := 0\nscenario add(a) { continue }'
        roles = self._roles(source)
        self.assertIn("craft", roles["declaration"])
        self.assertIn("make", roles["declaration"])
        self.assertIn("reg", roles["declaration"])
        self.assertIn("scenario", roles["declaration"])
        self.assertIn("continue", roles["control"])
        self.assertIn("when", roles["control"])
        self.assertIn("emit", roles["control"])
        self.assertIn("import", roles["import"])
        self.assertIn("true", roles["constant"])
        self.assertIn("42", roles["number"])
        self.assertIn("double", roles["function"])
        self.assertIn("value", roles["parameter"])
        typed_roles = self._roles("craft parse_count(raw: Text) -> Result<Option<u64>, ParseError> { yield nothing }")
        self.assertIn("Text", typed_roles["type"])
        self.assertIn("Result", typed_roles["type"])
        self.assertIn("Option", typed_roles["type"])
        self.assertIn("u64", typed_roles["type"])
        self.assertIn("ParseError", typed_roles["type"])
        self.assertIn("text", roles["builtin"])
        self.assertIn('"ready"', roles["string"])
        self.assertIn('"stdlib"', roles["string"])

    def test_operators_pipeline_comments_and_reserved_words_are_separated(self) -> None:
        source = 'make output := values :: map(text)\n# note\nmodule future'
        roles = self._roles(source)
        self.assertIn(":=", roles["operator"])
        self.assertIn("::", roles["pipeline"])
        self.assertIn("# note", roles["comment"])
        self.assertIn("module", roles["reserved"])
        self.assertIn("drop", roles["reserved"])
        self.assertNotIn("drop", roles["builtin"])
        self.assertNotIn("module", roles["declaration"])

    def test_localized_keywords_use_the_same_semantic_roles(self) -> None:
        roles = self._roles('пусть значение := 7\nесли истина { вывести значение }')
        self.assertIn("пусть", roles["declaration"])
        self.assertIn("если", roles["control"])
        self.assertIn("вывести", roles["control"])
        self.assertIn("истина", roles["constant"])

    def test_string_escapes_are_separate_and_unknown_escapes_are_marked_invalid(self) -> None:
        source = r'emit "line\nnext\q"'
        roles = self._roles(source)
        self.assertIn(r"\n", roles["escape"])
        self.assertIn(r"\q", roles["invalid"])
        flattened = [
            (span.start, span.end)
            for span in highlight_spans(source, filename="sample.rpr")
        ]
        self.assertEqual(flattened, sorted(flattened))
        for left, right in zip(flattened, flattened[1:]):
            self.assertLessEqual(left[1], right[0])

    def test_generic_memory_highlighter_retains_legacy_contract(self) -> None:
        source = 'make count := 42\nemit "ok" // yield 12'
        spans = highlight_spans(source)
        values = {(item.kind, source[item.start:item.end]) for item in spans}
        self.assertIn(("keyword", "make"), values)
        self.assertIn(("string", '"ok"'), values)
        self.assertIn(("number", "42"), values)
        self.assertIn(("comment", "// yield 12"), values)


if __name__ == "__main__":
    unittest.main()
