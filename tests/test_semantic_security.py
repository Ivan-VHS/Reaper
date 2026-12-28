from __future__ import annotations

import dataclasses
import unittest

from reaper.capabilities import CapabilityAuthority, CapabilityDenied, CapabilityRequest
from reaper.semantic_security import (
    AffineCapabilityError,
    AffineCapabilityLedger,
    CapabilityUse,
    EffectRow,
    EffectRowError,
    EffectRowSolver,
    TypeConstraintError,
    TypeConstraintSolver,
    TypeEquation,
    analyze_source,
    build_native_gate_config,
    capability_mask,
    effect_mask,
)


class TypeConstraintTests(unittest.TestCase):
    def test_solves_nested_generic_constraints_deterministically(self):
        solver = TypeConstraintSolver({"T", "U"})
        result = solver.solve([
            TypeEquation("List<T>", "List<Int>", "list element"),
            TypeEquation("Map<Text, U>", "Map<Text, Result<Int, Text>>", "map value"),
        ])
        self.assertEqual(result.as_dict(), {"T": "Int", "U": "Result<Int, Text>"})

    def test_occurs_check_rejects_recursive_type(self):
        with self.assertRaises(TypeConstraintError) as caught:
            TypeConstraintSolver({"T"}).solve([TypeEquation("T", "List<T>")])
        self.assertEqual(caught.exception.code, "RPR-TS0002")

    def test_incompatible_constructors_and_reference_qualifiers_fail_closed(self):
        with self.assertRaises(TypeConstraintError):
            TypeConstraintSolver({"T"}).solve([TypeEquation("List<T>", "Map<Text, Int>")])
        with self.assertRaises(TypeConstraintError):
            TypeConstraintSolver({"T"}).solve([TypeEquation("&T", "&mut Int")])
        borrowed = TypeConstraintSolver({"T"}).solve([TypeEquation("&T", "&Int")])
        self.assertEqual(borrowed.as_dict(), {"T": "Int"})

    def test_unknown_type_does_not_become_an_inferred_variable(self):
        with self.assertRaises(TypeConstraintError):
            TypeConstraintSolver({"T"}).solve([TypeEquation("T", "UnregisteredType")])


class EffectRowTests(unittest.TestCase):
    def test_open_declared_row_absorbs_required_effects(self):
        solver = EffectRowSolver()
        solver.require_subset(
            EffectRow(("filesystem", "console")),
            EffectRow(("console",), "E"),
            subject="load",
        )
        self.assertEqual(solver.bindings, (("E", ("filesystem",)),))

    def test_closed_row_rejects_missing_effect(self):
        with self.assertRaises(EffectRowError) as caught:
            EffectRowSolver().require_subset(
                EffectRow(("filesystem",)),
                EffectRow(("console",)),
                subject="load",
            )
        self.assertEqual(caught.exception.code, "RPR-ER0001")

    def test_incompatible_open_tails_are_not_guessed(self):
        with self.assertRaises(EffectRowError) as caught:
            EffectRowSolver().require_subset(EffectRow((), "A"), EffectRow((), "B"))
        self.assertEqual(caught.exception.code, "RPR-ER0002")

    def test_unknown_or_duplicate_effect_names_are_rejected(self):
        with self.assertRaises(EffectRowError):
            EffectRow(("telepathy",))
        with self.assertRaises(EffectRowError):
            EffectRow(("console", "console"))


