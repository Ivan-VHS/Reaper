import unittest

from reaper.semantic_graph import SemanticGraph, SemanticNode


class DependencyPlanningTests(unittest.TestCase):
    def setUp(self):
        self.left = SemanticNode.create("literal", (), "i64", literal=2, label="left")
        self.right = SemanticNode.create("literal", (), "i64", literal=3, label="right")
        self.total = SemanticNode.create("add", ("i64", "i64"), "i64", label="total")
        self.scaled = SemanticNode.create("multiply", ("i64",), "i64", literal=10, label="scaled")
        self.unrelated = SemanticNode.create("literal", (), "i64", literal=99, label="unrelated")

        graph = SemanticGraph()
        for node in (self.left, self.right, self.total, self.scaled, self.unrelated):
            graph = graph.add_node(node)
        graph = graph.connect(self.left.content_id, self.total.content_id, 0)
        graph = graph.connect(self.right.content_id, self.total.content_id, 1)
        self.graph = graph.connect(self.total.content_id, self.scaled.content_id, 0)

    def test_topological_order_is_deterministic_and_dependency_first(self):
        first = self.graph.topological_order()
        second = self.graph.topological_order()

        self.assertEqual(first, second)
        self.assertEqual(set(first), {
            self.left.content_id,
            self.right.content_id,
            self.total.content_id,
            self.scaled.content_id,
            self.unrelated.content_id,
        })
        self.assertLess(first.index(self.left.content_id), first.index(self.total.content_id))
        self.assertLess(first.index(self.right.content_id), first.index(self.total.content_id))
        self.assertLess(first.index(self.total.content_id), first.index(self.scaled.content_id))

    def test_execution_layers_expose_ready_nodes_without_running_them(self):
        layers = self.graph.execution_layers()

        self.assertEqual(layers, self.graph.execution_layers())
        self.assertEqual(set(layers[0]), {
            self.left.content_id,
            self.right.content_id,
            self.unrelated.content_id,
        })
        self.assertEqual(layers[1], (self.total.content_id,))
        self.assertEqual(layers[2], (self.scaled.content_id,))

    def test_dependents_returns_transitive_downstream_nodes(self):
        dependents = self.graph.dependents(self.left.content_id)

        self.assertEqual(dependents, (
            self.total.content_id,
            self.scaled.content_id,
        ))
        self.assertNotIn(self.left.content_id, dependents)
        self.assertNotIn(self.unrelated.content_id, dependents)

    def test_explain_returns_only_the_target_provenance_cone(self):
        explanation = self.graph.explain(self.scaled.content_id)

        self.assertEqual(explanation["schema"], "reaper.semantic-explanation/v1")
        self.assertEqual(explanation["root"], self.scaled.content_id)
        self.assertEqual(
            {node["id"] for node in explanation["nodes"]},
            {
                self.left.content_id,
                self.right.content_id,
                self.total.content_id,
                self.scaled.content_id,
            },
        )
        self.assertEqual(len(explanation["edges"]), 3)
        edge_ids = [edge["id"] for edge in explanation["edges"]]
        self.assertEqual(len(edge_ids), len(set(edge_ids)))
        self.assertTrue(all(len(edge_id) == 64 for edge_id in edge_ids))
        self.assertNotIn(
            self.unrelated.content_id,
            {node["id"] for node in explanation["nodes"]},
        )

    def test_unknown_roots_are_rejected(self):
        with self.assertRaisesRegex(KeyError, "unknown semantic node"):
            self.graph.explain("missing")
        with self.assertRaisesRegex(KeyError, "unknown semantic node"):
            self.graph.dependents("missing")


if __name__ == "__main__":
    unittest.main()
