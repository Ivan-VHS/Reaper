"""Evidence-backed capability catalogue for the Reaper language."""
from __future__ import annotations

import json
from pathlib import Path
from typing import Any

PROFILE_PATH = Path(__file__).with_name("evolution_profile.v1.json")
PROFILE_SCHEMA = "reaper.evolution-profile.v1"
VALID_STATUSES = {
    "implemented", "partial", "specified", "planned", "research",
    "host_concern", "not_a_language_feature",
}


class LanguageProfileError(ValueError):
    """Raised when the versioned capability profile is malformed."""


def _validate_profile(data: Any) -> dict[str, Any]:
    if not isinstance(data, dict) or data.get("schema") != PROFILE_SCHEMA:
        raise LanguageProfileError("unsupported Reaper evolution profile schema")
    if data.get("version") != 1 or data.get("language") != "Reaper":
        raise LanguageProfileError("unsupported Reaper evolution profile version or language")
    dimensions = data.get("dimensions")
    if not isinstance(dimensions, list) or not dimensions:
        raise LanguageProfileError("profile must contain at least one dimension")

    dimension_ids: set[str] = set()
    capability_ids: set[str] = set()
    for dimension in dimensions:
        if not isinstance(dimension, dict):
            raise LanguageProfileError("each dimension must be an object")
        dimension_id = dimension.get("id")
        if not isinstance(dimension_id, str) or not dimension_id or dimension_id in dimension_ids:
            raise LanguageProfileError("dimension IDs must be unique non-empty strings")
        dimension_ids.add(dimension_id)
        if not isinstance(dimension.get("name"), str) or not isinstance(dimension.get("summary"), str):
            raise LanguageProfileError(f"dimension {dimension_id!r} requires a name and summary")
        traits = dimension.get("traits")
        capabilities = dimension.get("capabilities")
        if not isinstance(traits, list) or not all(isinstance(item, str) for item in traits):
            raise LanguageProfileError(f"dimension {dimension_id!r} has invalid traits")
        if not isinstance(capabilities, list) or not capabilities:
            raise LanguageProfileError(f"dimension {dimension_id!r} must contain capabilities")
        for capability in capabilities:
            if not isinstance(capability, dict):
                raise LanguageProfileError(f"dimension {dimension_id!r} contains a non-object capability")
            capability_id = capability.get("id")
            if not isinstance(capability_id, str) or not capability_id or capability_id in capability_ids:
                raise LanguageProfileError("capability IDs must be unique non-empty strings")
            capability_ids.add(capability_id)
            if capability.get("status") not in VALID_STATUSES:
                raise LanguageProfileError(f"capability {capability_id!r} has an unknown maturity status")
            for field in ("name", "mechanism", "scope"):
                if not isinstance(capability.get(field), str) or not capability[field].strip():
                    raise LanguageProfileError(f"capability {capability_id!r} requires {field}")
            evidence = capability.get("evidence")
            if not isinstance(evidence, list) or not evidence or not all(
                isinstance(item, str) and item.strip() for item in evidence
            ):
                raise LanguageProfileError(f"capability {capability_id!r} requires evidence or a design reference")
    return data


def load_profile(path: str | Path | None = None) -> dict[str, Any]:
    """Load and validate the installed profile without importing optional packages."""
    source = Path(path) if path is not None else PROFILE_PATH
    try:
        data = json.loads(source.read_text(encoding="utf-8"))
    except OSError as error:
        raise LanguageProfileError(f"cannot read Reaper evolution profile: {error}") from error
    except (UnicodeError, json.JSONDecodeError) as error:
        raise LanguageProfileError(f"cannot parse Reaper evolution profile: {error}") from error
    return _validate_profile(data)


def profile_summary(profile: dict[str, Any] | None = None) -> dict[str, Any]:
    """Return compact, stable counts for dashboards and CLI consumers."""
    data = _validate_profile(profile) if profile is not None else load_profile()
    counts = {status: 0 for status in sorted(VALID_STATUSES)}
    total = 0
    for dimension in data["dimensions"]:
        for capability in dimension["capabilities"]:
            counts[capability["status"]] += 1
            total += 1
    return {
        "schema": data["schema"],
        "language": data["language"],
        "edition": data["edition"],
        "dimensions": len(data["dimensions"]),
        "capabilities": total,
        "maturity_counts": {key: value for key, value in counts.items() if value},
    }


def search_capabilities(query: str, profile: dict[str, Any] | None = None) -> list[dict[str, Any]]:
    """Search capability IDs, names, descriptions and trait labels case-insensitively."""
    if not isinstance(query, str) or not query.strip():
        raise ValueError("capability query must be a non-empty string")
    needle = query.casefold().strip()
    data = _validate_profile(profile) if profile is not None else load_profile()
    matches: list[dict[str, Any]] = []
    for dimension in data["dimensions"]:
        for capability in dimension["capabilities"]:
            searchable = " ".join([
                capability["id"], capability["name"], capability["mechanism"],
                capability["scope"], dimension["id"], dimension["name"],
                *dimension["traits"],
            ]).casefold()
            if needle in searchable:
                matches.append({
                    **capability,
                    "dimension_id": dimension["id"],
                    "dimension": dimension["name"],
                })
    return matches


def capability_catalog() -> dict[str, Any]:
    """Return the complete user-visible capability catalogue and its summary."""
    data = load_profile()
    return {"summary": profile_summary(data), "profile": data}
