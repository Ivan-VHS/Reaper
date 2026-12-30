from __future__ import annotations

from dataclasses import replace
import unittest

from reaper.web_typed_ui_ir import (
    TypedUIIRVerificationError,
    verify_typed_ui_ir,
)
from tools.lower_web_plan import lower_plan_artifacts


def sample_plan() -> list[object]:
    return [
        "reaper.web.render-plan.v1",
        "typed-ui-fixture",
        [
            ["set_global_style", [["surface", "canvas"]]],
            ["create_node", "root", "screen"],
            ["create_node", "button", "button"],
            ["set_property", "button", "label", "Run"],
            ["bind_event", "button", "click", "run_action"],
            ["append_child", "root", "button"],
            ["bind_signal", "query", "button", "value"],
            ["register_route", "/", "root"],
        ],
        [["query", 0, "initial", [], []]],
        [["reaper.web.binding.v1", "query", "button", "value"]],
        [["reaper.web.route.v1", "/", "root"]],
    ]


class TypedWebIRTests(unittest.TestCase):
    def test_builds_immutable_versioned_ir_from_reaper_plan(self) -> None:
        source, ir = lower_plan_artifacts(sample_plan(), "a" * 64)
        verify_typed_ui_ir(ir)
        self.assertIn("reaper_web_app_plan_build", source)
        self.assertEqual(ir.schema, "reaper.web.typed-ui-ir.v1")
        self.assertEqual(ir.version, 1)
        self.assertEqual(ir.application_id, "typed-ui-fixture")
        self.assertEqual(ir.nodes[0].role, "screen")
        self.assertEqual(ir.nodes[1].events[0].handler_name, "run_action")
        self.assertGreater(ir.nodes[1].events[0].handler_id, 0)
        self.assertEqual(ir.signals[0].initial_value.kind, "text")
        self.assertEqual(ir.bindings[0].property_name, "value")
        self.assertEqual(ir.routes[0].path, "/")

    def test_signal_ir_preserves_nested_typed_values(self) -> None:
        plan = sample_plan()
        plan[3] = [["query", 0, ["initial", 7, True], [], []]]
        _, ir = lower_plan_artifacts(plan, "e" * 64)
        initial = ir.signals[0].initial_value
        self.assertEqual(initial.kind, "list")
        self.assertEqual([item.kind for item in initial.value], ["text", "integer", "boolean"])

    def test_signal_ir_preserves_nested_typed_values(self) -> None:
        plan = sample_plan()
        plan[3] = [["query", 0, ["initial", 7, True], [], []]]
        _, ir = lower_plan_artifacts(plan, "e" * 64)
        initial = ir.signals[0].initial_value
        self.assertEqual(initial.kind, "list")
        self.assertEqual([item.kind for item in initial.value], ["text", "integer", "boolean"])

    def test_verifier_rejects_duplicate_node_ids(self) -> None:
        _, ir = lower_plan_artifacts(sample_plan(), "b" * 64)
        invalid = replace(ir, nodes=(ir.nodes[0], replace(ir.nodes[1], node_id=ir.nodes[0].node_id)))
        with self.assertRaises(TypedUIIRVerificationError):
            verify_typed_ui_ir(invalid)

    def test_verifier_rejects_unknown_signal_binding(self) -> None:
        _, ir = lower_plan_artifacts(sample_plan(), "c" * 64)
        invalid = replace(ir, bindings=(replace(ir.bindings[0], signal_id="missing"),))
        with self.assertRaises(TypedUIIRVerificationError):
            verify_typed_ui_ir(invalid)

    def test_verifier_rejects_unknown_route_node(self) -> None:
        _, ir = lower_plan_artifacts(sample_plan(), "d" * 64)
        invalid = replace(ir, routes=(replace(ir.routes[0], node_name="absent"),))
        with self.assertRaises(TypedUIIRVerificationError):
            verify_typed_ui_ir(invalid)


if __name__ == "__main__":
    unittest.main()
