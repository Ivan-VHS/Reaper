from __future__ import annotations

import json
from pathlib import Path
import tempfile
import unittest

from reaper.platform_v2 import (
    RuntimePolicy,
    RuntimePolicyError,
    RuntimeSession,
    TypeSystem,
    Workspace,
    compile_source,
    parse_type,
)
from reaper.platform_v2.effects import analyze_effects
from reaper.parser import parse


class TypeModelV2Tests(unittest.TestCase):
    def test_nested_generic_and_reference_types_parse(self) -> None:
        value = parse_type("&mut Map<Text, List<i32>>")
        self.assertEqual(str(value), "&mut Map<Text, List<i32>>")
        self.assertTrue(value.reference)
        self.assertTrue(value.mutable)

    def test_assignability_and_trait_rules(self) -> None:
        system = TypeSystem()
        self.assertTrue(system.assignable("List<Any>", "List<Int>"))
        self.assertTrue(system.assignable("Number", "i32"))
        self.assertTrue(system.assignable("Float", "Int"))
        self.assertTrue(system.supports("i64", "Numeric"))
        self.assertFalse(system.supports("Text", "Numeric"))
        self.assertEqual(str(system.unify("Nothing", "Text")), "Option<Text>")

    def test_generic_arity_and_unknown_types_are_reported(self) -> None:
        system = TypeSystem()
        self.assertTrue(system.validate("Map<Text>"))
        self.assertTrue(system.validate("ImaginaryType"))


class LanguageCoreV2Tests(unittest.TestCase):
    def test_typed_declarations_are_preserved_and_checked(self) -> None:
        source = """
make count: i32 := 7
vary ratio: Float := 1.5
change ratio := 2
make names: List<Text> := ["north", "west"]
emit count
"""
        result = compile_source(source, "typed.rpr", allowed_effects={"io", "alloc", "panic"})
        self.assertTrue(result.ok, result.diagnostics)
        declarations = {
            item["name"]: item for item in result.typed_ast["bindings"]
        }
        self.assertEqual(declarations["count"]["type"], "i32")
        self.assertEqual(declarations["names"]["type"], "List<Text>")
        self.assertEqual(result.typed_ast["schema"], "reaper.typed-ast.v2")

    def test_incompatible_explicit_annotation_is_rejected(self) -> None:
        result = compile_source("make count: Text := 42", "bad-annotation.rpr")
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0012", {item["code"] for item in result.diagnostics})

    def test_function_type_parameters_and_effect_clause(self) -> None:
        source = """
craft identity<T>(value: T) -> T effects() {
    yield value
}
make answer: Int := identity(42)
emit answer
"""
        result = compile_source(source, "generic.rpr", allowed_effects={"io", "alloc", "panic"})
        self.assertTrue(result.ok, result.diagnostics)
        self.assertEqual(result.effects.function_effects["identity"], frozenset())

    def test_transitive_effects_flow_through_function_calls(self) -> None:
        source = """
craft leaf() effects(io) {
    emit "leaf"
}
craft root() effects(io) {
    leaf()
}
root()
"""
        result = compile_source(source, "effects.rpr", allowed_effects={"io", "alloc", "panic"})
        self.assertTrue(result.ok, result.diagnostics)
        self.assertEqual(result.effects.function_effects["root"], frozenset({"io"}))
        self.assertEqual(result.effects.call_graph["root"], ("leaf",))

    def test_declared_effects_are_upper_bounds(self) -> None:
        source = """
craft writer() effects() {
    emit "not declared"
}
writer()
"""
        result = compile_source(source, "effect-error.rpr")
        self.assertFalse(result.ok)
        self.assertIn("RPR-EFF0003", {item["code"] for item in result.diagnostics})

    def test_unknown_type_annotation_is_rejected(self) -> None:
        result = compile_source("make item: Imaginary := 1", "unknown-type.rpr")
        self.assertFalse(result.ok)
        self.assertIn("RPR-V2-0010", {item["code"] for item in result.diagnostics})

    def test_runtime_executes_after_compile_and_captures_output(self) -> None:
        result = RuntimeSession().execute("emit 42", "run.rpr")
        self.assertEqual(result.output, ("42",))
        self.assertTrue(result.compilation.ok)

    def test_runtime_denies_ungranted_network_effect(self) -> None:
        with self.assertRaises(RuntimePolicyError):
            RuntimeSession(RuntimePolicy()).execute(
                'make links := maza_links()', "network.rpr"
            )

    def test_typed_ast_has_unique_ids_and_utf8_byte_spans(self) -> None:
        result = compile_source('make title: Text := "Київ"\nemit title', "unicode.rpr")
        self.assertTrue(result.ok, result.diagnostics)
        document = result.typed_ast
        root = document["root"]
        self.assertEqual(root["span"], [0, len('make title: Text := "Київ"\nemit title'.encode("utf-8"))])
        ids: list[str] = []

        def visit(node):
            ids.append(node["id"])
            for child in node["children"]:
                visit(child)

        visit(root)
        self.assertEqual(len(ids), len(set(ids)))


class WorkspaceV2Tests(unittest.TestCase):
    def test_workspace_manifest_check_and_run(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "reaper.project.json").write_text(json.dumps({
                "schema": "reaper.project.v2",
                "name": "unit",
                "entry": "main.rpr",
                "engine": "treewalk",
                "allowed_effects": ["io", "alloc", "panic"],
                "limits": {"max_steps": 1000},
            }), encoding="utf-8")
            (root / "main.rpr").write_text("emit 9", encoding="utf-8")
            workspace = Workspace.open(root)
            self.assertTrue(workspace.check().ok)
            self.assertEqual(workspace.run().output, ("9",))

    def test_workspace_rejects_entry_path_escape(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "reaper.project.json").write_text(json.dumps({
                "schema": "reaper.project.v2",
                "entry": "../outside.rpr",
            }), encoding="utf-8")
            with self.assertRaises(ValueError):
                Workspace.open(root)

    def test_workspace_rejects_unknown_manifest_fields(self) -> None:
        with self.assertRaises(ValueError):
            from reaper.platform_v2.environment import WorkspaceConfig
            WorkspaceConfig.from_mapping({"schema": "reaper.project.v2", "typo": True})


if __name__ == "__main__":
    unittest.main()
