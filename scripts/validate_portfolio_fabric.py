#!/usr/bin/env python3
"""Validate the Reaper portfolio fabric and per-repository descriptors.

This checker uses only the Python standard library. It validates the declared
contract graph; it does not execute peer code, access the network, or prove
that an external runtime adapter is available.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

SCHEMA_ID = "ivan-vhs.reaper-portfolio-fabric.v1"
PEER_SCHEMA_ID = "ivan-vhs.reaper-portfolio-peer.v1"
EXPECTED_REPOSITORIES = {
    "reaper": "Ivan-VHS/Reaper",
    "pytyliki": "Ivan-VHS/Pytyliki",
    "oplague": "Ivan-VHS/OPlague",
    "ventusample": "Ivan-VHS/VentuSample",
    "dak": "Ivan-VHS/DAK",
    "kaskad": "Ivan-VHS/Kaskad",
    "sam": "Ivan-VHS/SAM",
    "kungen": "Ivan-VHS/Kungen",
    "potreby": "Ivan-VHS/Potreby",
    "dind": "Ivan-VHS/DIND",
    "noi": "Ivan-VHS/Noi",
    "builder-upt": "Ivan-VHS/Builder-UPT",
    "hope-you-rise": "Ivan-VHS/HopeYouRise",
}


def _unique_strings(value: Any, label: str, errors: list[str]) -> None:
    if not isinstance(value, list) or any(not isinstance(item, str) or not item for item in value):
        errors.append(f"{label} must be a list of non-empty strings")
        return
    if len(value) != len(set(value)):
        errors.append(f"{label} contains duplicate values")


def validate_manifest(manifest: Any) -> list[str]:
    errors: list[str] = []
    if not isinstance(manifest, dict):
        return ["manifest must be a JSON object"]
    if manifest.get("schema") != SCHEMA_ID:
        errors.append(f"schema must be {SCHEMA_ID}")
    if manifest.get("version") != "1.0.0":
        errors.append("unsupported manifest version")
    if manifest.get("repository_count") != len(EXPECTED_REPOSITORIES):
        errors.append(f"repository_count must be {len(EXPECTED_REPOSITORIES)}")

    repositories = manifest.get("repositories")
    if not isinstance(repositories, list):
        return errors + ["repositories must be a list"]

    by_id: dict[str, dict[str, Any]] = {}
    full_names: set[str] = set()
    for index, node in enumerate(repositories):
        label = f"repositories[{index}]"
        if not isinstance(node, dict):
            errors.append(f"{label} must be an object")
            continue
        node_id = node.get("id")
        full_name = node.get("repository")
        if not isinstance(node_id, str) or not node_id:
            errors.append(f"{label}.id must be a non-empty string")
            continue
        if node_id in by_id:
            errors.append(f"duplicate repository id: {node_id}")
            continue
        by_id[node_id] = node
        if not isinstance(full_name, str) or not full_name:
            errors.append(f"{label}.repository must be a non-empty string")
        elif full_name in full_names:
            errors.append(f"duplicate repository full name: {full_name}")
        else:
            full_names.add(full_name)
        for field in ("role", "authority"):
            if not isinstance(node.get(field), str) or not node[field].strip():
                errors.append(f"{label}.{field} must be non-empty")
        for field in ("exports", "imports"):
            _unique_strings(node.get(field), f"{label}.{field}", errors)

    if set(by_id) != set(EXPECTED_REPOSITORIES):
        errors.append("repository ids do not match the 13-repository connected portfolio")
    for node_id, expected_name in EXPECTED_REPOSITORIES.items():
        node = by_id.get(node_id)
        if node and node.get("repository") != expected_name:
            errors.append(f"{node_id} must map to {expected_name}")
    if manifest.get("repository_ids") != list(by_id):
        errors.append("repository_ids must exactly match repositories order")
    if set(full_names) != set(EXPECTED_REPOSITORIES.values()):
        errors.append("repository full names do not match the expected portfolio")

    reaper = by_id.get("reaper")
    if reaper:
        if reaper.get("peer_manifest_path") is not None:
            errors.append("Reaper must not point to a peer descriptor")
        if "reaper.project-context.v1" not in reaper.get("exports", []):
            errors.append("Reaper must export reaper.project-context.v1")
        if "reaper.project-context.v1" not in reaper.get("imports", []):
            errors.append("Reaper must import its own project-context contract")
    for node_id, node in by_id.items():
        if node_id != "reaper" and node.get("peer_manifest_path") != ".reaper/portfolio-fabric.v1.json":
            errors.append(f"{node_id} must declare the standard peer descriptor path")

    routes = manifest.get("routes")
    if not isinstance(routes, list) or not routes:
        errors.append("routes must be a non-empty list")
        routes = []
    route_ids: set[str] = set()
    cross_contracts: set[str] = set()
    inbound_context: set[str] = set()
    outbound_evidence: set[str] = set()

    for index, route in enumerate(routes):
        label = f"routes[{index}]"
        if not isinstance(route, dict):
            errors.append(f"{label} must be an object")
            continue
        route_id = route.get("id")
        if not isinstance(route_id, str) or not route_id:
            errors.append(f"{label}.id must be a non-empty string")
        elif route_id in route_ids:
            errors.append(f"duplicate route id: {route_id}")
        else:
            route_ids.add(route_id)

        source_id, target_id = route.get("from"), route.get("to")
        source, target = by_id.get(source_id), by_id.get(target_id)
        if source is None or target is None:
            errors.append(f"{label} references an unknown endpoint")
            continue
        if source_id == target_id:
            errors.append(f"{label} must not be a self-route")
        contract = route.get("contract")
        if not isinstance(contract, str) or not contract:
            errors.append(f"{label}.contract must be non-empty")
        else:
            if contract not in source.get("exports", []):
                errors.append(f"{route_id}: source does not export {contract}")
            if contract not in target.get("imports", []):
                errors.append(f"{route_id}: target does not import {contract}")
            if source_id != "reaper" and target_id != "reaper":
                cross_contracts.add(contract)

        if route.get("transport") != "versioned-local-artifact":
            errors.append(f"{route_id}: transport must be versioned-local-artifact")
        if route.get("maturity") != "contract-only":
            errors.append(f"{route_id}: maturity must remain contract-only until runtime evidence exists")
        if not isinstance(route.get("purpose"), str) or not route["purpose"].strip():
            errors.append(f"{route_id}: purpose must be documented")
        if not isinstance(route.get("boundary"), str) or not route["boundary"].strip():
            errors.append(f"{route_id}: boundary must be documented")

        if source_id != "reaper" and target_id != "reaper":
            if route.get("via") != "reaper":
                errors.append(f"{route_id}: peer-to-peer routes must be mediated by Reaper")
            if route.get("mode") != "brokered-artifact-handoff":
                errors.append(f"{route_id}: peer-to-peer mode must be brokered-artifact-handoff")
        elif "via" in route:
            errors.append(f"{route_id}: hub routes must not declare a second mediator")

        if source_id == "reaper" and target_id != "reaper" and contract == "reaper.project-context.v1":
            inbound_context.add(target_id)
        if source_id != "reaper" and target_id == "reaper":
            outbound_evidence.add(source_id)

    expected_peers = set(EXPECTED_REPOSITORIES) - {"reaper"}
    if inbound_context != expected_peers:
        errors.append("every peer must receive exactly one Reaper project-context route")
    if outbound_evidence != expected_peers:
        errors.append("every peer must return at least one evidence route to Reaper")
    if set(manifest.get("brokered_contracts", [])) != cross_contracts:
        errors.append("brokered_contracts must equal the contracts used by peer-to-peer routes")

    boundaries = manifest.get("domain_boundaries")
    if not isinstance(boundaries, list) or len(boundaries) < len(expected_peers):
        errors.append("domain_boundaries must document every peer ownership boundary")
    else:
        boundary_owners = {row.get("owner") for row in boundaries if isinstance(row, dict)}
        if not expected_peers.issubset(boundary_owners):
            errors.append("domain_boundaries is missing one or more peer owners")

    _unique_strings(manifest.get("invariants"), "invariants", errors)
    return errors


def validate_peer_manifest(
    manifest: dict[str, Any],
    peer: Any,
    expected_repository: str | None = None,
    repo_root: Path | None = None,
) -> list[str]:
    errors = validate_manifest(manifest)
    if errors:
        return errors
    if not isinstance(peer, dict):
        return ["peer descriptor must be a JSON object"]
    if peer.get("schema") != PEER_SCHEMA_ID:
        errors.append(f"peer schema must be {PEER_SCHEMA_ID}")
    if peer.get("version") != "1.0.0":
        errors.append("unsupported peer descriptor version")

    repository = peer.get("repository")
    if not isinstance(repository, dict):
        errors.append("peer.repository must be an object")
        return errors
    node_id, full_name = repository.get("id"), repository.get("full_name")
    if expected_repository and full_name != expected_repository:
        errors.append(f"peer descriptor repository must be {expected_repository}")
    node = next((row for row in manifest["repositories"] if row["id"] == node_id), None)
    if node is None:
        errors.append(f"unknown peer repository id: {node_id}")
        return errors
    if full_name != node["repository"]:
        errors.append("peer repository id and full name do not match the central registry")
    if node_id == "reaper":
        errors.append("Reaper is the hub and must not use a peer descriptor")

    reaper_block = peer.get("reaper")
    if not isinstance(reaper_block, dict) or reaper_block.get("repository") != "Ivan-VHS/Reaper":
        errors.append("peer.reaper.repository must be Ivan-VHS/Reaper")
    elif reaper_block.get("fabric_schema") != SCHEMA_ID:
        errors.append("peer.reaper.fabric_schema does not match the central registry")

    for field in ("exports", "imports"):
        _unique_strings(peer.get(field), f"peer.{field}", errors)
        if peer.get(field) != node.get(field):
            errors.append(f"peer.{field} does not match the central registry")
    expected_routes = sorted(
        route["id"] for route in manifest["routes"]
        if route["from"] == node_id or route["to"] == node_id
    )
    if peer.get("routes") != expected_routes:
        errors.append("peer.routes does not match the central registry")

    for field in ("role", "authority"):
        if peer.get(field) != node.get(field):
            errors.append(f"peer.{field} does not match the central registry")
    _unique_strings(peer.get("guardrails"), "peer.guardrails", errors)
    verification = peer.get("verification")
    if not isinstance(verification, dict):
        errors.append("peer.verification must be an object")
        return errors
    files = verification.get("files")
    _unique_strings(files, "peer.verification.files", errors)
    if isinstance(files, list) and repo_root is not None:
        root = repo_root.resolve()
        for relative in files:
            candidate = (root / relative).resolve()
            if root not in candidate.parents and candidate != root:
                errors.append(f"verification file escapes repository root: {relative}")
            elif not candidate.is_file():
                errors.append(f"verification file does not exist: {relative}")
    return errors


def _load_json(path: Path) -> Any:
    with path.open("r", encoding="utf-8") as stream:
        return json.load(stream)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", required=True, type=Path)
    parser.add_argument("--peer-file", type=Path)
    parser.add_argument("--expected-repository")
    parser.add_argument("--repo-root", type=Path, default=Path("."))
    args = parser.parse_args(argv)
    try:
        manifest = _load_json(args.manifest)
        errors = validate_manifest(manifest)
        if not errors and args.peer_file:
            peer = _load_json(args.peer_file)
            errors.extend(validate_peer_manifest(
                manifest, peer, args.expected_repository, args.repo_root
            ))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2
    if errors:
        for error in errors:
            print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print("REAPER_PORTFOLIO_FABRIC_VALID")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
