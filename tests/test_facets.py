from __future__ import annotations

import io
import json
import unittest
from contextlib import redirect_stdout

from reaper.facets import (
    FacetError,
    check_facet,
    execute_facet,
    list_facets,
    main,
    resolve_facet,
)


class FacetRegistryTests(unittest.TestCase):
    def test_registry_exposes_native_foreign_and_composition_faces(self):
        facets = {item["facet_id"]: item for item in list_facets()}
        self.assertTrue({
            "reaper", "reaper-flow", "classic", "most-ru", "most-uk", "ka",
        }.issubset(facets))
        self.assertTrue({
            "python", "pipeline", "lisp", "forth", "brainfuck", "befunge93",
        }.issubset(facets))
        self.assertIn("polyglot", facets)
        self.assertEqual(facets["ka"]["semantic_contract"], "reaper-canonical-core")
        self.assertEqual(facets["python"]["semantic_contract"], "isolated-frontend-adapter")

    def test_native_and_foreign_facet_filters(self):
        native = list_facets(kind="native-surface")
        foreign = list_facets(kind="foreign-frontend")
        self.assertTrue(native)
        self.assertTrue(foreign)
        self.assertTrue(all(item["kind"] == "native-surface" for item in native))
        self.assertTrue(all(item["kind"] == "foreign-frontend" for item in foreign))

    def test_explicit_aliases_and_extensions_resolve_deterministically(self):
        self.assertEqual(resolve_facet("standard").facet_id, "reaper")
        self.assertEqual(resolve_facet("flow").facet_id, "reaper-flow")
        self.assertEqual(resolve_facet("imperative").facet_id, "classic")
        self.assertEqual(resolve_facet("russian").facet_id, "most-ru")
        self.assertEqual(resolve_facet("ukrainian").facet_id, "ka")
        self.assertEqual(resolve_facet(filename="main.ka").facet_id, "ka")
        self.assertEqual(resolve_facet(filename="main.most").facet_id, "most-ru")
        self.assertEqual(resolve_facet(filename="main.py").facet_id, "python")
        self.assertEqual(resolve_facet(filename="main.polyglot").facet_id, "polyglot")
        self.assertEqual(resolve_facet(filename="main.unknown").facet_id, "reaper")

    def test_unknown_facets_fail_with_a_useful_error(self):
        with self.assertRaisesRegex(FacetError, "unknown facet"):
            resolve_facet("guess-the-language")


class NativeFacetExecutionTests(unittest.TestCase):
    def assert_native_output(self, facet: str, filename: str, source: str):
        checked = check_facet(source, facet, filename=filename)
        self.assertTrue(checked["valid"])
        self.assertFalse(checked["execution_performed"])
        self.assertEqual(checked["semantic_contract"], "reaper-canonical-core")

        result = execute_facet(source, facet, filename=filename)
        self.assertEqual(result["facet"], facet)
        self.assertEqual(result["semantic_contract"], "reaper-canonical-core")
        self.assertEqual(result["output"], ["42"])

    def test_canonical_and_classic_faces_execute_through_same_core(self):
        self.assert_native_output(
            "reaper", "sample.rpr", "make answer := 42\nemit answer"
        )
        self.assert_native_output(
            "classic", "sample.rclass", "let answer := 42\nprint answer"
        )

    def test_russian_and_ukrainian_faces_execute_through_same_core(self):
        self.assert_native_output(
            "most-ru", "sample.most", "пусть answer := 42\nвывести answer"
        )
        self.assert_native_output(
            "most-uk", "sample.most-uk", "нехай answer := 42\nвивести answer"
        )
        self.assert_native_output(
            "ka", "sample.ka", "нехай answer := 42\nвивести answer"
        )

    def test_explicit_native_face_overrides_a_conflicting_filename(self):
        result = execute_facet(
            "let answer := 42\nprint answer",
            "classic",
            filename="sample.rpr",
        )
        self.assertEqual(result["output"], ["42"])
        self.assertEqual(result["facet"], "classic")

    def test_check_does_not_execute(self):
        report = check_facet(
            "make value := 1\nemit value",
            "reaper",
            filename="sample.rpr",
        )
        self.assertFalse(report["execution_performed"])
        self.assertTrue(report["valid"])


class ForeignAndPolyglotFacetTests(unittest.TestCase):
    def test_python_and_pipeline_use_existing_bounded_adapters(self):
        python = execute_facet("print(2 + 3)", "python", filename="sample.py")
        self.assertEqual(python["output"], ["5\n"])
        self.assertEqual(python["semantic_contract"], "isolated-frontend-adapter")

        pipeline = execute_facet(
            "[1, 2, 3] :: map(lambda value: value * 2) :: sum",
            "pipeline",
            filename="sample.pipe",
        )
        self.assertEqual(pipeline["result"], 12)

    def test_polyglot_face_composes_tagged_blocks_in_source_order(self):
        source = "%% python\nprint(3)\n\n%% forth\n4 5 + ."
        result = execute_facet(source, "polyglot", filename="demo.polyglot")
        self.assertEqual(result["block_count"], 2)
        self.assertEqual([block["syntax"] for block in result["blocks"]], ["python", "forth"])
        self.assertEqual(result["output"], ["3\n", "9 "])
        self.assertEqual(result["execution_order"], "source")

    def test_polyglot_validation_is_non_executing(self):
        source = "%% python\nprint('not run')"
        report = check_facet(source, "polyglot", filename="demo.polyglot")
        self.assertTrue(report["valid"])
        self.assertFalse(report["execution_performed"])
        self.assertEqual(report["block_count"], 1)


class FacetCliTests(unittest.TestCase):
    def test_list_command_emits_all_facets_as_json(self):
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            exit_code = main(["--list", "--json"])
        self.assertEqual(exit_code, 0)
        report = json.loads(stdout.getvalue())
        self.assertEqual(report["schema"], "reaper.facet-registry.v1")
        self.assertIn("polyglot", {item["facet_id"] for item in report["facets"]})


if __name__ == "__main__":
    unittest.main()