class AffineCapabilityTests(unittest.TestCase):
    @staticmethod
    def _issue(authority):
        request = CapabilityRequest.parse({
            "principal": "reaper-plugin:semantic",
            "resource": "compiler/native",
            "actions": ["filesystem-read"],
            "ttl_seconds": 30,
        })
        return authority.issue(request)

    def test_affine_token_authorizes_once(self):
        authority = CapabilityAuthority(secret=b"s" * 32)
        ledger = AffineCapabilityLedger(authority)
        token = self._issue(authority)
        use = CapabilityUse(token, "reaper-plugin:semantic", "compiler/native", "filesystem-read")
        decision = ledger.consume(use)
        self.assertEqual(decision.action, "filesystem-read")
        with self.assertRaises(AffineCapabilityError):
            ledger.consume(use)
        self.assertEqual(ledger.consumed_count, 1)
        authority.close()

    def test_reusable_token_can_be_verified_more_than_once(self):
        authority = CapabilityAuthority(secret=b"r" * 32)
        ledger = AffineCapabilityLedger(authority)
        token = self._issue(authority)
        use = CapabilityUse(token, "reaper-plugin:semantic", "compiler/native", "filesystem-read", affine=False)
        ledger.consume(use)
        ledger.consume(use)
        self.assertEqual(ledger.consumed_count, 0)
        authority.close()

    def test_failed_authorization_does_not_consume_token(self):
        authority = CapabilityAuthority(secret=b"f" * 32)
        ledger = AffineCapabilityLedger(authority)
        token = self._issue(authority)
        bad = CapabilityUse(token, "reaper-plugin:other", "compiler/native", "filesystem-read")
        with self.assertRaises(CapabilityDenied):
            ledger.consume(bad)
        good = CapabilityUse(token, "reaper-plugin:semantic", "compiler/native", "filesystem-read")
        ledger.consume(good)
        self.assertEqual(ledger.consumed_count, 1)
        authority.close()


class UnifiedPipelineTests(unittest.TestCase):
    def test_source_type_effect_ownership_proofs_share_one_report(self):
        source = (
            "craft announce() -> Nothing effects(console) { say(\"ready\") }\n"
            "craft run() -> Nothing effects(console) { announce() }\n"
        )
        report = analyze_source(source)
        self.assertTrue(report.ok, report.as_dict())
        self.assertTrue(report.proof_ir.verify_integrity())
        self.assertEqual(report.proof_ir.verified_mask & 0x7, 0x7)

    def test_effect_row_and_type_solver_failures_are_proof_nodes_and_diagnostics(self):
        report = analyze_source(
            "craft quiet() -> Nothing effects() { say(\"no\") }",
            type_variables=("T",),
            type_equations=(TypeEquation("T", "List<T>"),),
        )
        self.assertFalse(report.ok)
        self.assertIn("RPR-TS0002", [item.code for item in report.diagnostics])
        self.assertTrue(any(node.outcome == "rejected" for node in report.proof_ir.nodes))

    def test_runtime_capability_proof_and_native_mask_bridge(self):
        authority = CapabilityAuthority(secret=b"n" * 32)
        token = AffineCapabilityTests._issue(authority)
        ledger = AffineCapabilityLedger(authority)
        report = analyze_source(
            "craft run() -> Nothing effects(filesystem) { yield nothing }",
            capability_ledger=ledger,
            capability_uses=(
                CapabilityUse(token, "reaper-plugin:semantic", "compiler/native", "filesystem-read"),
            ),
        )
        self.assertTrue(report.ok, report.as_dict())
        self.assertTrue(report.proof_ir.verified_mask & (1 << 3))
        native = build_native_gate_config(
            report,
            declared_effects=("filesystem",),
            granted_effects=("filesystem",),
            granted_capability_actions=("filesystem-read",),
            affine_capability_actions=("filesystem-read",),
        )
        self.assertEqual(native.declared_effects, 1 << 4)
        self.assertEqual(native.affine_capabilities, 1 << 5)
        authority.close()

    def test_proof_ir_digest_detects_tampering(self):
        report = analyze_source("make answer := 42")
        tampered = dataclasses.replace(report.proof_ir, digest="0" * 64)
        self.assertFalse(tampered.verify_integrity())

    def test_native_mask_vocabulary_rejects_unknown_values(self):
        self.assertEqual(effect_mask(("console", "filesystem")), (1 << 2) | (1 << 4))
        self.assertEqual(capability_mask(("filesystem-read",)), 1 << 5)
        with self.assertRaises(ValueError):
            capability_mask(("filesystem-wildcard",))


if __name__ == "__main__":
    unittest.main()
