import unittest

from reaper.kora.mode import (
    AllocationExhausted,
    Convertizer,
    CreativeModule,
    FastAllocator,
    FunctionalSet,
    KoraBoundaryMode,
    KoraCapabilityError,
    KoraError,
    Parsecor,
    ParsecorError,
    Systemator,
)


class FunctionalSetTests(unittest.TestCase):
    def setUp(self):
        self.functions = FunctionalSet()
        self.functions.register(
            "value.increment",
            lambda value: value + 1,
            capabilities={"value.transform", "pure"},
        )

    def test_capabilities_and_enable_state_are_enforced(self):
        self.assertEqual(self.functions.call("value.increment", 3), 4)
        with self.assertRaises(KoraCapabilityError):
            self.functions.call("value.increment", 3, required_capabilities={"host.io"})
        self.functions.set_enabled("value.increment", False)
        with self.assertRaises(KoraCapabilityError):
            self.functions.call("value.increment", 3)

    def test_duplicate_and_capacity_are_rejected(self):
        with self.assertRaises(KoraError):
            self.functions.register("value.increment", lambda value: value)
        limited = FunctionalSet(max_functions=1)
        limited.register("value.first", lambda value: value)
        with self.assertRaises(KoraError):
            limited.register("value.second", lambda value: value)

    def test_creative_pipeline_composes_registered_functions(self):
        self.functions.register("value.double", lambda value: value * 2, capabilities={"pure"})
        creative = CreativeModule(self.functions)
        creative.register_pipeline("creative.scale", ("value.increment", "value.double"))
        self.assertEqual(creative.run("creative.scale", 3), 8)
        with self.assertRaises(KeyError):
            creative.register_pipeline("creative.missing", ("value.unknown",))


class FastAllocatorTests(unittest.TestCase):
    def test_preallocated_slots_are_reused_and_zeroed(self):
        allocator = FastAllocator(capacity_bytes=64, bucket_sizes=(8, 16))
        allocation = allocator.allocate(5)
        allocation.write(b"hello")
        self.assertEqual(allocation.read(), b"hello")
        self.assertEqual(allocator.stats().active_allocations, 1)
        allocator.release(allocation)
        self.assertFalse(allocation.active)
        with self.assertRaises(KoraError):
            allocation.read()
        reused = allocator.allocate(5)
        self.assertEqual(reused.read(), b"\x00" * 5)
        reused.release()
        self.assertEqual(allocator.stats().active_allocations, 0)

    def test_exhaustion_and_foreign_release_are_rejected(self):
        allocator = FastAllocator(capacity_bytes=64, bucket_sizes=(8, 16))
        other = FastAllocator(capacity_bytes=64, bucket_sizes=(8, 16))
        allocations = [allocator.allocate(1) for _ in range(4)]
        with self.assertRaises(AllocationExhausted):
            allocator.allocate(1)
        with self.assertRaises(KoraError):
            other.release(allocations[0])
        allocations[0].release()
        replacement = allocator.allocate(1)
        replacement.release()
        for allocation in allocations[1:]:
            allocation.release()
        self.assertEqual(allocator.stats().failed_allocations, 1)

    def test_requested_size_is_the_access_boundary(self):
        allocator = FastAllocator(capacity_bytes=64, bucket_sizes=(8, 16))
        allocation = allocator.allocate(3)
        with self.assertRaises(KoraError):
            allocation.write(b"four")
        with self.assertRaises(KoraError):
            allocation.read(4)
        allocation.release()

    def test_invalid_allocator_configuration_is_rejected(self):
        with self.assertRaises(ValueError):
            FastAllocator(capacity_bytes=8, bucket_sizes=(8, 16))
        with self.assertRaises(ValueError):
            FastAllocator(capacity_bytes=64, bucket_sizes=(8, 8))


class SystematorTests(unittest.TestCase):
    def test_dependencies_run_once_in_dependency_first_order(self):
        functions = FunctionalSet()
        functions.register("value.add", lambda value: value + 2)
        functions.register("value.multiply", lambda value: value * 3)
        systemator = Systemator(functions)
        systemator.register("system.prepare", ("value.add",))
        systemator.register(
            "system.render",
            ("value.multiply",),
            depends_on=("system.prepare",),
        )
        self.assertEqual(systemator.run("system.render", 2), 12)

    def test_unknown_dependency_cycle_and_disabled_system_fail(self):
        functions = FunctionalSet()
        systemator = Systemator(functions)
        systemator.register("system.a", (), depends_on=("system.b",))
        systemator.register("system.b", (), depends_on=("system.a",))
        with self.assertRaises(KoraError):
            systemator.run("system.a", None)

        disabled = Systemator(functions)
        disabled.register("system.off", (), enabled=False)
        with self.assertRaises(KoraCapabilityError):
            disabled.run("system.off", None)


