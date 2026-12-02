import unittest

from reaper.semantic_graph import SemanticGraph, SemanticNode
from reaper.semantic_impact import plan_invalidation


def graph_with_chain():
    source = SemanticNode.create("literal", (), "i64", literal=1)
    middle = SemanticNode.create("add", ("i64",), "i64")
    leaf = SemanticNode.create("multiply", ("i64",), "i64")
    other = SemanticNode.create("literal", (), "i64", literal=7)
    graph = SemanticGraph().add_node(source).add_node(middle).add_node(leaf).add_node(other)
    graph = graph.connect(source.content_id, middle.content_id, 0)
    graph = graph.connect(middle.content_id, leaf.content_id, 0)
    return graph, source, middle, leaf, other


class SemanticImpactTests(unittest.TestCase):
    def test_transitive_dependents_are_returned_in_topological_order(self):
        graph, source, middle, leaf, other = graph_with_chain()

        report = plan_invalidation(graph, [source.content_id])

        self.assertEqual(report["schema"], "reaper.semantic-impact.v1")
        self.assertEqual(report["changed_nodes"], [source.content_id])
        self.assertEqual(report["invalidated_nodes"], [middle.content_id, leaf.content_id])
        self.assertEqual(report["impact_depth"][middle.content_id], 1)
        self.assertEqual(report["impact_depth"][leaf.content_id], 2)
        self.assertNotIn(other.content_id, report["invalidated_nodes"])
        self.assertEqual(report["execution"], "analysis_only")

    def test_multiple_changed_roots_are_deduplicated_from_the_frontier(self):
        graph, source, middle, leaf, other = graph_with_chain()

        report = plan_invalidation(graph, [source.content_id, middle.content_id])

        self.assertEqual(report["invalidated_nodes"], [leaf.content_id])
        self.assertEqual(report["impact_depth"][leaf.content_id], 1)

    def test_empty_change_set_is_a_valid_noop(self):
        graph, *_ = graph_with_chain()

        report = plan_invalidation(graph, [])

        self.assertEqual(report["invalidated_nodes"], [])
        self.assertEqual(report["invalidated_count"], 0)

    def test_unknown_duplicate_and_text_inputs_are_rejected(self):
        graph, source, *_ = graph_with_chain()

        with self.assertRaisesRegex(ValueError, "not present"):
            plan_invalidation(graph, ["missing"])
        with self.assertRaisesRegex(ValueError, "unique"):
            plan_invalidation(graph, [source.content_id, source.content_id])
        with self.assertRaisesRegex(TypeError, "list or tuple"):
            plan_invalidation(graph, source.content_id)


if __name__ == "__main__":
    unittest.main()
