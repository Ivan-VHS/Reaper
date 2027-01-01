from __future__ import annotations

import unittest

from reaper.effects import CALLBACK_ARGUMENTS
from reaper.typecheck import BUILTIN_EFFECTS, SUPPORTED_EFFECTS, check_source


class StaticTypeCheckerTests(unittest.TestCase):
    def test_typechecker_exposes_a_complete_check_entrypoint(self):
        from reaper.lexer import lex
        from reaper.parser import parse
        from reaper.typecheck import TypeChecker

        tree = parse("make answer := 42")
        result = TypeChecker("entrypoint.rpr").check(tree)
        self.assertTrue(result.ok, result.as_dict())
        self.assertEqual(result.filename, "entrypoint.rpr")

    def test_neko_namespace_calls_have_types_and_file_effects(self):
        result = check_source("""
        craft pack_pair(first: Text, second: Text) -> Map {
            yield neko.pack(first, second)
        }
        make suffix := neko.combine_extension("cover.jpg", "song.mp3")
        """)
        self.assertTrue(result.ok, result.as_dict())
        effects = {item.name: item.inferred_effects for item in result.function_effects}
        self.assertIn("file.write", effects["pack_pair"])

    def test_neko_namespace_checks_argument_count(self):
        result = check_source('make artifact := neko.pack("a", "b", "c", true, false)')
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0007", [item.code for item in result.diagnostics])

    def test_accepts_numeric_expressions_and_inferred_lists(self):
        result = check_source("""
        make subtotal := 40 + 2
        make values := [1, 2, 3]
        emit subtotal
        emit values[0]
        """)
        self.assertTrue(result.ok, result.as_dict())

    def test_rejects_text_as_a_numeric_operand(self):
        result = check_source('make invalid := "forty" * 2')
        self.assertFalse(result.ok)
        self.assertEqual(result.diagnostics[0].code, "RPR-T0004")

    def test_rejects_text_concatenation_with_a_number(self):
        result = check_source('emit "count: " ++ 3')
        self.assertFalse(result.ok)
        self.assertEqual(result.diagnostics[0].code, "RPR-T0005")

    def test_detects_reassignment_of_immutable_binding(self):
        result = check_source("""
        make answer := 42
        change answer := 43
        """)
        self.assertFalse(result.ok)
        self.assertEqual(result.diagnostics[0].code, "RPR-T0002")

    def test_rejects_mutable_reassignment_to_an_incompatible_type(self):
        result = check_source("""
        vary count := 3
        change count := "three"
        """)
        self.assertFalse(result.ok)
        self.assertEqual(result.diagnostics[0].code, "RPR-T0001")

    def test_allows_safe_integer_to_float_widening(self):
        result = check_source("""
        vary ratio := 1.5
        change ratio := 2
        """)
        self.assertTrue(result.ok, result.as_dict())

    def test_checks_user_function_arity(self):
        result = check_source("""
        craft add(left, right) { yield left + right }
        emit add(1)
        """)
        self.assertFalse(result.ok)
        self.assertEqual(result.diagnostics[0].code, "RPR-T0007")

    def test_mood_of_is_registered_as_a_map_builtin(self):
        result = check_source("""
        joyful craft welcome() { yield "hello" }
        emit mood_of(welcome)
        """)
        self.assertTrue(result.ok, result.as_dict())

    def test_checks_index_type(self):
        result = check_source("""
        make values := [10, 20]
        emit values["first"]
        """)
        self.assertFalse(result.ok)
        self.assertEqual(result.diagnostics[0].code, "RPR-T0003")

    def test_recognizes_collection_pipeline(self):
        result = check_source("""
        craft double(value) { yield value * 2 }
        make values := [1, 2, 3] :: map(double)
        emit values
        """)
        self.assertTrue(result.ok, result.as_dict())

    def test_callback_argument_registry_is_available_to_typechecker(self):
        self.assertEqual(CALLBACK_ARGUMENTS["map"], (1,))
        self.assertEqual(CALLBACK_ARGUMENTS["filter"], (1,))
        self.assertEqual(CALLBACK_ARGUMENTS["fold"], (2,))
        result = check_source("""
        craft double(value) { yield value * 2 }
        make values := [1, 2, 3] :: map(double)
        emit values
        """)
        self.assertTrue(result.ok, result.as_dict())


    def test_typed_parameters_and_return_types_are_checked(self):
        valid = check_source("""
        @mode flow
        craft add(left: Int, right: Int) -> Int {
            yield left + right
        }
        emit add(20, 22)
        """)
        self.assertTrue(valid.ok, valid.as_dict())

        invalid_argument = check_source("""
        @mode flow
        craft add(left: Int, right: Int) -> Int {
            yield left + right
        }
        emit add("twenty", 22)
        """)
        self.assertFalse(invalid_argument.ok)
        self.assertIn("RPR-T0014", [item.code for item in invalid_argument.diagnostics])

    def test_explicit_return_type_is_checked(self):
        result = check_source("""
        @mode flow
        craft invalid() -> Int {
            yield "not an integer"
        }
        """)
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0013", [item.code for item in result.diagnostics])

    def test_generic_function_infers_type_arguments(self):
        result = check_source("""
        @mode flow
        craft identity<T>(value: T) -> T {
            yield value
        }
        craft twice<T: Numeric>(value: T) -> T {
            yield value * 2
        }
        make answer := identity(42)
        make doubled := twice(answer)
        emit doubled
        """)
        self.assertTrue(result.ok, result.as_dict())

    def test_generic_trait_bounds_reject_unsupported_types(self):
        result = check_source("""
        @mode flow
        craft twice<T: Numeric>(value: T) -> T {
            yield value * 2
        }
        emit twice("not numeric")
        """)
        self.assertFalse(result.ok)
        self.assertTrue(
            any(item.code in {"RPR-T0014", "RPR-T0015"} for item in result.diagnostics),
            result.as_dict(),
        )

    def test_result_and_option_generic_types_are_checked(self):
        result = check_source("""
        @mode flow
        craft parse_count(value: Int) -> Result<Int, Text> {
            when value >= 0 {
                yield ok(value)
            } otherwise {
                yield err("negative")
            }
        }
        craft find_label(value: Text) -> Option<Text> {
            yield some(value)
        }
        make parsed := parse_count(7)
        make label := find_label("ready")
        emit result_is_ok(parsed)
        emit option_is_some(label)
        """)
        self.assertTrue(result.ok, result.as_dict())

    def test_result_and_option_type_arity_is_checked(self):
        result = check_source("""
        @mode flow
        craft invalid() -> Result<Int> {
            yield ok(1)
        }
        """)
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0017", [item.code for item in result.diagnostics])

    def test_match_pattern_bindings_and_result_exhaustiveness(self):
        valid = check_source("""
        make result := ok(42)
        match result {
            case Ok(value) { emit value + 1 }
            case Err(message) { emit message }
        }
        """)
        self.assertTrue(valid.ok, valid.as_dict())

        incomplete = check_source("""
        make result := ok(42)
        match result {
            case Ok(value) { emit value }
        }
        """)
        self.assertFalse(incomplete.ok)
        self.assertIn("RPR-T0021", [item.code for item in incomplete.diagnostics])

    def test_match_guards_require_boolean_values(self):
        result = check_source("""
        make result := ok(42)
        match result {
            case Ok(value) if "yes" { emit value }
            case Err(message) { emit message }
        }
        """)
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0019", [item.code for item in result.diagnostics])

    def test_function_effect_contracts_are_enforced(self):
        valid = check_source("""
        @mode flow
        craft announce(message: Text) -> Nothing effects(console) {
            say(message)
        }
        craft run() -> Nothing effects(console) {
            announce("ready")
        }
        """)
        self.assertTrue(valid.ok, valid.as_dict())

        invalid = check_source("""
        @mode flow
        craft announce(message: Text) -> Nothing effects(console) {
            say(message)
        }
        craft run() -> Nothing effects() {
            announce("ready")
        }
        """)
        self.assertFalse(invalid.ok)
        self.assertIn("RPR-EFF0002", [item.code for item in invalid.diagnostics])

    def test_builtin_effect_contracts_are_enforced(self):
        valid = check_source("""
        craft run() -> Nothing effects(console) {
            say("ready")
        }
        """)
        self.assertTrue(valid.ok, valid.as_dict())

        invalid = check_source("""
        craft run() -> Nothing effects() {
            say("ready")
        }
        """)
        self.assertFalse(invalid.ok)
        self.assertIn("RPR-EFF0002", [item.code for item in invalid.diagnostics])

        filesystem = check_source("""
        craft run() -> Nothing effects() {
            file_open("state.json")
        }
        """)
        self.assertFalse(filesystem.ok)
        self.assertIn("RPR-EFF0002", [item.code for item in filesystem.diagnostics])

    def test_unknown_effect_names_are_rejected(self):
        result = check_source("""
        @mode flow
        craft run() -> Nothing effects(telepathy) {
            yield nothing
        }
        """)
        self.assertFalse(result.ok)
        self.assertIn("RPR-EFF0001", [item.code for item in result.diagnostics])

    def test_effect_inference_propagates_through_transitive_calls(self):
        result = check_source("""
        craft announce() -> Nothing effects(console) {
            say("ready")
        }
        craft relay() -> Nothing effects(console) {
            announce()
        }
        craft run() -> Nothing effects() {
            relay()
        }
        """)
        self.assertFalse(result.ok)
        mismatch = next(
            item for item in result.diagnostics
            if item.code == "RPR-EFF0002" and item.details.get("function") == "run"
        )
        self.assertEqual(mismatch.details["missing_effects"], ["console"])
        summaries = {item["function"]: item for item in result.as_dict()["function_effects"]}
        self.assertEqual(summaries["relay"]["inferred_effects"], ["console"])
        self.assertEqual(summaries["run"]["inferred_effects"], ["console"])

    def test_builtin_file_operations_require_filesystem_and_allocation(self):
        valid = check_source("""
        craft load(path: Text) -> Text effects(filesystem, allocate) {
            yield file_read(file_open(path))
        }
        """)
        self.assertTrue(valid.ok, valid.as_dict())

        invalid = check_source("""
        craft load(path: Text) -> Text effects(filesystem) {
            yield file_read(file_open(path))
        }
        """)
        self.assertFalse(invalid.ok)
        missing = [
            item.details.get("missing_effects")
            for item in invalid.diagnostics if item.code == "RPR-EFF0002"
        ]
        self.assertIn(["allocate"], missing)

    def test_effectful_callbacks_are_included_in_the_caller_contract(self):
        result = check_source("""
        craft announce(value: Text) -> Nothing effects(console) {
            say(value)
        }
        craft dispatch(values: List<Text>) -> List<Nothing> effects() {
            yield map(values, announce)
        }
        """)
        self.assertFalse(result.ok)
        diagnostic = next(item for item in result.diagnostics if item.code == "RPR-EFF0002")
        self.assertEqual(diagnostic.details["function"], "dispatch")
        self.assertEqual(diagnostic.details["missing_effects"], ["console"])

    def test_calling_unannotated_function_reports_inferred_quickfix_data(self):
        result = check_source("""
        craft announce() -> Nothing {
            say("ready")
        }
        craft run() -> Nothing effects(console) {
            announce()
        }
        """)
        diagnostic = next(item for item in result.diagnostics if item.code == "RPR-EFF0003")
        self.assertEqual(diagnostic.details["function"], "announce")
        self.assertEqual(diagnostic.details["required_effects"], ["console"])

    def test_reference_types_are_preserved_in_signature_metadata(self):
        from reaper.parser import parse

        tree = parse("@mode flow\ncraft borrow(value: &Item) -> &Item { yield value }")
        signature = tree.children[0].metadata
        self.assertEqual(signature["parameter_types"], ("&Item",))
        self.assertEqual(signature["return_type"], "&Item")

    def test_nested_generic_and_mutable_borrow_types_preserve_signature_metadata(self):
        from reaper.parser import parse

        tree = parse(
            "craft inspect(value: &mut Map<Text, List<Int>>) "
            "-> Result<List<Int>, Text> { yield ok([]) }"
        )
        signature = tree.children[0].metadata
        self.assertEqual(signature["parameter_types"], ("&mut Map<Text, List<Int>>",))
        self.assertEqual(signature["return_type"], "Result<List<Int>, Text>")

    def test_allows_text_keys_on_unknown_map_like_host_values(self):
        result = check_source("""
        make report := read_json("report.json")
        emit report["schema"]
        """)
        self.assertTrue(result.ok, result.as_dict())

    def test_zdmo_numeric_operators_require_numeric_operands(self):
        valid = check_source("""
        make settled := 24 +- 24
        make adjusted := 17 -- 5
        emit settled
        emit adjusted
        """)
        self.assertTrue(valid.ok, valid.as_dict())

        invalid = check_source('emit "24" +- 24')
        self.assertFalse(invalid.ok)
        self.assertIn("RPR-T0004", [item.code for item in invalid.diagnostics])

    def test_zdmo_wrappers_have_generic_payload_types_and_known_members(self):
        result = check_source("""
        make adjusted := 17 -- 5
        make award := adjusted =+ {rank: "gold", reason: "verified"}
        make hidden := award =$= {bytes: 16, ttl: 32, tag: "shadow"}
        emit hidden.value.value
        emit hidden.medal.rank
        emit hidden.receipt.bytes
        emit hidden.live
        """)
        self.assertTrue(result.ok, result.as_dict())

    def test_zdmo_rejects_unknown_members_on_typed_wrappers(self):
        result = check_source("""
        make award := 7 =+ {rank: "silver"}
        emit award.secret
        """)
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0008", [item.code for item in result.diagnostics])

    def test_zdmo_rejects_invalid_literal_metadata_and_unknown_fields(self):
        invalid_rank = check_source('make award := 7 =+ {rank: "platinum"}')
        self.assertFalse(invalid_rank.ok)
        self.assertIn("RPR-T0018", [item.code for item in invalid_rank.diagnostics])

        invalid_pool = check_source('make hidden := 7 =$= {bytes: 128, ttl: 4, tag: "shadow"}')
        self.assertFalse(invalid_pool.ok)
        self.assertIn("RPR-T0018", [item.code for item in invalid_pool.diagnostics])

        unknown_field = check_source('make award := 7 =+ {rank: "gold", secret: "x"}')
        self.assertFalse(unknown_field.ok)
        self.assertIn("RPR-T0018", [item.code for item in unknown_field.diagnostics])

    def test_obscura_only_forwards_medal_fields_from_medaled_payloads(self):
        result = check_source("""
        make raw := 7 =$= {bytes: 8}
        emit raw.medal.rank
        """)
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0008", [item.code for item in result.diagnostics])

    def test_zdmo_rejects_non_map_metadata(self):
        result = check_source('make award := 7 =+ "gold"')
        self.assertFalse(result.ok)
        self.assertIn("RPR-T0008", [item.code for item in result.diagnostics])

    def test_rejects_indexing_a_scalar_value(self):
        result = check_source("""
        make count := 42
        emit count[0]
        """)
        self.assertFalse(result.ok)
        self.assertEqual(result.diagnostics[0].code, "RPR-T0008")

    def test_reports_non_iterable_values(self):
        result = check_source("""
        each item in 42 {
            emit item
        }
        """)
        self.assertFalse(result.ok)
        self.assertEqual(result.diagnostics[0].code, "RPR-T0008")


