#!/usr/bin/env python3
"""Validate Reaper's feature registry and its declared dependency graph."""

from __future__ import annotations

import json
import sys
from pathlib import Path
from typing import Iterable


ALLOWED_STATUSES = {
    "planned",
    "specified",
    "partial",
    "implemented",
    "verified",
    "deprecated",
}


def validate(data: dict, external_ids: Iterable[str] = ()) -> int:
    features = data.get("features", [])
    known_external_ids = set(external_ids)
    by_id = {}

    for feature in features:
        if not isinstance(feature, dict):
            raise ValueError("every feature must be an object")
        feature_id = feature.get("id")
        if not feature_id or feature_id in by_id:
            raise ValueError(f"missing or duplicate feature id: {feature_id!r}")
        if feature.get("status") not in ALLOWED_STATUSES:
            raise ValueError(f"invalid status for {feature_id}")
        dependencies = feature.get("depends_on", [])
        if not isinstance(dependencies, list) or any(not isinstance(item, str) for item in dependencies):
            raise ValueError(f"{feature_id} depends_on must be an array of ids")
        by_id[feature_id] = feature

    for feature in features:
        for dependency in feature.get("depends_on", []):
            if dependency not in by_id and dependency not in known_external_ids:
                raise ValueError(f"{feature['id']} depends on unknown {dependency}")

    visiting = set()
    visited = set()

    def visit(feature_id: str) -> None:
        if feature_id in visiting:
            raise ValueError(f"dependency cycle at {feature_id}")
        if feature_id in visited:
            return

        visiting.add(feature_id)
        for dependency in by_id[feature_id].get("depends_on", []):
            if dependency in by_id:
                visit(dependency)
        visiting.remove(feature_id)
        visited.add(feature_id)

    for feature_id in by_id:
        visit(feature_id)

    return len(by_id)


def load_external_ids(registry_path: Path) -> set[str]:
    system_registry_path = registry_path.with_name("system_features.v1.json")
    if not system_registry_path.is_file():
        return set()

    system_registry = json.loads(system_registry_path.read_text(encoding="utf-8"))
    return {
        feature["id"]
        for feature in system_registry.get("features", [])
        if isinstance(feature, dict) and isinstance(feature.get("id"), str)
    }


if __name__ == "__main__":
    registry_path = Path(sys.argv[1])
    try:
        data = json.loads(registry_path.read_text(encoding="utf-8"))
        external_ids = load_external_ids(registry_path)
        count = validate(data, external_ids=external_ids)
    except (OSError, ValueError, KeyError, IndexError, json.JSONDecodeError) as error:
        print(f"Reaper feature registry: FAIL: {error}", file=sys.stderr)
        raise SystemExit(1)

    print(f"Reaper feature registry: PASS ({count} unique features; dependency graph is acyclic)")
