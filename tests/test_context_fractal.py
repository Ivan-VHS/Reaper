from __future__ import annotations

import unittest

from reaper.context_fractal import (
    ActionEffect,
    ContextAxis,
    ContextDepthError,
    ContextFractalEngine,
    ContextGranularity,
    ContextObjectKind,
    ContextOptions,
    ContextSnapshot,
    InvalidContextError,
    PreviewState,
    StaleContextError,
    StaleContextTargetError,
    UnavailableActionError,
)


class ContextFractalTests(unittest.TestCase):
    def setUp(self) -> None:
        self.engine = ContextFractalEngine()

    def test_root_has_four_ordered_axes_and_exactly_two_levels(self) -> None:
        session = self.engine.build(
            ContextSnapshot("paragraph-1", ContextObjectKind.TEXT, selected_text="A short paragraph.")
        )
        self.assertEqual(
            [axis.axis for axis in session.root.axes],
            [ContextAxis.ACTION, ContextAxis.RELATIONS, ContextAxis.TRANSFORM, ContextAxis.STATE],
        )
        self.assertEqual(session.root.depth, 1)
        self.assertEqual(session.root.max_depth, 2)
        micro = self.engine.expand(session, ContextAxis.RELATIONS)
        self.assertEqual(micro.depth, 2)
        self.assertTrue(micro.terminal)
        self.assertEqual(micro.max_depth, 2)

    def test_word_context_gets_word_level_micro_actions(self) -> None:
        session = self.engine.build(
            ContextSnapshot("word-1", "text", selected_text="resilient")
        )
        self.assertEqual(session.root.granularity, ContextGranularity.WORD)
        micro = self.engine.expand(session, ContextAxis.TRANSFORM)
        self.assertIn("suggest_synonyms", {action.action_id for action in micro.actions})
        self.assertIn("change_register", {action.action_id for action in micro.actions})
        self.assertNotIn("condense_text", {action.action_id for action in micro.actions})

    def test_block_context_gets_block_level_actions(self) -> None:
        text = "First idea, with detail.\nSecond idea, with evidence.\nThird idea, with a conclusion."
        session = self.engine.build(ContextSnapshot("block-1", "text", selected_text=text))
        self.assertEqual(session.root.granularity, ContextGranularity.BLOCK)
        micro = self.engine.expand(session, ContextAxis.TRANSFORM)
        self.assertIn("condense_text", {action.action_id for action in micro.actions})
        self.assertIn("split_into_points", {action.action_id for action in micro.actions})

    def test_preview_uses_supplied_local_counters_without_running_action(self) -> None:
        session = self.engine.build(
            ContextSnapshot(
                "paragraph-2",
                "text",
                selected_text="Claim one. Claim two.",
                relation_index_ready=True,
                relation_match_count=3,
                source_index_ready=True,
                source_count=2,
            )
        )
        relations = self.engine.expand(session, ContextAxis.RELATIONS)
        matches = next(action for action in relations.actions if action.action_id == "find_mentions")
        sources = next(action for action in relations.actions if action.action_id == "show_sources")
        self.assertEqual(matches.preview.state, PreviewState.READY)
        self.assertEqual(dict(matches.preview.values)["match_count"], 3)
        self.assertEqual(dict(sources.preview.values)["source_count"], 2)
        self.assertEqual(session.snapshot.selected_text, "Claim one. Claim two.")
        self.assertNotIn("Claim one", str(session.root.to_dict()))

    def test_missing_index_disables_relation_action_with_reason(self) -> None:
        session = self.engine.build(ContextSnapshot("text-3", "text", selected_text="A statement."))
        micro = self.engine.expand(session, ContextAxis.RELATIONS)
        action = next(item for item in micro.actions if item.action_id == "find_mentions")
        self.assertFalse(action.enabled)
        self.assertEqual(action.disabled_reason, "missing_relations_index")
        self.assertEqual(action.preview.state, PreviewState.UNAVAILABLE)
        with self.assertRaises(UnavailableActionError):
            self.engine.resolve(session, micro, "find_mentions", current_document_version=0, current_object_id="text-3")

    def test_stale_document_version_is_rejected(self) -> None:
        session = self.engine.build(ContextSnapshot("text-4", "text", document_version=7, selected_text="A sentence."))
        micro = self.engine.expand(session, ContextAxis.TRANSFORM)
        with self.assertRaises(StaleContextError) as raised:
            self.engine.resolve(session, micro, "condense_text", current_document_version=8, current_object_id="text-4")
        self.assertEqual(raised.exception.expected_version, 7)
        self.assertEqual(raised.exception.actual_version, 8)

    def test_stale_selection_target_is_rejected_without_document_edit(self) -> None:
        session = self.engine.build(
            ContextSnapshot("selected-range-1", "text", document_version=12, selected_text="Original range")
        )
        micro = self.engine.expand(session, ContextAxis.TRANSFORM)
        with self.assertRaises(StaleContextTargetError):
            self.engine.resolve(
                session,
                micro,
                "suggest_synonyms",
                current_document_version=12,
                current_object_id="different-range-2",
            )

    def test_transform_resolves_to_confirmation_intent_not_execution(self) -> None:
        session = self.engine.build(ContextSnapshot("text-5", "text", document_version=2, selected_text="A paragraph to refine."))
        micro = self.engine.expand(session, ContextAxis.TRANSFORM)
        intent = self.engine.resolve(session, micro, "condense_text", current_document_version=2, current_object_id="text-5")
        self.assertEqual(intent.effect, ActionEffect.TRANSFORM)
        self.assertTrue(intent.requires_confirmation)
        self.assertEqual(intent.expected_document_version, 2)
        self.assertTrue(intent.idempotency_key)
        self.assertEqual(intent.action_id, "condense_text")

    def test_non_editable_context_disables_transformations(self) -> None:
        session = self.engine.build(
            ContextSnapshot("readonly-1", "text", selected_text="Read only text", editable=False)
        )
        micro = self.engine.expand(session, ContextAxis.TRANSFORM)
        self.assertTrue(micro.actions)
        self.assertTrue(all(not action.enabled for action in micro.actions))
        self.assertTrue(all(action.disabled_reason == "object_not_editable" for action in micro.actions))

    def test_external_effect_requires_host_capability(self) -> None:
        snapshot = ContextSnapshot("sales-q1", "table_column", row_count=120, null_count=4, distinct_count=93)
        external_policy = frozenset({
            ActionEffect.INSPECT, ActionEffect.TRANSFORM, ActionEffect.STATE, ActionEffect.EXTERNAL
        })
        blocked_options = ContextOptions(allowed_effects=external_policy)
        blocked = self.engine.expand(self.engine.build(snapshot, blocked_options), ContextAxis.TRANSFORM)
        export = next(action for action in blocked.actions if action.action_id == "export_column")
        self.assertFalse(export.enabled)
        self.assertEqual(export.disabled_reason, "missing_host_capability")

        options = ContextOptions(
            allowed_effects=external_policy,
            granted_capabilities=frozenset({"filesystem.write"}),
        )
        allowed = self.engine.expand(self.engine.build(snapshot, options), ContextAxis.TRANSFORM)
        export = next(action for action in allowed.actions if action.action_id == "export_column")
        self.assertTrue(export.enabled)
        self.assertTrue(export.requires_confirmation)
        self.assertEqual(export.required_capabilities, ("filesystem.write",))

    def test_resolver_rejects_forged_micro_scene(self) -> None:
        from dataclasses import replace
        session = self.engine.build(ContextSnapshot("forged-1", "text", selected_text="A sentence."))
        micro = self.engine.expand(session, ContextAxis.ACTION)
        forged = replace(micro, actions=())
        with self.assertRaises(InvalidContextError):
            self.engine.resolve(session, forged, "inspect_selection", current_document_version=0, current_object_id="forged-1")

    def test_external_effect_is_denied_by_default(self) -> None:
        snapshot = ContextSnapshot("sales-q2", "table_column", row_count=4, distinct_count=4)
        micro = self.engine.expand(self.engine.build(snapshot), ContextAxis.TRANSFORM)
        export = next(action for action in micro.actions if action.action_id == "export_column")
        self.assertFalse(export.enabled)
        self.assertEqual(export.disabled_reason, "effect_not_allowed")

    def test_table_column_preview_contains_profile_counts(self) -> None:
        snapshot = ContextSnapshot(
            "sales-q1", "table_column", row_count=120, null_count=4, distinct_count=93
        )
        session = self.engine.build(snapshot)
        micro = self.engine.expand(session, ContextAxis.ACTION)
        statistics = next(action for action in micro.actions if action.action_id == "column_statistics")
        self.assertEqual(dict(statistics.preview.values), {
            "row_count": 120,
            "null_count": 4,
            "distinct_count": 93,
        })

    def test_action_intent_is_deterministic_for_same_context_version(self) -> None:
        snapshot = ContextSnapshot("code-1", "code", document_version=4, selected_text="value + 1")
        session_a = self.engine.build(snapshot)
        session_b = self.engine.build(snapshot)
        micro_a = self.engine.expand(session_a, ContextAxis.ACTION)
        micro_b = self.engine.expand(session_b, ContextAxis.ACTION)
        action_a = micro_a.actions[0]
        action_b = micro_b.actions[0]
        intent_a = self.engine.resolve(session_a, micro_a, action_a.action_id, current_document_version=4, current_object_id="code-1")
        intent_b = self.engine.resolve(session_b, micro_b, action_b.action_id, current_document_version=4, current_object_id="code-1")
        self.assertEqual(intent_a.intent_id, intent_b.intent_id)
        self.assertEqual(intent_a.idempotency_key, intent_b.idempotency_key)

    def test_second_level_cannot_be_expanded_again(self) -> None:
        session = self.engine.build(ContextSnapshot("generic-1", "generic"))
        micro = self.engine.expand(session, ContextAxis.ACTION)
        self.assertEqual(micro.depth, 2)
        with self.assertRaises(ContextDepthError):
            self.engine.expand(micro, ContextAxis.ACTION)

    def test_invalid_inputs_and_counter_bounds_are_rejected(self) -> None:
        with self.assertRaises(InvalidContextError):
            ContextSnapshot("", "text")
        with self.assertRaises(InvalidContextError):
            ContextSnapshot("x", "unknown-kind")
        with self.assertRaises(InvalidContextError):
            ContextSnapshot("x", "text", document_version=-1)
        with self.assertRaises(InvalidContextError):
            ContextSnapshot("x", "text", row_count=1, null_count=2)
        with self.assertRaises(InvalidContextError):
            ContextSnapshot("x", "text", selected_text="x" * 16_385)

    def test_scene_serialization_is_stable_and_does_not_leak_selection_text(self) -> None:
        snapshot = ContextSnapshot("text-6", "text", selected_text="private selected words")
        first = self.engine.build(snapshot).root.to_dict()
        second = self.engine.build(snapshot).root.to_dict()
        self.assertEqual(first, second)
        self.assertNotIn("selected_text", first)
        self.assertNotIn("private selected words", str(first))
        self.assertEqual(first["schema_version"], "1.0")


if __name__ == "__main__":
    unittest.main()
