#!/usr/bin/env python3
"""Validate the active language profiles and their reserved catalogues."""

from __future__ import annotations

import json
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from reaper.syntax_profiles import (  # noqa: E402
    KA_KEYWORD_ALIASES,
    MOST_UK_KEYWORD_ALIASES,
    REAPER_KEYWORD_ALIASES,
)


def _load_json(path: Path, label: str, errors: list[str]):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        errors.append(f"cannot load {label}: {exc}")
        return None


def _most_map(manifest: dict, errors: list[str]) -> tuple[dict[str, str], list[dict]]:
    entries = manifest.get("aliases")
    if not isinstance(entries, list):
        errors.append("МОСТ aliases must be a list")
        return {}, []
    result: dict[str, str] = {}
    for entry in entries:
        if not isinstance(entry, dict):
            errors.append("МОСТ contains a non-object alias")
            continue
        source = entry.get("source")
        canonical = entry.get("canonical")
        if not isinstance(source, str) or not source or not isinstance(canonical, str) or not canonical:
            errors.append("МОСТ contains an invalid source/canonical mapping")
            continue
        if source in result:
            errors.append(f"МОСТ contains duplicate source spelling: {source}")
        result[source] = canonical
        if entry.get("support") not in {"runtime", "lexical_reserved"}:
            errors.append(f"МОСТ has unsupported maturity for {source}: {entry.get('support')!r}")
    return result, entries


def _c_alias_map(source: str, table_name: str, errors: list[str]) -> dict[str, str]:
    marker = rf"\b{re.escape(table_name)}\s*\[\]\s*=\s*\{{([\s\S]*?)\n\}};"
    match = re.search(marker, source)
    if not match:
        errors.append(f"C17 alias table {table_name} is missing")
        return {}
    pairs = re.findall(r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*\}', match.group(1))
    result = dict(pairs)
    if len(result) != len(pairs):
        errors.append(f"C17 alias table {table_name} contains duplicate spellings")
    return result


def _grammar_aliases(grammar: dict, label: str, errors: list[str]) -> str:
    try:
        value = grammar["repository"]["keywords"]["patterns"][0]["match"]
        if not isinstance(value, str):
            raise TypeError("keyword pattern is not text")
        return value
    except (KeyError, IndexError, TypeError) as exc:
        errors.append(f"{label} TextMate keyword grammar is invalid: {exc}")
        return ""


