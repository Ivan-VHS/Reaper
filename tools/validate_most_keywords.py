#!/usr/bin/env python3
"""Validate the МОСТ and KA alias registries against Python and C17 lexers."""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from reaper.lexer import KEYWORD_ALIASES, KEYWORDS  # noqa: E402
from reaper.syntax_profiles import KA_KEYWORD_ALIASES, MOST_RU_KEYWORD_ALIASES  # noqa: E402


def _read_json(path: Path) -> dict:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"cannot load {path.relative_to(ROOT)}: {exc}") from exc


def _read_c_aliases(source: str, marker: str) -> dict[str, str]:
    if marker not in source:
        raise ValueError(f"missing C17 alias table: {marker}")
    block = source.split(marker, 1)[1].split("};", 1)[0]
    return dict(re.findall(r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*\}', block))


def validate(root: Path = ROOT) -> list[str]:
    errors: list[str] = []
    try:
        most = _read_json(root / "language" / "most_keyword_aliases.json")
        ka = _read_json(root / "language" / "ka_keyword_aliases.json")
        profile = _read_json(root / "language" / "most_russian_native_profile.json")
        c_source = (root / "src" / "lexer.c").read_text(encoding="utf-8")
        header = (root / "include" / "reaper" / "lexer.h").read_text(encoding="utf-8")
    except (OSError, ValueError) as exc:
        return [str(exc)]

    for name, registry, python_aliases, marker in (
        ("МОСТ", most, MOST_RU_KEYWORD_ALIASES, "static const ReaperKeywordAlias russian_aliases[] = {"),
        ("KA", ka, KA_KEYWORD_ALIASES, "static const ReaperKeywordAlias ukrainian_aliases[] = {"),
    ):
        entries = registry.get("aliases")
        if not isinstance(entries, list):
            errors.append(f"{name}: aliases must be a list")
            continue
        expected = {item.get("source"): item.get("canonical") for item in entries}
        if len(expected) != len(entries):
            errors.append(f"{name}: duplicate source spellings")
        if expected != python_aliases:
            errors.append(f"{name}: Python alias map differs from JSON registry")
        try:
            if _read_c_aliases(c_source, marker) != expected:
                errors.append(f"{name}: C17 alias map differs from JSON registry")
        except ValueError as exc:
            errors.append(str(exc))

    entries = most.get("aliases", [])
    if most.get("schema") != "most-keyword-aliases/v1" or len(entries) != 102:
        errors.append("МОСТ registry must contain 102 v1 aliases")
    runtime = [item for item in entries if item.get("support") == "runtime"]
    reserved = [item for item in entries if item.get("support") == "lexical_reserved"]
    if len(runtime) != 39:
        errors.append(f"МОСТ must have 39 runtime aliases, found {len(runtime)}")
    if len(reserved) != 63:
        errors.append(f"МОСТ must have 63 lexical reservations, found {len(reserved)}")
    if not {item["canonical"] for item in runtime}.issubset(KEYWORDS):
        errors.append("МОСТ runtime aliases include a token not accepted by the reference grammar")
    if len(ka.get("aliases", [])) != 29 or any(
        item.get("support") != "runtime" for item in ka.get("aliases", [])
    ):
        errors.append("KA must contain exactly 29 runtime aliases")

    principles = profile.get("principles")
    if profile.get("principle_count") != 20 or not isinstance(principles, list) or len(principles) != 20:
        errors.append("МОСТ profile must contain exactly 20 principles")
    elif len({item.get("id") for item in principles}) != 20:
        errors.append("МОСТ principle IDs must be unique")
    rights = profile.get("rights", {})
    for key in ("author_and_contributor_rights", "third_party_rights", "ownership_boundary"):
        if not rights.get(key):
            errors.append(f"МОСТ rights.{key} must be documented")

    if "reaper_lex_with_profile" not in c_source or "reaper_lex_for_extension" not in c_source:
        errors.append("C17 profile-aware lexer entry points are missing")
    if "ReaperLexProfile" not in header:
        errors.append("C17 syntax profile API is missing")
    python_xid = (root / "reaper" / "unicode_xid.py").read_text(encoding="utf-8")
    c_xid = (root / "src" / "unicode_xid_ranges.h").read_text(encoding="utf-8")
    if 'UNICODE_XID_SNAPSHOT = "reaper-xid-snapshot-v1"' not in python_xid:
        errors.append("Python Unicode XID snapshot identifier is missing or stale")
    if '#define REAPER_UNICODE_XID_SNAPSHOT "reaper-xid-snapshot-v1"' not in c_xid:
        errors.append("C17 Unicode XID snapshot identifier is missing or stale")

    for label, py_marker, c_marker in (
        ("XID_Start", "_XID_START_RANGES = (", "reaper_xid_start_ranges[] = {"),
        ("XID_Continue", "_XID_CONTINUE_RANGES = (", "reaper_xid_continue_ranges[] = {"),
    ):
        try:
            py_block = python_xid.split(py_marker, 1)[1].split("\\n)\\n", 1)[0]
            c_block = c_xid.split(c_marker, 1)[1].split("};", 1)[0]
            py_ranges = [(int(a, 16), int(b, 16)) for a, b in re.findall(
                r"\\(\\s*0x([0-9A-F]+),\\s*0x([0-9A-F]+)\\s*\\)", py_block
            )]
            c_ranges = [(int(a, 16), int(b, 16)) for a, b in re.findall(
                r"\\{\\s*0x([0-9A-F]+)u,\\s*0x([0-9A-F]+)u\\s*\\}", c_block
            )]
            if not py_ranges or py_ranges != c_ranges:
                errors.append(f"{label}: Python and C17 Unicode XID tables differ")
        except (IndexError, ValueError) as exc:
            errors.append(f"{label}: unable to read Unicode XID tables: {exc}")

    return errors


def main() -> int:
    errors = validate()
    if errors:
        for error in errors:
            print(f"ERROR: {error}")
        return 1
    print("Language profiles valid: МОСТ 102 aliases (39 runtime, 63 reserved); KA 29 runtime aliases.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
