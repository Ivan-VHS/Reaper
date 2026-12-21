#!/usr/bin/env python3
"""Validate Reaper's unified feature registry and 300-item language surface."""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path, PurePosixPath
import sys
from typing import Any

ALLOWED_STATUSES = {"planned", "specified", "partial", "implemented", "verified", "deprecated", "missing"}
EXPECTED_SECTIONS = {
    "syntax": 50,
    "types": 30,
    "execution": 45,
    "frontend": 35,
    "backend": 40,
    "stdlib": 35,
    "ecosystem": 35,
    "verification": 30,
}


def _validate_evidence_paths(feature: dict[str, Any], repo_root: Path | None) -> None:
    evidence = feature.get("evidence", {})
    if not isinstance(evidence, dict):
        raise ValueError(f"{feature['id']} evidence must be an object")
    for key in ("source_files", "test_files", "spec_files"):
        paths = evidence.get(key, [])
        if not isinstance(paths, list) or any(not isinstance(item, str) or not item for item in paths):
            raise ValueError(f"{feature['id']} evidence.{key} must be an array of non-empty paths")
        for value in paths:
            path = PurePosixPath(value)
            if path.is_absolute() or ".." in path.parts:
                raise ValueError(f"{feature['id']} contains an unsafe evidence path: {value}")
            if repo_root is not None:
                candidate = (repo_root / Path(*path.parts)).resolve()
                try:
                    candidate.relative_to(repo_root.resolve())
                except ValueError as error:
                    raise ValueError(f"{feature['id']} evidence path escapes the repository: {value}") from error
                if not candidate.is_file():
                    raise ValueError(f"{feature['id']} evidence file does not exist: {value}")

    status = feature["status"]
    if status == "implemented" and (not evidence.get("source_files") or not evidence.get("test_files")):
        raise ValueError(f"{feature['id']} is implemented but has no source and test evidence")
    if status == "partial" and not evidence.get("source_files"):
        raise ValueError(f"{feature['id']} is partial but has no source evidence")
    if status == "specified" and not evidence.get("spec_files"):
        raise ValueError(f"{feature['id']} is specified but has no specification evidence")
    if status != "implemented" and not feature.get("next_gate"):
        raise ValueError(f"{feature['id']} needs a next_gate while it is not implemented")


def validate(data: Any, repo_root: Path | None = None) -> int:
    if not isinstance(data, dict):
        raise ValueError("feature registry root must be an object")
    features = data.get("features", [])
    if not isinstance(features, list):
        raise ValueError("features must be an array")
    by_id: dict[str, dict[str, Any]] = {}
    for feature in features:
        if not isinstance(feature, dict):
            raise ValueError("every feature must be an object")
        feature_id = feature.get("id")
        if not isinstance(feature_id, str) or not feature_id or feature_id in by_id:
            raise ValueError(f"missing or duplicate feature id: {feature_id!r}")
        if feature.get("status") not in ALLOWED_STATUSES:
            raise ValueError(f"invalid status for {feature_id}")
        dependencies = feature.get("depends_on", [])
        if not isinstance(dependencies, list) or any(not isinstance(item, str) for item in dependencies):
            raise ValueError(f"{feature_id} depends_on must be an array of ids")
        by_id[feature_id] = feature

    surface = [feature for feature in features if feature.get("kind") == "language-surface"]
    metadata = data.get("language_surface")
    if metadata is not None:
        if not isinstance(metadata, dict) or metadata.get("schema") != "reaper.language-surface/v1":
            raise ValueError("language_surface metadata must use reaper.language-surface/v1")
        if metadata.get("count") != 300 or len(surface) != 300:
            raise ValueError(f"language surface must contain exactly 300 entries; found {len(surface)}")
        ordinals = [feature.get("ordinal") for feature in surface]
        if sorted(ordinals) != list(range(1, 301)):
            raise ValueError("language surface ordinals must cover exactly 1..300")
        if len(set(ordinals)) != len(ordinals):
            raise ValueError("language surface contains duplicate ordinals")
        expected = {f"REAPER-LANG-{ordinal:03d}" for ordinal in range(1, 301)}
        actual = {feature["id"] for feature in surface}
        if actual != expected:
            raise ValueError("language surface IDs must be REAPER-LANG-001..REAPER-LANG-300")
        sections = metadata.get("sections")
        if not isinstance(sections, list):
            raise ValueError("language_surface.sections must be an array")
        declared = {item.get("id"): item.get("count") for item in sections if isinstance(item, dict)}
        if declared != EXPECTED_SECTIONS:
            raise ValueError("language surface section counts do not match the canonical 50/30/45/35/40/35/35/30 split")
        counts = Counter(feature.get("section") for feature in surface)
        if dict(counts) != EXPECTED_SECTIONS:
            raise ValueError(f"language surface section distribution is invalid: {dict(counts)}")
        for feature in surface:
            if feature.get("owner") != "Reaper" or not isinstance(feature.get("name"), str) or not feature["name"].strip():
                raise ValueError(f"{feature['id']} has an invalid owner or name")
            if feature.get("ordinal") != int(feature["id"][-3:]):
                raise ValueError(f"{feature['id']} ordinal and id do not match")
            if not isinstance(feature.get("acceptance"), list) or not feature["acceptance"]:
                raise ValueError(f"{feature['id']} needs acceptance criteria")
            _validate_evidence_paths(feature, repo_root)

    for feature in features:
        for dependency in feature.get("depends_on", []):
            if dependency not in by_id:
                raise ValueError(f"{feature['id']} depends on unknown {dependency}")

    visiting: set[str] = set()
    visited: set[str] = set()

    def visit(feature_id: str) -> None:
        if feature_id in visiting:
            raise ValueError(f"dependency cycle at {feature_id}")
        if feature_id in visited:
            return
        visiting.add(feature_id)
        for dependency in by_id[feature_id].get("depends_on", []):
            visit(dependency)
        visiting.remove(feature_id)
        visited.add(feature_id)

    for feature_id in by_id:
        visit(feature_id)
    return len(by_id)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Validate Reaper's feature registry and 300-item language surface.")
    parser.add_argument("path", nargs="?", default="language/features.json", help="Feature registry JSON path")
    parser.add_argument("--repo-root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--summary", action="store_true", help="Print per-section and maturity counts")
    args = parser.parse_args(argv)
    try:
        data = json.loads(Path(args.path).read_text(encoding="utf-8"))
        count = validate(data, args.repo_root)
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"Reaper feature registry: FAIL: {error}", file=sys.stderr)
        return 1

    surface = [feature for feature in data["features"] if feature.get("kind") == "language-surface"]
    if surface:
        status_counts = Counter(feature["status"] for feature in surface)
        print(f"REAPER_LANGUAGE_SURFACE_V1:PASS ({len(surface)} components; evidence paths valid)")
        if args.summary:
            for section in EXPECTED_SECTIONS:
                entries = [feature for feature in surface if feature["section"] == section]
                counts = Counter(feature["status"] for feature in entries)
                parts = ", ".join(f"{status}={counts.get(status, 0)}" for status in ("implemented", "partial", "specified", "planned"))
                print(f"  {section}: {len(entries)} [{parts}]")
            print("  maturity: " + ", ".join(f"{status}={status_counts.get(status, 0)}" for status in ("implemented", "partial", "specified", "planned")))
    print(f"Reaper feature registry: PASS ({count} unique features; dependency graph is acyclic)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
