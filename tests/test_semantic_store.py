from __future__ import annotations

import sqlite3
import tempfile
import unittest
from pathlib import Path

from reaper.semantic_graph import SemanticGraph, SemanticNode
from reaper.semantic_store import (
    SemanticGraphStore,
    SemanticRevisionConflict,
    SemanticStoreError,
)


def make_graph(source_value: int = 1, *, label_suffix: str = "") -> tuple[SemanticGraph, str, str]:
    source = SemanticNode.create(
        "literal", (), "i64", literal=source_value, label=f"source{label_suffix}"
    )
    middle = SemanticNode.create(
        "transform", ("i64",), "i64", literal=10, label=f"middle{label_suffix}"
    )
    leaf = SemanticNode.create(
        "scale", ("i64",), "i64", literal=2, label=f"leaf{label_suffix}"
    )
    graph = SemanticGraph().add_node(source).add_node(middle).add_node(leaf)
    graph = graph.connect(source.content_id, middle.content_id, 0)
    graph = graph.connect(middle.content_id, leaf.content_id, 0)
    return graph, source.content_id, middle.content_id


class SemanticGraphStoreTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.database_path = Path(self.temporary.name) / "semantic.sqlite3"
        self.store = SemanticGraphStore(self.database_path)

    def tearDown(self) -> None:
        self.temporary.cleanup()

    def test_commit_load_history_and_verify(self) -> None:
        graph, _source_id, _middle_id = make_graph()
        committed = self.store.commit(
            "module:audio/main.rpr",
            "a" * 64,
            graph,
            expected_revision=0,
        )

        reopened = SemanticGraphStore(self.database_path)
        loaded = reopened.load("module:audio/main.rpr")
        self.assertIsNotNone(loaded)
        assert loaded is not None
        self.assertEqual(loaded.snapshot_id, committed.snapshot_id)
        self.assertEqual(loaded.graph.to_dict(), graph.to_dict())
        self.assertEqual([item.revision for item in reopened.history("module:audio/main.rpr")], [1])
        self.assertEqual(
            reopened.verify(),
            {
                "schema": "reaper.semantic-store-verification/v1",
                "integrity_check": "ok",
                "source_count": 1,
                "snapshot_count": 1,
                "head_count": 1,
            },
        )

    def test_stale_revision_is_rejected_without_mutating_head(self) -> None:
        graph, *_ = make_graph()
        first = self.store.commit("module:stale", "b" * 64, graph, expected_revision=0)

        with self.assertRaises(SemanticRevisionConflict) as captured:
            self.store.commit("module:stale", "c" * 64, graph, expected_revision=0)

        self.assertEqual(captured.exception.expected_revision, 0)
        self.assertEqual(captured.exception.actual_revision, 1)
        self.assertEqual(self.store.load("module:stale").snapshot_id, first.snapshot_id)
        self.assertEqual(len(self.store.history("module:stale")), 1)

    def test_identical_commit_is_idempotent(self) -> None:
        graph, *_ = make_graph()
        first = self.store.commit("module:noop", "d" * 64, graph, expected_revision=0)
        repeated = self.store.commit("module:noop", "d" * 64, graph, expected_revision=1)

        self.assertEqual(repeated.snapshot_id, first.snapshot_id)
        self.assertEqual(repeated.revision, 1)
        self.assertEqual(len(self.store.history("module:noop")), 1)

    def test_semantic_change_invalidates_downstream_nodes(self) -> None:
        old_graph, old_source, middle = make_graph(1)
        first = self.store.commit("module:impact", "e" * 64, old_graph, expected_revision=0)
        new_graph, new_source, _ = make_graph(2)
        second = self.store.commit("module:impact", "f" * 64, new_graph, expected_revision=1)

        self.assertEqual(second.parent_snapshot_id, first.snapshot_id)
        self.assertIn(old_source, second.invalidation["changed_nodes"])
        self.assertIn(new_source, second.invalidation["changed_nodes"])
        self.assertIn(middle, second.invalidation["changed_nodes"])
        scale = next(node.content_id for node in new_graph.nodes if node.operation == "scale")
        self.assertEqual(
            second.invalidation["invalidated_nodes"],
            [node_id for node_id in new_graph.topological_order() if node_id == scale],
        )
        self.assertEqual(second.invalidation["execution"], "analysis_only")

    def test_explicit_invalidation_is_not_collapsed_into_a_noop(self) -> None:
        graph, source_id, middle_id = make_graph(6)
        first = self.store.commit("module:forced-impact", "9" * 64, graph, expected_revision=0)

        second = self.store.commit(
            "module:forced-impact",
            "9" * 64,
            graph,
            expected_revision=1,
            changed_node_ids=[source_id],
        )

        self.assertEqual(second.revision, 2)
        self.assertEqual(second.parent_snapshot_id, first.snapshot_id)
        self.assertIn(middle_id, second.invalidation["invalidated_nodes"])
        self.assertEqual(second.invalidation["execution"], "analysis_only")

    def test_label_only_edit_preserves_node_identity_and_invalidates_nothing(self) -> None:
        graph, *_ = make_graph(5)
        first = self.store.commit("module:labels", "1" * 64, graph, expected_revision=0)
        renamed = SemanticGraph(
            tuple(node.rename(f"renamed:{node.label}") for node in graph.nodes),
            graph.edges,
        )
        second = self.store.commit("module:labels", "2" * 64, renamed, expected_revision=1)

        self.assertNotEqual(first.graph_sha256, second.graph_sha256)
        self.assertEqual(
            {node.content_id for node in graph.nodes},
            {node.content_id for node in renamed.nodes},
        )
        self.assertEqual(second.invalidation["changed_nodes"], [])
        self.assertEqual(second.invalidation["invalidated_nodes"], [])

    def test_time_travel_loads_parent_snapshot(self) -> None:
        first_graph, *_ = make_graph(3)
        first = self.store.commit("module:history", "3" * 64, first_graph, expected_revision=0)
        second_graph, *_ = make_graph(4)
        self.store.commit("module:history", "4" * 64, second_graph, expected_revision=1)

        historical = self.store.load_snapshot(first.snapshot_id)
        self.assertIsNotNone(historical)
        assert historical is not None
        self.assertEqual(historical.revision, 1)
        self.assertEqual(historical.graph.to_dict(), first_graph.to_dict())
        self.assertEqual(self.store.load("module:history").revision, 2)

    def test_rejected_change_set_rolls_back_transaction(self) -> None:
        graph, *_ = make_graph()
        self.store.commit("module:rollback", "5" * 64, graph, expected_revision=0)

        with self.assertRaisesRegex(ValueError, "not present"):
            self.store.commit(
                "module:rollback",
                "6" * 64,
                graph,
                expected_revision=1,
                changed_node_ids=["missing-node"],
            )

        self.assertEqual(self.store.load("module:rollback").revision, 1)
        self.assertEqual(len(self.store.history("module:rollback")), 1)

    def test_corrupted_snapshot_payload_is_rejected(self) -> None:
        graph, *_ = make_graph()
        committed = self.store.commit("module:corrupt", "7" * 64, graph, expected_revision=0)
        with sqlite3.connect(self.database_path) as connection:
            connection.execute(
                "UPDATE semantic_snapshots SET graph_json = ? WHERE snapshot_id = ?",
                ("{}", committed.snapshot_id),
            )

        with self.assertRaisesRegex(SemanticStoreError, "integrity validation"):
            self.store.load("module:corrupt")

    def test_invalid_revision_digest_and_ephemeral_database_are_rejected(self) -> None:
        graph, *_ = make_graph()
        with self.assertRaisesRegex(ValueError, "non-negative integer"):
            self.store.commit("module:bad-revision", "8" * 64, graph, expected_revision=True)
        with self.assertRaisesRegex(ValueError, "64 hexadecimal"):
            self.store.commit("module:bad-digest", "not-a-digest", graph, expected_revision=0)
        with self.assertRaisesRegex(ValueError, "durable filesystem"):
            SemanticGraphStore(":memory:")


if __name__ == "__main__":
    unittest.main()
