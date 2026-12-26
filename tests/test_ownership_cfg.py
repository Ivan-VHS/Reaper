from __future__ import annotations

import unittest

from reaper.ownership_cfg import (
    OwnershipBlock,
    OwnershipCFG,
    verify_ownership_cfg,
    verify_ownership_cfg_document,
)
from reaper.semantic_obligations import (
    MemoryRegion,
    OwnershipEvent,
    Resource,
    SemanticObligationError,
    SemanticObligationContract,
    ResourceBudget,
    TargetABI,
    analyze_semantic_obligations,
)


class ControlFlowOwnershipTests(unittest.TestCase):
    def setUp(self):
        self.regions = (MemoryRegion(0), MemoryRegion(1, 0))
        self.linear = (Resource(10, 0, "owned", True),)
        self.affine = (Resource(10, 0, "owned", False),)

    def cfg(self, blocks, *, entry="entry", exits=("exit",)):
        return OwnershipCFG(entry, exits, tuple(blocks))

    def drop(self):
        return OwnershipEvent(10, "drop")

    def test_identical_consumption_on_both_branch_arms_is_valid(self):
        graph = self.cfg((
            OwnershipBlock("entry", (), ("left", "right")),
            OwnershipBlock("left", (self.drop(),), ("join",)),
            OwnershipBlock("right", (self.drop(),), ("join",)),
            OwnershipBlock("join", (), ("exit",)),
            OwnershipBlock("exit"),
        ))
        report = verify_ownership_cfg(self.regions, self.linear, graph)
        self.assertEqual(report.block_count, 5)
        self.assertEqual(report.edge_count, 5)
        self.assertEqual(report.event_count, 2)
        self.assertEqual(report.exit_blocks, ("exit",))

    def test_join_rejects_different_ownership_states(self):
        graph = self.cfg((
            OwnershipBlock("entry", (), ("left", "right")),
            OwnershipBlock("left", (self.drop(),), ("join",)),
            OwnershipBlock("right", (), ("join",)),
            OwnershipBlock("join", (), ("exit",)),
            OwnershipBlock("exit"),
        ))
        with self.assertRaisesRegex(SemanticObligationError, "RPR-SEM-0010.*differs across incoming"):
            verify_ownership_cfg(self.regions, self.linear, graph)

    def test_every_exit_must_consume_linear_resources(self):
        graph = self.cfg((
            OwnershipBlock("entry", (), ("done", "forgotten")),
            OwnershipBlock("done", (self.drop(),)),
            OwnershipBlock("forgotten"),
        ), exits=("done", "forgotten"))
        with self.assertRaisesRegex(SemanticObligationError, "must be moved or dropped on every exit"):
            verify_ownership_cfg(self.regions, self.linear, graph)

    def test_use_after_drop_is_rejected_across_blocks(self):
        graph = self.cfg((
            OwnershipBlock("entry", (self.drop(),), ("again",)),
            OwnershipBlock("again", (self.drop(),), ("exit",)),
            OwnershipBlock("exit"),
        ))
        with self.assertRaisesRegex(SemanticObligationError, "used after dropped"):
            verify_ownership_cfg(self.regions, self.linear, graph)

    def test_active_borrow_cannot_escape_function_exit(self):
        graph = self.cfg((
            OwnershipBlock(
                "entry",
                (OwnershipEvent(10, "borrow_mut", 70, 1),),
                ("exit",),
            ),
            OwnershipBlock("exit"),
        ))
        with self.assertRaisesRegex(SemanticObligationError, "exit has active borrows"):
            verify_ownership_cfg(self.regions, self.linear, graph)

    def test_loop_without_ownership_transition_reaches_fixed_point(self):
        graph = self.cfg((
            OwnershipBlock("entry", (), ("loop",)),
            OwnershipBlock("loop", (), ("loop", "exit")),
            OwnershipBlock("exit", (self.drop(),)),
        ))
        report = verify_ownership_cfg(self.regions, self.linear, graph)
        self.assertEqual(report.reachable_blocks, ("entry", "exit", "loop"))

    def test_loop_cannot_repeat_a_linear_consumption(self):
        graph = self.cfg((
            OwnershipBlock("entry", (), ("loop",)),
            OwnershipBlock("loop", (self.drop(),), ("loop", "exit")),
            OwnershipBlock("exit"),
        ))
        with self.assertRaisesRegex(SemanticObligationError, "differs across incoming"):
            verify_ownership_cfg(self.regions, self.linear, graph)

    def test_affine_resource_may_remain_live_at_exit(self):
        graph = self.cfg((
            OwnershipBlock("entry", (), ("exit",)),
            OwnershipBlock("exit"),
        ))
        report = verify_ownership_cfg(self.regions, self.affine, graph)
        self.assertEqual(report.exit_blocks, ("exit",))

    def test_borrow_can_start_and_end_across_block_boundary(self):
        graph = self.cfg((
            OwnershipBlock(
                "entry",
                (OwnershipEvent(10, "borrow_shared", 71, 1),),
                ("use",),
            ),
            OwnershipBlock(
                "use",
                (
                    OwnershipEvent(10, "borrow_read", 71),
                    OwnershipEvent(10, "end_borrow", 71),
                    self.drop(),
                ),
                ("exit",),
            ),
            OwnershipBlock("exit"),
        ))
        verify_ownership_cfg(self.regions, self.linear, graph)

    def test_unreachable_blocks_are_rejected(self):
        graph = self.cfg((
            OwnershipBlock("entry", (), ("exit",)),
            OwnershipBlock("exit"),
            OwnershipBlock("orphan"),
        ))
        with self.assertRaisesRegex(SemanticObligationError, "unreachable basic block"):
            verify_ownership_cfg(self.regions, self.linear, graph)


    def test_portable_document_is_accepted_by_the_shared_verifier(self):
        document = {
            "schema": "vhs.ownership-cfg.v1",
            "version": "1.0.0",
            "regions": [
                {"region_id": 0, "parent_region_id": None},
                {"region_id": 1, "parent_region_id": 0},
            ],
            "resources": [
                {
                    "resource_id": 10,
                    "region_id": 0,
                    "ownership": "owned",
                    "must_consume": True,
                    "mutable_access": False,
                }
            ],
            "entry_block": "entry",
            "exit_blocks": ["exit"],
            "blocks": [
                {
                    "block_id": "entry",
                    "events": [{"resource_id": 10, "operation": "drop"}],
                    "successors": ["exit"],
                },
                {"block_id": "exit", "events": [], "successors": []},
            ],
        }
        report = verify_ownership_cfg_document(document)
        self.assertEqual(report.event_count, 1)
        self.assertEqual(report.reachable_blocks, ("entry", "exit"))

    def test_portable_document_rejects_unknown_fields(self):
        document = {
            "schema": "vhs.ownership-cfg.v1",
            "version": "1.0.0",
            "regions": [],
            "resources": [],
            "entry_block": "entry",
            "exit_blocks": ["exit"],
            "blocks": [
                {"block_id": "entry", "events": [], "successors": ["exit"], "execute": True},
                {"block_id": "exit", "events": [], "successors": []},
            ],
        }
        with self.assertRaisesRegex(SemanticObligationError, "missing or unknown fields"):
            verify_ownership_cfg_document(document)

    def test_semantic_admission_can_use_cfg_ownership(self):
        contract = SemanticObligationContract(
            target=TargetABI("x86_64-unknown-linux-gnu", 8, 8, "dabi64"),
            granted_effects=(),
            functions=(),
            regions=self.regions,
            resources=self.linear,
            ownership_events=(),
            budget=ResourceBudget(10, 1024, 100, 0),
        )
        graph = self.cfg((
            OwnershipBlock("entry", (self.drop(),), ("exit",)),
            OwnershipBlock("exit"),
        ))
        result = analyze_semantic_obligations(contract, ownership_cfg=graph)
        self.assertEqual(result.required_effects, ())

    def test_semantic_admission_rejects_mixed_ownership_representations(self):
        contract = SemanticObligationContract(
            target=TargetABI("x86_64-unknown-linux-gnu", 8, 8, "dabi64"),
            granted_effects=(),
            functions=(),
            regions=self.regions,
            resources=self.linear,
            ownership_events=(self.drop(),),
            budget=ResourceBudget(10, 1024, 100, 0),
        )
        graph = self.cfg((
            OwnershipBlock("entry", (self.drop(),), ("exit",)),
            OwnershipBlock("exit"),
        ))
        with self.assertRaisesRegex(SemanticObligationError, "use either the linear ownership trace"):
            analyze_semantic_obligations(contract, ownership_cfg=graph)

    def test_duplicate_static_borrow_ids_are_rejected(self):
        graph = self.cfg((
            OwnershipBlock("entry", (), ("left", "right")),
            OwnershipBlock(
                "left",
                (
                    OwnershipEvent(10, "borrow_shared", 71, 1),
                    OwnershipEvent(10, "end_borrow", 71),
                    self.drop(),
                ),
                ("join",),
            ),
            OwnershipBlock(
                "right",
                (
                    OwnershipEvent(10, "borrow_shared", 71, 1),
                    OwnershipEvent(10, "end_borrow", 71),
                    self.drop(),
                ),
                ("join",),
            ),
            OwnershipBlock("join", (), ("exit",)),
            OwnershipBlock("exit"),
        ))
        with self.assertRaisesRegex(SemanticObligationError, "borrow identifiers must be unique"):
            verify_ownership_cfg(self.regions, self.linear, graph)


if __name__ == "__main__":
    unittest.main()