class ConvertizerTests(unittest.TestCase):
    def test_explicit_exact_type_conversion(self):
        convertizer = Convertizer()
        convertizer.register(str, int, int)
        self.assertEqual(convertizer.convert("42", int), 42)
        self.assertEqual(convertizer.convert(42, int), 42)
        with self.assertRaises(KoraError):
            convertizer.convert(True, int)
        with self.assertRaises(KoraError):
            convertizer.convert("bad", int)

    def test_converter_output_type_is_checked(self):
        convertizer = Convertizer()
        convertizer.register(str, int, lambda value: value)
        with self.assertRaises(KoraError):
            convertizer.convert("wrong", int)


class ParsecorTests(unittest.TestCase):
    def setUp(self):
        self.parser = Parsecor(max_source_length=64, max_repetitions=8)

    def test_sequence_regex_and_unicode_word(self):
        parser = self.parser.sequence(
            self.parser.literal("craft"),
            self.parser.regex(r"\s+"),
            self.parser.word(),
        )
        result = self.parser.parse(parser, "craft функция  ")
        self.assertEqual(result.value, ("craft", " ", "функция"))
        self.assertEqual(result.remainder, "")

    def test_choice_many_optional_and_mapping(self):
        keyword = self.parser.choice(
            self.parser.literal("make"),
            self.parser.literal("set"),
        )
        number_tail = self.parser.many(
            self.parser.sequence(self.parser.literal(","), self.parser.regex(r"\d+")),
            min_count=1,
        )
        numbers = self.parser.sequence(self.parser.regex(r"\d+"), number_tail)
        parser = self.parser.sequence(keyword, self.parser.regex(r"\s+"), numbers)
        result = self.parser.parse(parser, "make 12,34")
        self.assertEqual(result.value[0], "make")
        self.assertEqual(result.value[2], ("12", ((",", "34"),)))

        optional = self.parser.optional(self.parser.literal("!"))
        self.assertIsNone(self.parser.parse(optional, "").value)

        mapped = self.parser.map(self.parser.regex(r"\d+"), int)
        self.assertEqual(self.parser.parse(mapped, "12").value, 12)

    def test_trailing_input_limits_and_zero_width_many_are_rejected(self):
        with self.assertRaises(ParsecorError):
            self.parser.parse(self.parser.literal("yes"), "yes no")
        with self.assertRaises(KoraError):
            self.parser.parse(self.parser.literal("x"), "x" * 65)
        with self.assertRaises(KoraError):
            self.parser.parse(self.parser.many(lambda source, offset: ("", offset)), "")


class KoraBoundaryModeTests(unittest.TestCase):
    def setUp(self):
        self.functions = FunctionalSet()
        self.functions.register(
            "text.decorate",
            lambda value: f"<{value}>",
            capabilities={"text.transform", "pure"},
        )
        self.mode = KoraBoundaryMode(self.functions)
        self.mode.bind(
            "lo",
            "wo",
            "text.decorate",
            required_capabilities={"text.transform"},
        )

    def test_ascii_boundary_resolves_capabilities_and_invokes_function(self):
        (boundary,) = self.mode.analyze("hello world")
        self.assertEqual(boundary.signature, "lowo")
        self.assertEqual(boundary.status, "active")
        self.assertEqual(boundary.capabilities, ("pure", "text.transform"))
        self.assertEqual(self.mode.invoke(boundary, "value"), "<value>")

    def test_cyrillic_boundary_is_normalized_and_reported(self):
        self.mode.bind("ет", "ми", "text.decorate", status="experimental")
        (boundary,) = self.mode.analyze("привет мир")
        self.assertEqual(boundary.signature, "етми")
        self.assertEqual(boundary.status, "experimental")
        with self.assertRaises(KoraCapabilityError):
            self.mode.invoke(boundary, "value")

    def test_unbound_disabled_and_stale_function_states(self):
        boundaries = self.mode.analyze("good morning")
        self.assertEqual(boundaries[0].status, "unbound")

        self.functions.set_enabled("text.decorate", False)
        (disabled,) = self.mode.analyze("hello world")
        self.assertEqual(disabled.status, "function-disabled")
        with self.assertRaises(KoraCapabilityError):
            self.mode.invoke(disabled, "value")

        self.functions.register("text.decorate", lambda value: value, replace=True)
        (mismatch,) = self.mode.analyze("hello world")
        self.assertEqual(mismatch.status, "capability-mismatch")

    def test_short_words_and_invalid_rules_are_handled(self):
        (boundary,) = self.mode.analyze("I am")
        self.assertEqual(boundary.status, "insufficient-letters")
        with self.assertRaises(ValueError):
            self.mode.bind("x", "wo", "text.decorate")
        with self.assertRaises(KoraCapabilityError):
            self.mode.bind("ab", "cd", "text.decorate", required_capabilities={"host.io"})


if __name__ == "__main__":
    unittest.main()
