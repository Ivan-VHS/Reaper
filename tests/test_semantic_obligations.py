from __future__ import annotations

import unittest

from reaper.semantic_obligations import (
    FunctionEffects,
    MemoryRegion,
    OwnershipEvent,
    Resource,
    ResourceBudget,
    SemanticObligationContract,
    SemanticObligationError,
    TargetABI,
    analyze_semantic_obligations,
)


class SemanticObligationsTests(unittest.TestCase):
    def contract(self, **changes):
        values = {
            "target": TargetABI("x86_64-unknown-linux-gnu", 8, 8, "dabi64"),
            "granted_effects": ("file.read", "device.read"),
            "functions": (
                FunctionEffects(1, ("file.read",), ("file.read", "device.read"), (2,)),
                FunctionEffects(2, ("device.read",), ("device.read", "file.read"), (1,)),
            ),
            "regions": (MemoryRegion(0), MemoryRegion(1, 0)),
            "resources": (Resource(10, 0, "owned", True),),
            "ownership_events": (
                OwnershipEvent(10, "borrow_shared", 100, 1),
                OwnershipEvent(10, "read"),
                OwnershipEvent(10, "end_borrow", 100),
                OwnershipEvent(10, "move"),
            ),
            "budget": ResourceBudget(100, 4096, 1000, 0, 90, 1024, 500, 0),
        }
        values.update(changes)
        return SemanticObligationContract(**values)

    def test_recursive_call_graph_reaches_deterministic_effect_fixed_point(self):
        result = analyze_semantic_obligations(self.contract())
        self.assertEqual(
            result.inferred_effects,
            ((1, ("device.read", "file.read")), (2, ("device.read", "file.read"))),
        )
        self.assertEqual(result.required_effects, ("device.read", "file.read"))

    def test_transitive_effect_must_be_declared_by_each_caller(self):
        contract = self.contract(functions=(
            FunctionEffects(1, (), (), (2,)),
            FunctionEffects(2, ("device.read",), ("device.read",), ()),
        ))
        with self.assertRaisesRegex(SemanticObligationError, "RPR-SEM-0005"):
            analyze_semantic_obligations(contract)

    def test_effect_without_capability_grant_is_denied(self):
        contract = self.contract(granted_effects=("file.read",), functions=(
            FunctionEffects(1, ("device.read",), ("device.read",), ()),
        ))
        with self.assertRaisesRegex(SemanticObligationError, "RPR-SEM-0006"):
            analyze_semantic_obligations(contract)

    def test_unknown_effect_and_unknown_callee_are_rejected(self):
        with self.assertRaisesRegex(SemanticObligationError, "RPR-SEM-0003"):
            analyze_semantic_obligations(self.contract(granted_effects=("filesystem.admin",)))
        with self.assertRaisesRegex(SemanticObligationError, "RPR-SEM-0004"):
            analyze_semantic_obligations(self.contract(functions=(FunctionEffects(1, (), (), (77,)),)))

    def test_contract_collections_are_bounded_before_analysis(self):
        function = FunctionEffects(1)
        with self.assertRaisesRegex(SemanticObligationError, "function count exceeds"):
            analyze_semantic_obligations(self.contract(functions=(function,) * 4097))
        with self.assertRaisesRegex(SemanticObligationError, "ownership event count exceeds"):
            analyze_semantic_obligations(self.contract(ownership_events=(OwnershipEvent(10, "read"),) * 4097))

    def test_budget_exact_boundary_passes_and_overrun_fails(self):
        budget = ResourceBudget(10, 100, 50, 2, 10, 100, 50, 2)
        analyze_semantic_obligations(self.contract(budget=budget))
        overrun = ResourceBudget(10, 100, 50, 2, 11, 100, 50, 2)
        with self.assertRaisesRegex(SemanticObligationError, "RPR-SEM-0007"):
            analyze_semantic_obligations(self.contract(budget=overrun))

    def test_dabi64_target_requires_its_declared_x86_64_pointer_layout(self):
        bad_target = TargetABI("aarch64-unknown-linux-gnu", 8, 8, "dabi64")
        with self.assertRaisesRegex(SemanticObligationError, "RPR-SEM-0002"):
            analyze_semantic_obligations(self.contract(target=bad_target))
        malformed_size = TargetABI("x86_64-unknown-linux-gnu", 8.0, 8, "dabi64")
        with self.assertRaisesRegex(SemanticObligationError, "RPR-SEM-0001"):
            analyze_semantic_obligations(self.contract(target=malformed_size))

    def test_shared_borrows_allow_reads_but_block_writes(self):
        events = (
            OwnershipEvent(10, "borrow_shared", 100, 1),
            OwnershipEvent(10, "read"),
            OwnershipEvent(10, "write"),
            OwnershipEvent(10, "end_borrow", 100),
            OwnershipEvent(10, "drop"),
        )
        with self.assertRaisesRegex(SemanticObligationError, "write conflicts"):
            analyze_semantic_obligations(self.contract(ownership_events=events))

    def test_mutable_borrow_is_exclusive(self):
        events = (
            OwnershipEvent(10, "borrow_mut", 100, 1),
            OwnershipEvent(10, "borrow_shared", 101, 1),
            OwnershipEvent(10, "end_borrow", 100),
            OwnershipEvent(10, "drop"),
        )
        with self.assertRaisesRegex(SemanticObligationError, "conflicts with an active mutable"):
            analyze_semantic_obligations(self.contract(ownership_events=events))

    def test_borrowed_access_obeys_shared_and_mutable_permissions(self):
        valid = (
            OwnershipEvent(10, "borrow_shared", 100, 1),
            OwnershipEvent(10, "borrow_read", 100),
            OwnershipEvent(10, "end_borrow", 100),
            OwnershipEvent(10, "borrow_mut", 101, 1),
            OwnershipEvent(10, "borrow_read", 101),
            OwnershipEvent(10, "borrow_write", 101),
            OwnershipEvent(10, "end_borrow", 101),
            OwnershipEvent(10, "drop"),
        )
        analyze_semantic_obligations(self.contract(ownership_events=valid))
        invalid = (
            OwnershipEvent(10, "borrow_shared", 100, 1),
            OwnershipEvent(10, "borrow_write", 100),
            OwnershipEvent(10, "end_borrow", 100),
            OwnershipEvent(10, "drop"),
        )
        with self.assertRaisesRegex(SemanticObligationError, "requires an exclusive mutable"):
            analyze_semantic_obligations(self.contract(ownership_events=invalid))

    def test_malformed_target_and_ownership_operations_have_stable_errors(self):
        malformed_size = TargetABI("x86_64-unknown-linux-gnu", 8.0, 8, "dabi64")
        with self.assertRaisesRegex(SemanticObligationError, "RPR-SEM-0001"):
            analyze_semantic_obligations(self.contract(target=malformed_size))
        malformed_operation = OwnershipEvent(10, ["read"])
        with self.assertRaisesRegex(SemanticObligationError, "RPR-SEM-0009"):
            analyze_semantic_obligations(self.contract(ownership_events=(malformed_operation,)))

    def test_use_after_move_and_unbalanced_borrow_are_rejected(self):
        with self.assertRaisesRegex(SemanticObligationError, "used after moved"):
            analyze_semantic_obligations(self.contract(ownership_events=(
                OwnershipEvent(10, "move"), OwnershipEvent(10, "read"),
            )))
        with self.assertRaisesRegex(SemanticObligationError, "is not ended"):
            analyze_semantic_obligations(self.contract(ownership_events=(
                OwnershipEvent(10, "borrow_shared", 100, 1),
            )))

    def test_borrowed_resources_cannot_be_moved_or_dropped(self):
        contract = self.contract(
            resources=(Resource(10, 0, "borrowed", False),),
            ownership_events=(OwnershipEvent(10, "move"),),
        )
        with self.assertRaisesRegex(SemanticObligationError, "borrowed resource cannot be moved"):
            analyze_semantic_obligations(contract)

    def test_shared_borrowed_resource_cannot_write_or_create_mutable_reborrow(self):
        for event in (
            OwnershipEvent(10, "write"),
            OwnershipEvent(10, "borrow_mut", 100, 1),
        ):
            contract = self.contract(
                resources=(Resource(10, 0, "borrowed", False, False),),
                ownership_events=(event,),
            )
            with self.assertRaisesRegex(SemanticObligationError, "shared borrowed resource"):
                analyze_semantic_obligations(contract)

        mutable_borrowed = self.contract(
            resources=(Resource(10, 0, "borrowed", False, True),),
            ownership_events=(
                OwnershipEvent(10, "borrow_mut", 101, 1),
                OwnershipEvent(10, "borrow_write", 101),
                OwnershipEvent(10, "end_borrow", 101),
            ),
        )
        analyze_semantic_obligations(mutable_borrowed)

    def test_borrow_scope_must_be_nested_and_owned_resources_must_be_consumed(self):
        wrong_scope = self.contract(ownership_events=(
            OwnershipEvent(10, "borrow_shared", 100, 2),
            OwnershipEvent(10, "end_borrow", 100),
            OwnershipEvent(10, "drop"),
        ))
        with self.assertRaisesRegex(SemanticObligationError, "nested inside"):
            analyze_semantic_obligations(wrong_scope)
        unconsumed = self.contract(ownership_events=(OwnershipEvent(10, "read"),))
        with self.assertRaisesRegex(SemanticObligationError, "must be moved or dropped"):
            analyze_semantic_obligations(unconsumed)

    def test_region_cycles_and_duplicate_borrow_ids_are_rejected(self):
        with self.assertRaisesRegex(SemanticObligationError, "cycle"):
            analyze_semantic_obligations(self.contract(regions=(MemoryRegion(0, 1), MemoryRegion(1, 0))))
        with self.assertRaisesRegex(SemanticObligationError, "never be reused"):
            analyze_semantic_obligations(self.contract(ownership_events=(
                OwnershipEvent(10, "borrow_shared", 100, 1),
                OwnershipEvent(10, "end_borrow", 100),
                OwnershipEvent(10, "borrow_shared", 100, 1),
                OwnershipEvent(10, "end_borrow", 100),
                OwnershipEvent(10, "drop"),
            )))


if __name__ == "__main__":
    unittest.main()
