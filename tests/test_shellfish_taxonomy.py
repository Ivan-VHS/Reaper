from __future__ import annotations

import unittest

from reaper.compiler import StaticTypeError, compile_source
from reaper.language_service import BUILTINS
from reaper.parser import parse
from reaper.runtime import Interpreter
from reaper.shellfish_taxonomy import (
    SHELLFISH_FUNCTION_NAMES,
    SHELLFISH_FUNCTION_SPECS,
)
from reaper.typecheck import TypeChecker


EXPECTED_FUNCTIONS = (
    "prawn", "crevette", "gambas", "scampi", "crangon",
    "caridean", "decapod", "crustacean", "shellfish", "seafood",
    "prawnlet", "krill", "mantis", "rock", "tiger",
    "king", "grass", "sand", "freshwater", "marine",
)


class ShellfishTaxonomyBuiltinTests(unittest.TestCase):
    def test_all_twenty_one_word_functions_execute_in_treewalk_and_vm(self) -> None:
        self.assertEqual(len(SHELLFISH_FUNCTION_SPECS), 20)
        self.assertEqual(len(SHELLFISH_FUNCTION_NAMES), 20)
        self.assertEqual(
            tuple(item[0] for item in SHELLFISH_FUNCTION_SPECS),
            EXPECTED_FUNCTIONS,
        )
        self.assertEqual(
            tuple(name for name in EXPECTED_FUNCTIONS if name not in BUILTINS),
            (),
        )

        source = "\n".join(
            f'make node_{index} := {function_name}("sample-{index}")'
            for index, (function_name, _rank, _subject)
            in enumerate(SHELLFISH_FUNCTION_SPECS)
        )

        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                interpreter = Interpreter(output=lambda _line: None)
                interpreter.run(source, engine=engine)
                for index, (function_name, rank, subject) in enumerate(
                    SHELLFISH_FUNCTION_SPECS
                ):
                    self.assertEqual(
                        interpreter.globals.get(f"node_{index}"),
                        {
                            "schema": "reaper.shellfish-taxonomy/v1",
                            "type": "taxonomy_node",
                            "function": function_name,
                            "rank": rank,
                            "subject": subject,
                            "label": f"sample-{index}",
                            "metadata": {},
                        },
                    )

    def test_metadata_is_validated_and_deep_copied(self) -> None:
        metadata = {
            "source": "catalog",
            "traits": ["coastal", {"verified": True}],
        }
        interpreter = Interpreter(output=lambda _line: None)
        interpreter.globals.define("metadata", metadata)
        interpreter.run(
            'make node := prawn("Atlantic prawn", metadata)'
        )

        metadata["traits"][1]["verified"] = False
        self.assertEqual(
            interpreter.globals.get("node")["metadata"]["traits"][1]["verified"],
            True,
        )

    def test_constructor_rejects_invalid_labels_and_metadata(self) -> None:
        invalid_sources = (
            "prawn(42)",
            'prawn("   ")',
            'prawn("valid", 7)',
            'prawn("valid", [1, 2])',
        )
        for source in invalid_sources:
            with self.subTest(source=source):
                with self.assertRaises(Exception):
                    Interpreter(output=lambda _line: None).run(source)

    def test_metadata_obeys_collection_and_nesting_limits(self) -> None:
        too_many_items = Interpreter(
            output=lambda _line: None, max_collection_items=2
        )
        too_many_items.globals.define("metadata", {"items": [1, 2, 3]})
        with self.assertRaisesRegex(Exception, "item limit"):
            too_many_items.run(
                'make node := prawn("bounded", metadata)'
            )

        too_deep = Interpreter(output=lambda _line: None)
        nested = value = {}
        for _ in range(66):
            child = {}
            value["child"] = child
            value = child
        too_deep.globals.define("metadata", nested)
        with self.assertRaisesRegex(Exception, "nesting limit"):
            too_deep.run(
                'make node := prawn("bounded", metadata)'
            )

    def test_typechecker_knows_signatures_and_return_type(self) -> None:
        valid = TypeChecker().check(
            parse(
                'make node := prawn("reef prawn")\n'
                'emit node["rank"]'
            )
        )
        self.assertTrue(valid.ok, valid.as_dict())

        bad_label = TypeChecker().check(
            parse("make node := prawn(42)")
        )
        self.assertFalse(bad_label.ok)
        self.assertIn("RPR-T0005", {item.code for item in bad_label.diagnostics})

        bad_metadata = TypeChecker().check(
            parse('make node := prawn("reef", 42)')
        )
        self.assertFalse(bad_metadata.ok)
        self.assertIn("RPR-T0008", {item.code for item in bad_metadata.diagnostics})

        bad_arity = TypeChecker().check(
            parse('make node := prawn("reef", nothing, true)')
        )
        self.assertFalse(bad_arity.ok)
        self.assertIn("RPR-T0007", {item.code for item in bad_arity.diagnostics})

    def test_portable_compiler_accepts_the_new_functions(self) -> None:
        unit = compile_source(
            'make node := marine("marine")\n'
            'emit node["subject"]',
            strict=True,
        )
        self.assertEqual(unit.diagnostics, ())

        with self.assertRaises(StaticTypeError):
            compile_source("emit crevette()", strict=True)

    def test_lsp_completion_exposes_all_new_functions(self) -> None:
        self.assertTrue(SHELLFISH_FUNCTION_NAMES.issubset(BUILTINS))


if __name__ == "__main__":
    unittest.main()
