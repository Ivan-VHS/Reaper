#!/usr/bin/env python3
"""Validate exact alias parity across МОСТ, КА, Python, C17 and VS Code."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from reaper.syntax_profiles import KA_KEYWORD_ALIASES, REAPER_KEYWORD_ALIASES  # noqa: E402


def _load_json(path: Path, label: str, errors: list[str]):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        errors.append(f"cannot load {label}: {exc}")
        return None


def _manifest_map(manifest: dict, label: str, errors: list[str]):
    entries = manifest.get("aliases")
    if not isinstance(entries, list):
        errors.append(f"{label}.aliases must be a list")
        return {}, []
    result = {}
    for entry in entries:
        if not isinstance(entry, dict):
            errors.append(f"{label} contains a non-object alias")
            continue
        source = entry.get("source")
        canonical = entry.get("canonical")
        support = entry.get("support")
        if not isinstance(source, str) or not source or not isinstance(canonical, str) or not canonical:
            errors.append(f"{label} contains an invalid source/canonical mapping")
            continue
        if source in result:
            errors.append(f"{label} contains duplicate source spelling: {source}")
        result[source] = canonical
        if support not in {"runtime", "lexical_reserved"}:
            errors.append(f"{label} has unsupported maturity for {source}: {support}")
    return result, entries


def _c_alias_map(source: str, table_name: str, errors: list[str]) -> dict[str, str]:
    marker = rf"static const ReaperKeywordAlias {re.escape(table_name)}\[\]\s*=\s*\{{([\s\S]*?)\n\}};"
    match = re.search(marker, source)
    if not match:
        errors.append(f"C17 {table_name} table is missing")
        return {}
    pairs = re.findall(r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*\}', match.group(1))
    result = dict(pairs)
    if len(result) != len(pairs):
        errors.append(f"C17 {table_name} contains duplicate aliases")
    return result


def validate(root: Path = ROOT) -> list[str]:
    errors: list[str] = []
    most_manifest = _load_json(root / "language" / "most_keyword_aliases.json", "МОСТ alias registry", errors)
    ka_manifest = _load_json(root / "language" / "ka_keyword_aliases.json", "КА alias registry", errors)
    most_profile = _load_json(root / "language" / "most_russian_native_profile.json", "МОСТ native profile", errors)
    most_grammar = _load_json(root / "editors" / "vscode" / "syntaxes" / "most.tmLanguage.json", "МОСТ TextMate grammar", errors)
    ka_grammar = _load_json(root / "editors" / "vscode" / "syntaxes" / "ka.tmLanguage.json", "КА TextMate grammar", errors)
    try:
        c_source = (root / "src" / "lexer.c").read_text(encoding="utf-8")
    except OSError as exc:
        errors.append(f"cannot load C17 lexer: {exc}")
        c_source = ""

    if any(item is None for item in (most_manifest, ka_manifest, most_profile, most_grammar, ka_grammar)):
        return errors

    most_map, most_entries = _manifest_map(most_manifest, "МОСТ", errors)
    ka_map, ka_entries = _manifest_map(ka_manifest, "КА", errors)

    if most_manifest.get("schema") != "most-keyword-aliases/v1":
        errors.append("unsupported МОСТ alias manifest schema")
    if ka_manifest.get("schema") != "ka-keyword-aliases/v1":
        errors.append("unsupported КА alias manifest schema")
    if len(most_entries) != 102 or len(ka_entries) != 102:
        errors.append(f"expected 102 paired aliases, found МОСТ={len(most_entries)}, КА={len(ka_entries)}")

    def maturity_counts(entries: list[dict]) -> dict[str, int]:
        return {
            state: sum(item.get("support") == state for item in entries)
            for state in ("runtime", "lexical_reserved")
        }

    expected_counts = {"runtime": 48, "lexical_reserved": 54}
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
    if ka_map != KA_KEYWORD_ALIASES:
        errors.append("Python KA_KEYWORD_ALIASES differs from the КА registry")

    if _c_alias_map(c_source, "russian_aliases", errors) != most_map:
        errors.append("C17 russian_aliases differs from the МОСТ registry")
    if _c_alias_map(c_source, "ukrainian_aliases", errors) != ka_map:
        errors.append("C17 ukrainian_aliases differs from the КА registry")

    keyword_match = re.search(r"static const char \*const keywords\[\]\s*=\s*\{([\s\S]*?)\n\};", c_source)
    if not keyword_match:
        errors.append("C17 keyword table is missing")
    else:
        native_keywords = set(re.findall(r'"([^"]+)"', keyword_match.group(1)))
        required_words = set(most_map) | set(ka_map) | set(most_map.values()) | set(ka_map.values())
        if not required_words.issubset(native_keywords):
            errors.append("one or more paired aliases/canonical tokens are absent from C17 keyword table")

    for label, editor_grammar, alias_map in (
        ("МОСТ", most_grammar, most_map),
        ("КА", ka_grammar, ka_map),
    ):
        try:
            keyword_pattern = editor_grammar["repository"]["keywords"]["patterns"][0]["match"]
            missing_highlights = [word for word in alias_map if word not in keyword_pattern]
            if missing_highlights:
                errors.append(f"{label} TextMate grammar is missing {len(missing_highlights)} aliases: {missing_highlights[:5]}")
        except (KeyError, IndexError, TypeError):
            errors.append(f"{label} TextMate keyword grammar has an invalid structure")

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
    print("МОСТ/КА parity valid: 102 paired aliases, 48 runtime, 54 lexical reservations.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