def validate(root: Path = ROOT) -> list[str]:
    errors: list[str] = []
    most_manifest = _load_json(root / "language" / "most_keyword_aliases.json", "МОСТ alias registry", errors)
    ka_manifest = _load_json(root / "language" / "ka_keyword_aliases.json", "КА alias registry", errors)
    canon = _load_json(root / "language" / "language-canon.v1.json", "language canon", errors)
    most_profile = _load_json(root / "language" / "most_russian_native_profile.json", "МОСТ native profile", errors)
    most_grammar = _load_json(root / "editors" / "vscode" / "syntaxes" / "most.tmLanguage.json", "МОСТ TextMate grammar", errors)
    ka_grammar = _load_json(root / "editors" / "vscode" / "syntaxes" / "ka.tmLanguage.json", "КА TextMate grammar", errors)
    try:
        c_lexer = (root / "src" / "lexer.c").read_text(encoding="utf-8")
        c_ka = (root / "src" / "ka_profile.c").read_text(encoding="utf-8")
    except OSError as exc:
        errors.append(f"cannot load native C alias implementation: {exc}")
        c_lexer = ""
        c_ka = ""

    if any(item is None for item in (
        most_manifest, ka_manifest, canon, most_profile, most_grammar, ka_grammar
    )):
        return errors

    most_map, most_entries = _most_map(most_manifest, errors)
    ka_map = ka_manifest.get("aliases")
    if not isinstance(ka_map, dict) or any(
        not isinstance(source, str) or not source
        or not isinstance(canonical, str) or not canonical
        for source, canonical in (ka_map.items() if isinstance(ka_map, dict) else ())
    ):
        errors.append("strict КА aliases must be a source-to-canonical object")
        ka_map = {}
    else:
        ka_map = dict(ka_map)

    if most_manifest.get("schema") != "most-keyword-aliases/v1":
        errors.append("unsupported МОСТ alias manifest schema")
    if ka_manifest.get("schema") != "ka-keyword-aliases/v1":
        errors.append("unsupported КА alias manifest schema")
    if len(most_entries) != 108 or len(ka_entries) != 108:
        errors.append(f"expected 108 paired aliases, found МОСТ={len(most_entries)}, КА={len(ka_entries)}")

    def maturity_counts(entries: list[dict]) -> dict[str, int]:
        return {
            state: sum(item.get("support") == state for item in entries)
            for state in ("runtime", "lexical_reserved")
        }

    expected_counts = {"runtime": 51, "lexical_reserved": 57}
    if maturity_counts(most_entries) != expected_counts:
        errors.append(f"МОСТ maturity distribution must be {expected_counts}")
    if maturity_counts(ka_entries) != expected_counts:
        errors.append(f"КА maturity distribution must be {expected_counts}")

    most_pairs = [(item.get("canonical"), item.get("support")) for item in most_entries]
    ka_pairs = [(item.get("canonical"), item.get("support")) for item in ka_entries]
    if most_pairs != ka_pairs:
        errors.append("МОСТ and КА canonical token/maturity coverage differs")

    if most_map != REAPER_KEYWORD_ALIASES:
        errors.append("Python REAPER_KEYWORD_ALIASES differs from the МОСТ registry")
    if _c_alias_map(c_lexer, "russian_aliases", errors) != most_map:
        errors.append("native C russian_aliases differs from the МОСТ registry")

    # KA_KEYWORD_ALIASES is the historical 102-entry vocabulary catalogue;
    # the active .ka source profile is the strict 22-entry MOST_UK map.
    if len(KA_KEYWORD_ALIASES) != 102:
        errors.append(f"Ukrainian lexical catalogue must contain 102 entries, found {len(KA_KEYWORD_ALIASES)}")
    elif Counter(KA_KEYWORD_ALIASES.values()) != Counter(most_map.values()):
        errors.append("Ukrainian lexical catalogue canonical coverage differs from МОСТ")
    if ka_map != MOST_UK_KEYWORD_ALIASES:
        errors.append("strict .ka registry differs from the active Python MOST_UK profile")
    if len(ka_map) != 22:
        errors.append(f"strict .ka profile must contain 22 executable aliases, found {len(ka_map)}")
    if _c_alias_map(c_ka, "ka_keyword_aliases", errors) != ka_map:
        errors.append("native strict ka_keyword_aliases differs from the .ka JSON registry")

    legacy_uk = _c_alias_map(c_lexer, "ukrainian_aliases", errors)
    if any(legacy_uk.get(source) != canonical for source, canonical in ka_map.items()):
        errors.append("legacy C Ukrainian compatibility map is missing a strict .ka alias")

    keyword_match = re.search(
        r"static const char \*const keywords\[\]\s*=\s*\{([\s\S]*?)\n\};",
        c_lexer,
    )
    if not keyword_match:
        errors.append("native C keyword table is missing")
    else:
        native_keywords = set(re.findall(r'"([^"]+)"', keyword_match.group(1)))
        required = set(most_map) | set(ka_map) | set(most_map.values()) | set(ka_map.values())
        if not required.issubset(native_keywords):
            errors.append("native C keyword table is missing an alias or canonical keyword")

    most_pattern = _grammar_aliases(most_grammar, "МОСТ", errors)
    ka_pattern = _grammar_aliases(ka_grammar, "КА", errors)
    for label, mapping, pattern in (
        ("МОСТ", most_map, most_pattern),
        ("КА", ka_map, ka_pattern),
    ):
        missing = [word for word in mapping if word not in pattern]
        if missing:
            errors.append(f"{label} TextMate grammar is missing aliases: {missing[:8]}")

    ka_rows = [row for row in canon.get("profiles", []) if row.get("id") == "ka"]
    if len(ka_rows) != 1:
        errors.append(f"language canon must contain exactly one KA profile row, found {len(ka_rows)}")
    elif (
        ka_rows[0].get("alias_count") != 22
        or ka_rows[0].get("runtime_alias_count") != 22
        or ka_rows[0].get("lexical_reserved_alias_count") != 0
    ):
        errors.append("language canon KA row must describe 22 active aliases and no reserved aliases")

    principles = most_profile.get("principles")
    if most_profile.get("principle_count") != 20 or not isinstance(principles, list) or len(principles) != 20:
        errors.append("МОСТ native profile must contain exactly 20 principles")
    elif len({item.get("id") for item in principles}) != 20:
        errors.append("МОСТ native profile principle IDs must be unique")
    rights = most_profile.get("rights", {})
    for key in ("author_and_contributor_rights", "third_party_rights", "ownership_boundary"):
        if not rights.get(key):
            errors.append(f"МОСТ rights.{key} must be documented")

    return errors


def main() -> int:
    errors = validate()
    if errors:
        for error in errors:
            print(f"ERROR: {error}")
        return 1
    print("МОСТ/КА parity valid: 108 paired aliases, 51 runtime, 57 lexical reservations.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
