from __future__ import annotations

import unittest

from reaper.compiler import compile_source
from reaper.language_service import BUILTINS
from reaper.parser import parse
from reaper.runtime import Interpreter
from reaper.typecheck import TypeChecker


class UnifiedMapContractTests(unittest.TestCase):
    def test_dispatcher_composes_structural_operations_in_treewalk_and_vm(self):
        source = (
            'make report := map_contract("inspect", {"id": 1, "name": "Ada"}, "map")\n'
            'make probe := map_contract("probe", {"id": 1}, ["id", "missing"])\n'
            'make adapted := map_contract("adapt", {"id": 1}, {"name": "Ada"})\n'
            'make present := map_contract("has", {"id": nothing}, "id")\n'
            'make supported := map_contract("supports", "map", "structural")\n'
            'make capabilities := map_contract("capabilities", "map")'
        )
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                interpreter = Interpreter(output=lambda _line: None)
                interpreter.run(source, engine=engine)
                self.assertEqual(interpreter.globals.get("report")["size"], 2)
                self.assertEqual(interpreter.globals.get("probe"), {
                    "ok": False, "kind": "map", "missing": ["missing"]
                })
                self.assertEqual(interpreter.globals.get("adapted"), {
                    "id": 1, "name": "Ada"
                })
                self.assertTrue(interpreter.globals.get("present"))
                self.assertTrue(interpreter.globals.get("supported"))
                self.assertIn("structural", interpreter.globals.get("capabilities"))

    def test_require_and_inspect_fail_closed_on_invalid_contracts(self):
        interpreter = Interpreter(output=lambda _line: None)
        with self.assertRaisesRegex(Exception, "missing required"):
            interpreter.run('map_contract("require", {"id": 1}, ["id", "name"])')
        with self.assertRaisesRegex(Exception, "unknown map_contract action"):
            interpreter.run('map_contract("execute", {}, [])')

    def test_typechecker_compiler_and_completion_know_the_unified_builtin(self):
        source = 'make shape := map_contract("inspect", {"id": 1}, "map")'
        checked = TypeChecker().check(parse(source))
        self.assertTrue(checked.ok, checked.as_dict())
        unit = compile_source(source, strict=True)
        self.assertEqual(unit.diagnostics, ())
        self.assertIn("map_contract", BUILTINS)

    def test_argument_count_is_checked(self):
        result = TypeChecker().check(parse('make value := map_contract("inspect")'))
        self.assertFalse(result.ok)


if __name__ == "__main__":
    unittest.main()
