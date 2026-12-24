"""Review planning for Kaskad mathematical claim registries.

This module orders review work from existing dependency/status metadata. It
never proves a claim, upgrades an evidence status, or treats CI as a proof.
"""
from __future__ import annotations

from collections.abc import Mapping
import heapq
from typing import Any

_ACTIONS = {
    "proof_written_pending_independent_review": "request_independent_review",
    "classical_specialization_pending_independent_review": "request_independent_review",
    "open_hypothesis": "specify_discriminating_obligations",
    "extension_postulate": "document_assumptions_and_scope",
    "catalogue_integrity_pending_ci": "run_catalogue_integrity_ci",
    "application_model_not_theorem": "review_model_scope",
    "counterexample": "record_witness_and_scope",
}
_CLOSED = {"definition", "catalogue_integrity_verified_by_ci"}


def build_review_frontier(registry: Mapping[str, Any]) -> dict[str, Any]:
    """Plan review work from a typed claim registry without changing claim status.

    The registry must define a unique status vocabulary and a non-empty claim
    list. Every claim needs a unique ID, a vocabulary status and explicit
    dependency IDs. Unknown IDs, repeated/self-dependencies and cycles are
    rejected before the frontier is calculated.

    Only definitions and CI-verified catalogue-integrity records count as
    closed prerequisites. Neither status means that a theorem is proved.
    The returned frontier and topological order are deterministic; the input
    mapping is not mutated and every original evidence status is preserved.
    """
    if not isinstance(registry, Mapping):
        raise TypeError("registry must be a mapping")

    statuses = registry.get("status_vocabulary")
    claims = registry.get("claims")
    if not isinstance(statuses, list) or not statuses:
        raise ValueError("registry status_vocabulary must be a non-empty list")
    if any(not isinstance(status, str) or not status for status in statuses):
        raise ValueError("registry status_vocabulary entries must be non-empty strings")
    if len(set(statuses)) != len(statuses):
        raise ValueError("registry status_vocabulary must not contain duplicates")
    if not isinstance(claims, list) or not claims:
        raise ValueError("registry claims must be a non-empty list")

    vocabulary = set(statuses)
    by_id: dict[str, dict[str, Any]] = {}
    dependencies: dict[str, tuple[str, ...]] = {}

    for index, raw in enumerate(claims):
        if not isinstance(raw, Mapping):
            raise TypeError(f"claims[{index}] must be a mapping")
        claim_id = raw.get("id")
        status = raw.get("evidence_status")
        required = raw.get("dependencies")
        if not isinstance(claim_id, str) or not claim_id.strip():
            raise ValueError(f"claims[{index}].id must be non-empty text")
        if claim_id in by_id:
            raise ValueError(f"duplicate claim id: {claim_id}")
        if not isinstance(status, str) or status not in vocabulary:
            raise ValueError(f"claim {claim_id} has an unknown evidence status")
        if not isinstance(required, list) or any(
            not isinstance(item, str) or not item for item in required
        ):
            raise ValueError(f"claim {claim_id} dependencies must be a list of IDs")
        if len(set(required)) != len(required):
            raise ValueError(f"claim {claim_id} repeats a dependency")
        if claim_id in required:
            raise ValueError(f"claim {claim_id} depends on itself")
        by_id[claim_id] = dict(raw)
        dependencies[claim_id] = tuple(required)

    for claim_id, required in dependencies.items():
        for dependency in required:
            if dependency not in by_id:
                raise ValueError(f"claim {claim_id} references unknown claim {dependency}")

    # Validate the complete dependency graph before calculating the frontier.
    indegree = {claim_id: 0 for claim_id in by_id}
    outgoing = {claim_id: [] for claim_id in by_id}
    for claim_id, required in dependencies.items():
        indegree[claim_id] = len(required)
        for dependency in required:
            outgoing[dependency].append(claim_id)
    for children in outgoing.values():
        children.sort()

    ready = [claim_id for claim_id, degree in indegree.items() if degree == 0]
    heapq.heapify(ready)
    topological: list[str] = []
    while ready:
        claim_id = heapq.heappop(ready)
        topological.append(claim_id)
        for child in outgoing[claim_id]:
            indegree[child] -= 1
            if indegree[child] == 0:
                heapq.heappush(ready, child)
    if len(topological) != len(by_id):
        raise ValueError("claim dependency graph contains a cycle")

    frontier: list[dict[str, Any]] = []
    blocked: list[dict[str, Any]] = []
    closed_count = 0

    for claim_id in sorted(by_id):
        claim = by_id[claim_id]
        status = claim["evidence_status"]
        if status in _CLOSED:
            closed_count += 1
            continue

        unresolved = [
            dependency for dependency in dependencies[claim_id]
            if by_id[dependency]["evidence_status"] not in _CLOSED
        ]
        item = {
            "id": claim_id,
            "kind": claim.get("kind"),
            "evidence_status": status,
            "status_preserved": status,
            "dependencies": list(dependencies[claim_id]),
        }
        if unresolved:
            item["unresolved_dependencies"] = sorted(unresolved)
            blocked.append(item)
        else:
            item["next_action"] = _ACTIONS.get(status, "review_status_and_scope")
            frontier.append(item)

    return {
        "schema": "kaskad.proof-frontier.v1",
        "claim_count": len(by_id),
        "closed_count": closed_count,
        "frontier": frontier,
        "blocked": blocked,
        "topological_order": topological,
        "semantics": (
            "Review ordering aid only. It does not prove claims, validate proof "
            "texts, or upgrade any mathematical evidence status."
        ),
    }


# The v0.2 public API used "proof" for a review-planning operation. Keep that
# spelling as an identity alias; new code should use build_review_frontier.
build_proof_frontier = build_review_frontier

__all__ = ["build_review_frontier", "build_proof_frontier"]
