from __future__ import annotations

import unittest

from reaper.native_ir import (
    NATIVE_IR_VERSION,
    NativeIRModule,
    NativeIRValue,
    NativeType,
    Ownership,
    NativeIRVerificationError,
    RUNTIME_CALLS,
    allocate_registers,
    optimize_native_ir,
    ownership_drop_plan,
    serialize_native_ir,
    verify_native_ir,
)


class NativeTypedIRTests(unittest.TestCase):
    def test_fixed_width_type_extension_uses_native_ir_v2(self) -> None:
        self.assertEqual(NATIVE_IR_VERSION, 2)
        module = NativeIRModule((
            NativeIRValue(0, "CONST", NativeType.U8, symbol="7"),
        ), "native-ir-v2.rpr")
        self.assertEqual(serialize_native_ir(module)["version"], 2)
        legacy_module = NativeIRModule((
            NativeIRValue(0, "CONST", NativeType.U8, symbol="7"),
        ), "native-ir-v1.rpr", version=1)
        with self.assertRaisesRegex(NativeIRVerificationError, "unsupported native IR version"):
            verify_native_ir(legacy_module)

    def test_runtime_call_table_has_unique_stable_ids_and_c_symbols(self) -> None:
        self.assertEqual(len(RUNTIME_CALLS), len(set(RUNTIME_CALLS)))
        self.assertEqual(RUNTIME_CALLS["i64.add"].c_symbol, "rpr_add")
        self.assertEqual(RUNTIME_CALLS["array.release"].argument_ownership, (Ownership.OWNED,))
        for call_id, symbol in (
            ("string.contains", "rpr_string_contains"),
            ("string.starts_with", "rpr_string_starts_with"),
            ("string.ends_with", "rpr_string_ends_with"),
        ):
            descriptor = RUNTIME_CALLS[call_id]
            self.assertEqual(descriptor.c_symbol, symbol)
            self.assertEqual(
                descriptor.argument_ownership, (Ownership.BORROWED, Ownership.BORROWED)
            )
            self.assertEqual(descriptor.result, NativeType.BOOL)
        self.assertEqual(RUNTIME_CALLS["string.from_i64"].result, NativeType.STRING)
        self.assertEqual(
            RUNTIME_CALLS["string.from_i64"].result_ownership, Ownership.BORROWED
        )

    def test_text_conversion_result_can_flow_into_string_concat(self) -> None:
        module = NativeIRModule((
            NativeIRValue(0, "CONST", NativeType.I64, symbol="42"),
            NativeIRValue(
                1, "CALL", NativeType.STRING, (0,), symbol="text",
                runtime_call="string.from_i64", ownership=Ownership.BORROWED,
            ),
            NativeIRValue(
                2, "CONST", NativeType.STRING, symbol="prefix",
                ownership=Ownership.BORROWED,
            ),
            NativeIRValue(
                3, "BINARY", NativeType.STRING, (2, 1), symbol="++",
                runtime_call="string.concat", ownership=Ownership.OWNED,
            ),
        ), "text-concat.rpr")
        verify_native_ir(module)

    def test_owned_text_can_be_borrowed_by_pure_string_predicates(self) -> None:
        values = (
            NativeIRValue(
                0, "CONST", NativeType.STRING, symbol="Reaper",
                ownership=Ownership.BORROWED,
            ),
            NativeIRValue(
                1, "CONST", NativeType.STRING, symbol=" Language",
                ownership=Ownership.BORROWED,
            ),
            NativeIRValue(
                2, "BINARY", NativeType.STRING, (0, 1),
                runtime_call="string.concat", ownership=Ownership.OWNED,
            ),
            NativeIRValue(
                3, "CONST", NativeType.STRING, symbol="Reaper",
                ownership=Ownership.BORROWED,
            ),
            NativeIRValue(
                4, "CALL", NativeType.BOOL, (2, 3), symbol="starts_with",
                runtime_call="string.starts_with", ownership=Ownership.SCALAR,
            ),
        )
        verify_native_ir(NativeIRModule(values, "owned-string-search.rpr"))

    def test_verifier_accepts_fixed_width_scalar_values(self) -> None:
        for native_type in (
            NativeType.I8, NativeType.U8, NativeType.I16, NativeType.U16,
            NativeType.I32, NativeType.U32, NativeType.U64,
        ):
            with self.subTest(native_type=native_type):
                verify_native_ir(NativeIRModule((
                    NativeIRValue(0, "CONST", native_type, symbol="1"),
                    NativeIRValue(1, "CONST", native_type, symbol="2"),
                    NativeIRValue(2, "BINARY", native_type, (0, 1)),
                ), "fixed-width.rpr"))

    def test_verifier_accepts_fixed_width_scalar_values(self) -> None:
        for native_type in (
            NativeType.I8, NativeType.U8, NativeType.I16, NativeType.U16,
            NativeType.I32, NativeType.U32, NativeType.U64,
        ):
            with self.subTest(native_type=native_type):
                verify_native_ir(NativeIRModule((
                    NativeIRValue(0, "CONST", native_type, symbol="1"),
                    NativeIRValue(1, "CONST", native_type, symbol="2"),
                    NativeIRValue(2, "BINARY", native_type, (0, 1)),
                ), "fixed-width.rpr"))

    def test_verifier_checks_ssa_order_and_runtime_signatures(self) -> None
        values = (
            NativeIRValue(0, "CONST", NativeType.I64, symbol="20"),
            NativeIRValue(1, "CONST", NativeType.I64, symbol="22"),
            NativeIRValue(2, "BINARY", NativeType.I64, (0, 1), runtime_call="i64.add"),
        )
        verify_native_ir(NativeIRModule(values, "typed.rpr"))
        bad = (
            values[0], values[1],
            NativeIRValue(2, "BINARY", NativeType.BOOL, (0, 1), runtime_call="i64.add"),
        )
        with self.assertRaisesRegex(NativeIRVerificationError, "result type"):
            verify_native_ir(NativeIRModule(bad, "typed.rpr"))

    def test_verifier_rejects_forward_references_and_bad_collection_ownership(self) -> None:
        with self.assertRaisesRegex(NativeIRVerificationError, "earlier SSA"):
            verify_native_ir(NativeIRModule((
                NativeIRValue(0, "UNARY", NativeType.I64, (1,)),
                NativeIRValue(1, "CONST", NativeType.I64, symbol="1"),
            )))
        with self.assertRaisesRegex(NativeIRVerificationError, "must be owned"):
            verify_native_ir(NativeIRModule((
                NativeIRValue(0, "ARRAY_LITERAL", NativeType.ARRAY, ownership=Ownership.BORROWED),
            )))

    def test_optimizer_folds_checked_integer_constants(self) -> None:
        values = (
            NativeIRValue(0, "CONST", NativeType.I64, symbol="19"),
            NativeIRValue(1, "CONST", NativeType.I64, symbol="23"),
            NativeIRValue(2, "BINARY", NativeType.I64, (0, 1), runtime_call="i64.add"),
        )
        optimized = optimize_native_ir(NativeIRModule(values, "fold.rpr"))
        self.assertEqual(optimized.values[2].operation, "CONST")
        self.assertEqual(optimized.values[2].symbol, "42")

    def test_ownership_plan_releases_owned_aggregate_values(self) -> None:
        values = (
            NativeIRValue(0, "ARRAY_LITERAL", NativeType.ARRAY, ownership=Ownership.OWNED),
            NativeIRValue(1, "CONST", NativeType.I64, symbol="0"),
            NativeIRValue(2, "INDEX", NativeType.I64, (0, 1)),
        )
        plan = ownership_drop_plan(NativeIRModule(values, "drop.rpr"))
        self.assertEqual(len(plan), 1)
        self.assertEqual(plan[0].runtime_call, "array.release")

    def test_inliner_expands_a_pure_integer_function_then_folds_it(self) -> None:
        from reaper.native_ir import NativeIRFunction, inline_native_calls, prepare_native_ir
        function = NativeIRFunction(
            "sum", (("left", NativeType.I64), ("right", NativeType.I64)),
            (
                NativeIRValue(0, "PARAM", NativeType.I64, symbol="left"),
                NativeIRValue(1, "PARAM", NativeType.I64, symbol="right"),
                NativeIRValue(2, "BINARY", NativeType.I64, (0, 1), runtime_call="i64.add"),
            ), 2, NativeType.I64,
        )
        module = NativeIRModule((
            NativeIRValue(0, "CONST", NativeType.I64, symbol="19"),
            NativeIRValue(1, "CONST", NativeType.I64, symbol="23"),
            NativeIRValue(2, "CALL", NativeType.I64, (0, 1), symbol="sum"),
        ), "inline.rpr")
        expanded, names = inline_native_calls(module, (function,))
        self.assertEqual(names, ("sum",))
        self.assertFalse(any(value.operation == "CALL" for value in expanded.values))
        plan = prepare_native_ir(module, (function,))
        self.assertEqual(plan.module.values[-2].operation, "CONST")
        self.assertEqual(plan.module.values[-2].symbol, "42")

    def test_inliner_leaves_effectful_functions_alone(self) -> None:
        from reaper.native_ir import NativeIRFunction, inline_native_calls
        function = NativeIRFunction(
            "length", (("text", NativeType.STRING),),
            (
                NativeIRValue(0, "PARAM", NativeType.STRING, symbol="text", ownership=Ownership.BORROWED),
                NativeIRValue(1, "CALL", NativeType.I64, (0,), symbol="len", runtime_call="string.length"),
            ), 1, NativeType.I64, pure=False,
        )
        module = NativeIRModule((
            NativeIRValue(0, "CONST", NativeType.STRING, symbol="hello", ownership=Ownership.BORROWED),
            NativeIRValue(1, "CALL", NativeType.I64, (0,), symbol="length"),
        ), "no-inline.rpr")
        result, names = inline_native_calls(module, (function,))
        self.assertEqual(names, ())
        self.assertEqual(result.values[-1].operation, "CALL")

    def test_consuming_runtime_call_does_not_schedule_a_second_drop(self) -> None:
        values = (
            NativeIRValue(0, "ARRAY_LITERAL", NativeType.ARRAY, ownership=Ownership.OWNED),
            NativeIRValue(1, "CONST", NativeType.I64, symbol="0"),
            NativeIRValue(2, "INDEX", NativeType.I64, (0, 1), runtime_call="array.get"),
        )
        self.assertEqual(ownership_drop_plan(NativeIRModule(values, "consume.rpr")), ())

    def test_linear_scan_allocator_assigns_and_spills(self) -> None:
        values = (
            NativeIRValue(0, "CONST", NativeType.I64, symbol="1"),
            NativeIRValue(1, "CONST", NativeType.I64, symbol="2"),
            NativeIRValue(2, "BINARY", NativeType.I64, (0, 1), runtime_call="i64.add"),
            NativeIRValue(3, "CONST", NativeType.I64, symbol="3"),
        )
        allocation = allocate_registers(NativeIRModule(values, "registers.rpr"), register_limit=1)
        self.assertEqual(allocation.register_count, 1)
        self.assertTrue(allocation.registers)
        self.assertIn(1, allocation.spills)


if __name__ == "__main__":
    unittest.main()
