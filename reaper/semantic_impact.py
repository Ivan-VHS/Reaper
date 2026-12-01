"""Deterministic invalidation planning for typed Reaper semantic graphs.

This is an analysis sidecar: it never executes nodes or mutates the graph.
"""
from __future__ import annotations

from collections import deque
import hashlib
import heapq
import json
from collections.abc import Sequence
from typing import Any

from .semantic_graph import SemanticGraph


def plan_invalidation(
    graph: SemanticGraph,
    changed_node_ids: Sequence[str],
) -> dict[str, Any]:
    """Return the transitive downstream nodes to invalidate after a change.

    The returned order is a stable topological order. Changed nodes are
    reported separately and are not repeated in the invalidation list.
    """
    if not isinstance(graph, SemanticGraph):
        raise TypeError("graph must be a SemanticGraph")
    if isinstance(changed_node_ids, (str, bytes)) or not isinstance(
        changed_node_ids, (list, tuple)
    ):
        raise TypeError("changed_node_ids must be a list or tuple of node IDs")

    graph.validate()
    changed = list(changed_node_ids)
    if any(not isinstance(node_id, str) or not node_id for node_id in changed):
        raise ValueError("changed node IDs must be non-empty strings")
    if len(set(changed)) != len(changed):
        raise ValueError("changed node IDs must be unique")

    by_id = {node.content_id: node for node in graph.nodes}
    unknown = sorted(set(changed) - set(by_id))
    if unknown:
        raise ValueError(f"changed nodes are not present in the graph: {', '.join(unknown)}")

    outgoing: dict[str, list[str]] = {node_id: [] for node_id in by_id}
    for edge in graph.edges:
        outgoing[edge.source_id].append(edge.target_id)
    for targets in outgoing.values():
        targets.sort()

    depths: dict[str, int] = {}
    queue: deque[str] = deque(sorted(changed))
    distance: dict[str, int] = {node_id: 0 for node_id in changed}
    changed_set = set(changed)

    while queue:
        source_id = queue.popleft()
        next_depth = distance[source_id] + 1
        for target_id in outgoing[source_id]:
            if target_id in changed_set:
                continue
            if target_id not in distance:
                distance[target_id] = next_depth
                queue.append(target_id)
            elif next_depth < distance[target_id]:
                distance[target_id] = next_depth
                queue.append(target_id)

    affected = set(distance) - changed_set
    indegree = {
        node_id: 0 for node_id in affected
    }
    for source_id in affected:
        for target_id in outgoing[source_id]:
            if target_id in affected:
                indegree[target_id] += 1

    ready = [node_id for node_id, degree in indegree.items() if degree == 0]
    heapq.heapify(ready)
    order: list[str] = []
    while ready:
        source_id = heapq.heappop(ready)
        order.append(source_id)
        for target_id in outgoing[source_id]:
            if target_id not in affected:
                continue
            indegree[target_id] -= 1
            if indegree[target_id] == 0:
                heapq.heappush(ready, target_id)

    if len(order) != len(affected):
        raise ValueError("affected semantic subgraph is not acyclic")

    canonical = json.dumps(
        graph.to_dict(), ensure_ascii=False, sort_keys=True,
        separators=(",", ":"), allow_nan=False,
    ).encode("utf-8")

    return {
        "schema": "reaper.semantic-impact.v1",
        "graph_sha256": hashlib.sha256(canonical).hexdigest(),
        "changed_nodes": sorted(changed_set),
        "invalidated_nodes": order,
        "impact_depth": {node_id: distance[node_id] for node_id in sorted(affected)},
        "invalidated_count": len(order),
        "execution": "analysis_only",
    }
