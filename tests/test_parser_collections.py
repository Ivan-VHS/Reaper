from __future__ import annotations

import unittest

from reaper.parser import parse
from reaper.runtime import Interpreter


class CollectionParserTests(unittest.TestCase):
    def test_list_literal_preserves_all_expression_items(self) -> None:
        tree = parse('emit [1, 2 + 3, "four"]')
        expression = tree.children[0].children[0]
        self.assertEqual(expression.kind, "list")
        self.assertEqual(len(expression.children or []), 3)
        self.assertEqual(expression.children[1].kind, "binary")

    def test_map_literal_preserves_key_value_pairs(self) -> None:
        tree = parse('emit {"one": 1, "two": 2}')
        expression = tree.children[0].children[0]
        self.assertEqual(expression.kind, "map")
        self.assertEqual(len(expression.children or []), 4)

    def test_runtime_evaluates_lists_in_treewalk_and_vm(self) -> None:
        source = 'make values := [1, 2, 3]\nemit values[1]'
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            result = Interpreter(output=output.append)
            result.run(source, engine=engine)
            self.assertEqual(output, ["2"])

    def test_runtime_evaluates_maps_in_treewalk_and_vm(self) -> None:
        source = 'make values := {"one": 1, "two": 2}\nemit values["two"]'
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            result = Interpreter(output=output.append)
            result.run(source, engine=engine)
            self.assertEqual(output, ["2"])

    def test_system_functions_are_installed_before_the_builtin_registry(self) -> None:
        interpreter = Interpreter(output=lambda _value: None)
        self.assertTrue(hasattr(interpreter, "system_functions"))
        self.assertTrue(callable(interpreter.system_functions.contract_graph_check))


if __name__ == "__main__":
    unittest.main()