if __name__ == "__main__":
    unittest.main()


class StaticOwnershipTests(unittest.TestCase):
    def test_accepts_resource_create_borrow_and_single_release(self):
        result = check_source("""
        craft load(path: Text) -> Nothing effects(filesystem, allocate) {
            make file := file_open(path)
            emit file_read(file)
            file_close(file)
        }
        """)
        self.assertTrue(result.ok, result.as_dict())

    def test_rejects_copying_a_linear_resource_owner(self):
        result = check_source("""
        craft load(path: Text) -> Nothing effects(filesystem, allocate) {
            make file := file_open(path)
            make alias := file
            file_close(file)
        }
        """)
        self.assertIn("RPR-O0002", [item.code for item in result.diagnostics])

    def test_rejects_use_after_release(self):
        result = check_source("""
        craft load(path: Text) -> Nothing effects(filesystem, allocate) {
            make file := file_open(path)
            file_close(file)
            emit file_read(file)
        }
        """)
        self.assertIn("RPR-O0004", [item.code for item in result.diagnostics])

    def test_reports_unreleased_resource_at_scope_exit(self):
        result = check_source("""
        craft load(path: Text) -> Nothing effects(filesystem, allocate) {
            make file := file_open(path)
            emit file_read(file)
        }
        """)
        diagnostic = next(item for item in result.diagnostics if item.code == "RPR-O0001")
        self.assertEqual(diagnostic.severity, "warning")
        self.assertEqual(diagnostic.details["resource"], "file")

    def test_rejects_resource_state_mismatch_across_branches(self):
        result = check_source("""
        craft load(path: Text, should_close: Bool) -> Nothing effects(filesystem, allocate) {
            make file := file_open(path)
            when should_close {
                file_close(file)
            } otherwise {
                emit file_read(file)
            }
        }
        """)
        self.assertIn("RPR-O0007", [item.code for item in result.diagnostics])
