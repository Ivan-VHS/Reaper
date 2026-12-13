from __future__ import annotations

import json

import pytest

from reaper.cli import main
from reaper.language_profile import (
    PROFILE_PATH,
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
    assert any(item["status"] == "research" for item in found)


def test_search_rejects_blank_queries() -> None:
    with pytest.raises(ValueError, match="non-empty"):
        search_capabilities("   ")


def test_profile_validator_rejects_duplicate_capability_ids(tmp_path) -> None:
    raw = json.loads(PROFILE_PATH.read_text(encoding="utf-8"))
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


def test_cli_exposes_capability_lookup_as_json(capsys) -> None:
    assert main(["--language-capability", "native"]) == 0
    result = json.loads(capsys.readouterr().out)
    assert result["count"] >= 1
    assert any("native" in item["id"] for item in result["results"])
