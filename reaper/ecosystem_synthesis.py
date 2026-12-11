"""Deterministic synthesis planning across the Ivan-VHS repository federation.

The planner combines capability descriptions into reviewable design plans. It
never imports, compiles, loads or executes code from peer repositories.
"""
from __future__ import annotations

import copy
import hashlib
import json
from pathlib import Path
from typing import Any, Iterable

SCHEMA = "reaper.ecosystem-synthesis.v1"
PLAN_SCHEMA = "reaper.ecosystem-synthesis-plan.v1"
EXPECTED_REPOSITORIES = 9


def _default_registry_path() -> Path:
    return Path(__file__).resolve().parent.parent / "language" / "ecosystem-synthesis.v1.json"


def load_registry(path: str | Path | None = None) -> dict[str, Any]:
    """Load and validate the versioned synthesis registry."""
    source = Path(path) if path is not None else _default_registry_path()
    try:
        data = json.loads(source.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ValueError(f"cannot load ecosystem synthesis registry: {error}") from error
    validate_registry(data)
    return data


def validate_registry(data: Any) -> int:
    """Validate repository identities, capability anchors and pattern links."""
    if not isinstance(data, dict) or data.get("schema") != SCHEMA:
        raise ValueError(f"expected schema {SCHEMA}")
    if data.get("version") != "1.0.0" or data.get("canonical_language") != "Reaper":
        raise ValueError("unsupported synthesis registry version or canonical language")

    repositories = data.get("repositories")
    if (not isinstance(repositories, list)
            or data.get("repository_count") != EXPECTED_REPOSITORIES
            or len(repositories) != EXPECTED_REPOSITORIES):
        raise ValueError(f"registry must contain exactly {EXPECTED_REPOSITORIES} repositories")

    repository_ids: set[str] = set()
    for repository in repositories:
        if not isinstance(repository, dict):
            raise ValueError("repository entries must be objects")
        identifier = repository.get("id")
        if not isinstance(identifier, str) or not identifier or identifier in repository_ids:
            raise ValueError(f"missing or duplicate repository id: {identifier!r}")
        repository_ids.add(identifier)
        for field in ("name", "role", "ownership"):
            if not isinstance(repository.get(field), str) or not repository[field].strip():
                raise ValueError(f"{identifier}: {field} must be non-empty text")
        for field in ("anchors", "capabilities", "preserve"):
            values = repository.get(field)
            if not isinstance(values, list) or not values:
                raise ValueError(f"{identifier}: {field} must be a non-empty list")
            if not all(isinstance(value, str) and value.strip() for value in values):
                raise ValueError(f"{identifier}: {field} entries must be non-empty text")

    patterns = data.get("patterns")
    if not isinstance(patterns, list) or not patterns:
        raise ValueError("patterns must be a non-empty list")
    pattern_ids: set[str] = set()
    for pattern in patterns:
        if not isinstance(pattern, dict):
            raise ValueError("pattern entries must be objects")
        identifier = pattern.get("id")
        if not isinstance(identifier, str) or not identifier or identifier in pattern_ids:
            raise ValueError(f"missing or duplicate pattern id: {identifier!r}")
        pattern_ids.add(identifier)
        for field in ("name", "summary", "idea"):
            if not isinstance(pattern.get(field), str) or not pattern[field].strip():
                raise ValueError(f"{identifier}: {field} must be non-empty text")
        participants = pattern.get("repositories")
        if not isinstance(participants, list) or len(participants) < 2:
            raise ValueError(f"{identifier}: at least two repositories are required")
        if any(not isinstance(item, str) or not item for item in participants):
            raise ValueError(f"{identifier}: repository references must be non-empty strings")
        if len(set(participants)) != len(participants):
            raise ValueError(f"{identifier}: repository references must be unique")
        unknown = set(participants) - repository_ids
        if unknown:
            raise ValueError(f"{identifier}: unknown repositories: {', '.join(sorted(unknown))}")
        for field in ("artifacts", "acceptance_gates"):
            values = pattern.get(field)
            if not isinstance(values, list) or not values or not all(
                isinstance(value, str) and value.strip() for value in values
            ):
                raise ValueError(f"{identifier}: {field} must be a non-empty text list")

    policy = data.get("execution_policy")
    if not isinstance(policy, dict) or policy.get("default_admitted") is not False:
        raise ValueError("execution policy must default to denied")
    if policy.get("foreign_code_state") != "inspect-only":
        raise ValueError("foreign code must remain inspect-only until qualified")
    required = policy.get("required_evidence")
    if not isinstance(required, list) or len(required) < 6 or not all(
        isinstance(item, str) and item for item in required
    ):
        raise ValueError("execution policy must declare all required evidence classes")
    return len(repositories)


def _canonical_digest(value: dict[str, Any]) -> str:
    encoded = json.dumps(
        value, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False
    ).encode("utf-8")
    return hashlib.sha256(encoded).hexdigest()


def build_synthesis_plan(pattern_id: str, registry: dict[str, Any] | None = None) -> dict[str, Any]:
    """Build a stable, non-executable plan for one cross-repository pattern."""
    data = registry if registry is not None else load_registry()
    validate_registry(data)
    if not isinstance(pattern_id, str) or not pattern_id.strip():
        raise ValueError("pattern_id must be non-empty text")
    pattern = next((item for item in data["patterns"] if item["id"] == pattern_id), None)
    if pattern is None:
        raise KeyError(f"unknown synthesis pattern: {pattern_id}")

    pattern = copy.deepcopy(pattern)
    by_id = {item["id"]: item for item in data["repositories"]}
    participants = [copy.deepcopy(by_id[item]) for item in pattern["repositories"]]
    payload = {
        "schema": PLAN_SCHEMA,
        "registry_version": data["version"],
        "pattern": pattern,
        "participants": participants,
        "execution": {
            "admitted": False,
            "foreign_code_state": "inspect-only",
            "required_evidence": list(data["execution_policy"]["required_evidence"]),
            "reason": "A design seed is not a qualified executable adapter.",
        },
    }
    return {**payload, "plan_digest": _canonical_digest(payload)}


def rank_synthesis_patterns(
    repository_ids: Iterable[str], registry: dict[str, Any] | None = None
) -> list[dict[str, Any]]:
    """Rank patterns by overlap with a caller's selected repository set."""
    data = registry if registry is not None else load_registry()
    validate_registry(data)
    if isinstance(repository_ids, (str, bytes)):
        raise TypeError("repository_ids must be an iterable of IDs, not text")
    try:
        requested = list(repository_ids)
    except TypeError as error:
        raise TypeError("repository_ids must be iterable") from error
    if any(not isinstance(item, str) or not item for item in requested):
        raise ValueError("repository IDs must be non-empty strings")
    if len(set(requested)) != len(requested):
        raise ValueError("repository IDs must be unique")
    known = {item["id"] for item in data["repositories"]}
    unknown = set(requested) - known
    if unknown:
        raise KeyError(f"unknown repositories: {', '.join(sorted(unknown))}")

    selected = set(requested)
    ranked = []
    for pattern in data["patterns"]:
        matched = [item for item in pattern["repositories"] if item in selected]
        ranked.append({
            "id": pattern["id"],
            "name": pattern["name"],
            "matched_repositories": matched,
            "overlap": len(matched),
            "coverage": len(matched) / len(pattern["repositories"]),
        })
    return sorted(ranked, key=lambda item: (-item["overlap"], -item["coverage"], item["id"]))
