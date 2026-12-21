from __future__ import annotations

import unittest

from reaper import (
    FunctionalitetError,
    FunctionalitetRegistry,
    FunctionalitetSpec,
    Interpreter,
    ReaperRuntimeError,
    build_functionalitet,
    functionalitet_kinds,
)
from reaper.typecheck import check_source


class FunctionalitetDescriptorTests(unittest.TestCase):
    def test_all_twenty_categories_are_registered(self) -> None:
        kinds = functionalitet_kinds()
        self.assertEqual(len(kinds), 20)
        self.assertEqual(len({item["id"] for item in kinds}), 20)
        self.assertEqual(
            FunctionalitetSpec.from_mapping({
                "name": "reaper.syntax.sql",
                "kind": "Настройщик функционалитета",
            }).kind,
            "syntax_extension",
        )
        self.assertEqual(
            FunctionalitetSpec.from_mapping({
                "name": "reaper.sql",
                "kind": "Синтаксическое расширение",
            }).kind,
            "syntax_extension",
        )

    def test_descriptor_normalization_and_caller_isolation(self) -> None:
        parameters = {"dialect": "ansi", "limits": {"depth": 64}}
        descriptor = build_functionalitet({
            "name": "reaper.sql",
            "kind": "language_extension",
            "version": "1.2.3",
            "provides": ["syntax.sql", "query.plan"],
            "parameters": parameters,
        })
        parameters["limits"]["depth"] = 1
        self.assertEqual(descriptor["schema"], "reaper.functionalitet/v1")
        self.assertEqual(descriptor["parameters"]["limits"]["depth"], 64)
        self.assertEqual(descriptor["kind"], "language_extension")
        self.assertFalse(descriptor["enabled"])

    def test_invalid_descriptor_is_rejected(self) -> None:
        with self.assertRaises(FunctionalitetError):
            build_functionalitet({"name": "Not.Valid", "kind": "language_extension"})
        with self.assertRaises(FunctionalitetError):
            build_functionalitet({"name": "reaper.sql", "kind": "not-a-kind"})
        with self.assertRaises(FunctionalitetError):
            build_functionalitet({
                "name": "reaper.sql",
                "kind": "language_extension",
                "enabled": "yes",
            })
        with self.assertRaises(FunctionalitetError):
            build_functionalitet({
                "name": "reaper.sql",
                "kind": "language_extension",
                "parameters": {"not_json": object()},
            })

    def test_registry_dependency_activation_and_disable_guard(self) -> None:
        registry = FunctionalitetRegistry()
        registry.register({
            "name": "reaper.core",
            "kind": "language_core_extension",
            "provides": ["core.contracts"],
        })
        registry.register({
            "name": "reaper.sql",
            "kind": "language_adapter",
            "requires": ["reaper.core"],
            "provides": ["sql.query"],
        })
        registry.enable("reaper.sql")
        self.assertTrue(registry.supports("reaper.core", "core.contracts"))
        self.assertTrue(registry.supports("reaper.sql", "sql.query"))
        with self.assertRaisesRegex(FunctionalitetError, "dependents"):
            registry.disable("reaper.core")
        self.assertTrue(registry.disable("reaper.sql"))
        self.assertTrue(registry.disable("reaper.core"))

    def test_missing_dependency_and_cycles_are_rejected(self) -> None:
        registry = FunctionalitetRegistry()
        with self.assertRaisesRegex(FunctionalitetError, "not registered"):
            registry.register({
                "name": "reaper.sql",
                "kind": "language_adapter",
                "requires": ["reaper.missing"],
                "enabled": True,
            })
        cyclic = FunctionalitetRegistry()
        cyclic.register({
            "name": "reaper.alpha",
            "kind": "language_extension",
            "requires": ["reaper.beta"],
        })
        with self.assertRaisesRegex(FunctionalitetError, "cycle"):
            cyclic.register({
                "name": "reaper.beta",
                "kind": "language_extension",
                "requires": ["reaper.alpha"],
            })

    def test_extend_inherits_parent_capabilities_and_parameters(self) -> None:
        registry = FunctionalitetRegistry()
        registry.register({
            "name": "reaper.base",
            "kind": "language_extension",
            "provides": ["core.base"],
            "parameters": {"dialect": "base", "depth": 8},
        })
        derived = registry.extend("reaper.base", {
            "name": "reaper.sql",
            "provides": ["syntax.sql"],
            "parameters": {"dialect": "ansi"},
        })
        self.assertEqual(derived["requires"], ["reaper.base"])
        self.assertEqual(derived["provides"], ["core.base", "syntax.sql"])
        self.assertEqual(derived["parameters"], {"dialect": "ansi", "depth": 8})


class FunctionalitetLanguageTests(unittest.TestCase):
    def run_source(self, source: str, engine: str = "treewalk") -> list[str]:
        output: list[str] = []
        Interpreter(output=output.append).run(source, engine=engine)
        return output

    def assert_both_engines(self, source: str, expected: list[str]) -> None:
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                self.assertEqual(self.run_source(source, engine), expected)

    def test_functionalitet_is_available_in_both_execution_engines(self) -> None:
        source = """
        make sql := functionalitet({
            name: "reaper.sql",
            kind: "Настройщик функционалитета",
            version: "1.0.0",
            provides: ["syntax.sql", "query.plan"],
            parameters: {dialect: "ansi", max_depth: 64}
        })
        functionalitet_register(sql)
        functionalitet_enable("reaper.sql")
        emit functionalitet_supports("reaper.sql", "syntax.sql")
        emit get(functionalitet_get("reaper.sql"), "kind")
        emit size(functionalitet_kinds())
        """
        self.assert_both_engines(source, ["true", "syntax_extension", "20"])
        self.assertTrue(check_source(source).ok)

    def test_language_can_derive_and_register_an_extension(self) -> None:
        source = """
        make core := functionalitet({
            name: "reaper.core",
            kind: "language_core_extension",
            provides: ["core.contracts"]
        })
        functionalitet_register(core)
        make sql := functionalitet_extend("reaper.core", {
            name: "reaper.sql",
            kind: "language_adapter",
            provides: ["sql.query"]
        })
        functionalitet_register(sql)
        functionalitet_enable("reaper.sql")
        emit functionalitet_supports("reaper.core", "core.contracts")
        emit functionalitet_supports("reaper.sql", "sql.query")
        """
        self.assert_both_engines(source, ["true", "true"])

    def test_invalid_runtime_state_is_reported_as_language_error(self) -> None:
        source = """
        make base := functionalitet({
            name: "reaper.base",
            kind: "language_extension"
        })
        functionalitet_register(base)
        make child := functionalitet({
            name: "reaper.child",
            kind: "language_extension",
            requires: ["reaper.base"]
        })
        functionalitet_register(child)
        functionalitet_enable("reaper.child")
        functionalitet_disable("reaper.base")
        """
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                with self.assertRaises(ReaperRuntimeError):
                    self.run_source(source, engine)

    def test_type_checker_enforces_descriptor_shape(self) -> None:
        result = check_source('functionalitet_register("not a map")')
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0020", {item.code for item in result.diagnostics})


if __name__ == "__main__":
    unittest.main()
