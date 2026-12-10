from __future__ import annotations

import unittest

from reaper.errors import ReaperRuntimeError
from reaper.ir import lower, verify
from reaper.parser import parse
from reaper.runtime import Interpreter, FixedInteger
from reaper.typecheck import check_source


class TypedBindingTests(unittest.TestCase):
    def run_both_engines(self, source: str) -> dict[str, list[str]]:
        observed: dict[str, list[str]] = {}
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            result = Interpreter(output=output.append).run(source, engine=engine)
            self.assertIsNone(result)
            observed[engine] = output
        self.assertEqual(observed["treewalk"], observed["vm"])
        return observed

    def test_lexer_parser_ast_and_ir_preserve_fixed_width_annotations(self) -> None:
        source = "make octet: u8 := 255\n"
        tree = parse(source, "typed-binding.rpr")
        declaration = tree.children[0]
        self.assertEqual(declaration.kind, "declare")
        self.assertEqual(declaration.value, ("octet", False, "u8"))

        module = lower(tree, "typed-binding.rpr")
        verify(module)
        define = next(item for item in module.code if item.op == "DEFINE")
        self.assertEqual(define.argument, ("octet", False, "u8"))
        import json

        serialized = json.loads(module.to_json())
        self.assertEqual(serialized["code"][1]["argument"], ["octet", False, "u8"])

    def test_fixed_width_values_execute_identically_in_treewalk_and_vm(self) -> None:
        source = """
        make minimum: i8 := -128
        vary counter: u8 := 1
        change counter := 255
        make base: i16 := 32000
        make next_value: i16 := base + 1
        emit minimum
        emit counter
        emit next_value
        """
        result = check_source(source, "typed-bindings.rpr")
        self.assertTrue(result.ok, result.as_dict())
        observed = self.run_both_engines(source)
        self.assertEqual(observed["treewalk"], ["-128", "255", "32001"])

    def test_annotated_binding_rejects_literal_outside_declared_range(self) -> None:
        source = "make too_large: u8 := 256\n"
        result = check_source(source, "typed-range.rpr")
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0011", [item.code for item in result.diagnostics])
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                with self.assertRaisesRegex(ReaperRuntimeError, "u8 range"):
                    Interpreter(output=lambda _line: None).run(source, engine=engine)

    def test_mutation_rejects_a_different_fixed_width_type(self) -> None:
        source = """
        vary signed_value: i8 := 7
        make unsigned_value: u8 := 7
        change signed_value := unsigned_value
        """
        result = check_source(source, "typed-assignment.rpr")
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0001", [item.code for item in result.diagnostics])
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                with self.assertRaisesRegex(ReaperRuntimeError, "expected i8, got u8"):
                    Interpreter(output=lambda _line: None).run(source, engine=engine)

    def test_all_supported_fixed_width_boundaries_execute_in_both_engines(self) -> None:
        cases = (
            ("i8", -(1 << 7)),
            ("u8", (1 << 8) - 1),
            ("i16", -(1 << 15)),
            ("u16", (1 << 16) - 1),
            ("i32", -(1 << 31)),
            ("u32", (1 << 32) - 1),
            ("i64", -(1 << 63)),
            ("u64", (1 << 64) - 1),
        )
        for type_name, value in cases:
            with self.subTest(type_name=type_name):
                source = f"make boundary: {type_name} := {value}\\nemit boundary\\n"
                observed = self.run_both_engines(source)
                self.assertEqual(observed["treewalk"], [str(value)])

    def test_fixed_width_arithmetic_checks_overflow_in_both_engines(self) -> None:
        source = """
        vary counter: u8 := 255
        change counter := counter + 1
        """
        result = check_source(source, "typed-overflow.rpr")
        self.assertTrue(result.ok, result.as_dict())
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                with self.assertRaisesRegex(ReaperRuntimeError, "overflows u8"):
                    Interpreter(output=lambda _line: None).run(source, engine=engine)

    def test_portable_compiler_frontend_preserves_typed_declaration_in_ir(self) -> None:
        from reaper.compiler import compile_source

        unit = compile_source(
            "make base: i16 := 32000\nmake sample: i16 := base + 1\n",
            "portable-typed.rpr",
            strict=True,
        )
        declaration = unit.root.children[1]
        self.assertEqual(declaration.opcode, "declare")
        self.assertEqual(declaration.value, ["sample", False, "i16"])
        self.assertEqual(declaration.type_name, "i16")

    def test_fixed_integer_values_retain_their_runtime_type(self) -> None:
        output: list[str] = []
        interpreter = Interpreter(output=output.append)
        interpreter.run("make sample: i16 := 123\n")
        value = interpreter.globals.get("sample")
        self.assertIsInstance(value, FixedInteger)
        self.assertEqual(value.type_name, "i16")
        self.assertEqual(int(value), 123)

    def test_nested_generic_function_signatures_still_parse(self) -> None:
        source = """
        craft identity<T>(value: T) -> T {
            yield value
        }
        craft wrap(value: Result<List<i16>, Text>) -> Option<i16> {
            yield none()
        }
        craft borrow(value: &mut Item) -> &mut Item {
            yield value
        }
        emit identity(42)
        """
        tree = parse(source, "generic-signatures.rpr")
        self.assertEqual(tree.children[0].metadata["parameter_types"], ("T",))
        self.assertEqual(tree.children[1].metadata["parameter_types"], ("Result<List<i16>, Text>",))
        self.assertEqual(tree.children[1].metadata["return_type"], "Option<i16>")
        self.assertEqual(tree.children[2].metadata["parameter_types"], ("&mut Item",))
        self.assertEqual(tree.children[2].metadata["return_type"], "&mut Item")
        self.assertTrue(check_source(source, "generic-signatures.rpr").ok)


if __name__ == "__main__":
    unittest.main()
