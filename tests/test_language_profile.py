from __future__ import annotations

import json

import pytest

from reaper.language_profile import (
    LanguageProfileError,
    capability_catalog,
    load_profile,
    profile_summary,
    search_capabilities,
)


def test_profile_has_unique_capabilities_and_maturity_counts() -> None:
    profile = load_profile()
    summary = profile_summary(profile)

    assert summary["schema"] == "reaper.evolution-profile.v1"
    assert summary["dimensions"] >= 12
    assert summary["capabilities"] >= 20
    assert sum(summary["maturity_counts"].values()) == summary["capabilities"]


def test_search_finds_capabilities_and_russian_traits() -> None:
    assert search_capabilities("effects")
    found = search_capabilities("квантовый")
    assert found
    assert found[0]["status"] == "research"


def test_search_rejects_blank_queries() -> None:
    with pytest.raises(ValueError, match="non-empty"):
        search_capabilities("   ")


def test_profile_validator_rejects_duplicate_capability_ids(tmp_path) -> None:
    raw = json.loads((load_profile_path := __import__(
        "reaper.language_profile", fromlist=["PROFILE_PATH"]
    ).PROFILE_PATH).read_text(encoding="utf-8"))
    first = raw["dimensions"][0]["capabilities"][0]
    duplicate = dict(first)
    raw["dimensions"][1]["capabilities"].append(duplicate)
    path = tmp_path / "bad-profile.json"
    path.write_text(json.dumps(raw), encoding="utf-8")

    with pytest.raises(LanguageProfileError, match="unique"):
        load_profile(path)


def test_complete_catalog_is_machine_readable() -> None:
    catalog = capability_catalog()

    assert catalog["summary"]["capabilities"] == sum(
        len(item["capabilities"]) for item in catalog["profile"]["dimensions"]
    )
