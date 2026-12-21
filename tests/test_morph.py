from __future__ import annotations

import unittest

from reaper.errors import ParseError
from reaper.parser import parse
from reaper.runtime import Interpreter
from reaper.typecheck import check_source

SOURCE = """
morph Lucifer {
    noun := "Lucifer"
    adjective(subject: Text) -> Bool {
        yield subject == "luciferian"
    }
    verb(agent: Text, target: Text) -> Text {
        yield agent ++ " transforms " ++ target
    }
}
"""

class MorphRoleTests(unittest.TestCase):
    def test_parser_builds_morph_and_role_nodes(self) -> None:
        tree = parse(SOURCE)
        concept = tree.children[0]
        self.assertEqual(concept.kind, "morph")
        self.assertEqual(concept.value, "Lucifer")
        self.assertEqual([role.value for role in concept.children], ["noun", "adjective", "verb"])

    def test_treewalk_resolves_value_predicate_and_action_roles(self) -> None:
        output: list[str] = []
        source = SOURCE + """
make archetype := Lucifer::noun
make matches := Lucifer::adjective("luciferian")
make transformed := Lucifer::verb("I", "everyone")
emit archetype
when matches {
    emit "matched"
} otherwise {
    emit "missed"
}
emit transformed
"""
        Interpreter(output=output.append).run(source)
        self.assertEqual(output, ["Lucifer", "matched", "I transforms everyone"])

    def test_callable_role_can_be_selected_and_stored(self) -> None:
        output: list[str] = []
        Interpreter(output=output.append).run(SOURCE + """
make transform := Lucifer::verb
emit transform("Reaper", "the concept")
""")
        self.assertEqual(output, ["Reaper transforms the concept"])

    def test_static_checker_validates_roles_and_signatures(self) -> None:
        valid = check_source(SOURCE + """
make text := Lucifer::noun
make adjective := Lucifer::adjective("luciferian")
make action := Lucifer::verb("I", "everyone")
""")
        self.assertTrue(valid.ok, valid.as_dict())
        wrong_arity = check_source(SOURCE + """
make action := Lucifer::verb("I")
""")
        self.assertFalse(wrong_arity.ok)
        self.assertIn("RPR-M003", [item.code for item in wrong_arity.diagnostics])
        wrong_type = check_source(SOURCE + """
make action := Lucifer::verb(42, "everyone")
""")
        self.assertFalse(wrong_type.ok)
        self.assertIn("RPR-M004", [item.code for item in wrong_type.diagnostics])

    def test_static_checker_rejects_an_undeclared_role(self) -> None:
        result = check_source(SOURCE + """
make missing := Lucifer::adverb("quietly")
""")
        self.assertFalse(result.ok)
        self.assertIn("RPR-M001", [item.code for item in result.diagnostics])

    def test_duplicate_roles_are_rejected(self) -> None:
        with self.assertRaises(ParseError) as captured:
            parse("""
morph Repeated {
    noun := "first"
    noun := "second"
}
""")
        self.assertEqual(captured.exception.code, "RPR-M002")

    def test_unknown_role_has_stable_parser_code(self) -> None:
        with self.assertRaises(ParseError) as captured:
            parse("morph Broken { adjective := 1 unknown := 2 }")
        self.assertEqual(captured.exception.code, "RPR-M001")

    def test_nested_morph_is_rejected(self) -> None:
        with self.assertRaises(ParseError):
            parse("when true {\n morph Inner { noun := 1 }\n}")

    def test_existing_pipeline_operator_is_unchanged(self) -> None:
        output: list[str] = []
        source = """
craft double(value: Int) -> Int {
    yield value * 2
}
make result := [1, 2] :: map(double)
emit result[1]
"""
        Interpreter(output=output.append).run(source)
        self.assertEqual(output, ["4"])

    def test_localized_morph_keyword_uses_the_same_ast(self) -> None:
        source = "морф Concept {\n noun := \"concept\"\n}"
        for profile in ("most-ru", "most-uk", "ka"):
            tree = parse(source, syntax=profile)
            self.assertEqual(tree.children[0].kind, "morph")

if __name__ == "__main__":
    unittest.main()
