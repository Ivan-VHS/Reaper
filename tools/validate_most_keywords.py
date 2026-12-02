#!/usr/bin/env python3
"""Validate the deprecated MOST alias archive and active ASCII-only Reaper input."""

from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def validate(root: Path = ROOT) -> list[str]:
    errors: list[str] = []
    try:
        manifest = json.loads((root / "language/most_keyword_aliases.json").read_text(encoding="utf-8"))
        profile = json.loads((root / "language/most_russian_native_profile.json").read_text(encoding="utf-8"))
        features = json.loads((root / "language/features.json").read_text(encoding="utf-8"))
        lexer_source = (root / "reaper/lexer.py").read_text(encoding="utf-8")
        service_source = (root / "reaper/language_service.py").read_text(encoding="utf-8")
        c_source = (root / "src/lexer.c").read_text(encoding="utf-8")
    except (OSError, json.JSONDecodeError) as exc:
        return [f"cannot load MOST archive or active language sources: {exc}"]

    entries = manifest.get("aliases")
    if manifest.get("schema") != "most-keyword-aliases/v1":
        errors.append("unsupported historical alias manifest schema")
    if not isinstance(entries, list) or len(entries) != 54:
        errors.append("historical alias catalogue must retain exactly 54 entries")
        entries = entries if isinstance(entries, list) else []
    sources = [entry.get("source") for entry in entries]
    if len(set(sources)) != len(sources):
        errors.append("historical source spellings must be unique")
    if any(entry.get("support") != "legacy_reference" for entry in entries):
        errors.append("all archived aliases must use legacy_reference support status")
    if not str(manifest.get("normalization", "")).startswith("DEPRECATED"):
        errors.append("alias manifest must be marked deprecated")

    principles = profile.get("principles")
    if profile.get("principle_count") != 20 or not isinstance(principles, list) or len(principles) != 20:
        errors.append("MOST archive must preserve exactly 20 principles")
    elif len({item.get("id") for item in principles}) != 20:
        errors.append("MOST archive principle IDs must remain unique")
    elif any(item.get("status") != "deprecated" for item in principles):
        errors.append("all MOST principles must be historical/deprecated")
    if "deprecated" not in profile.get("status_legend", {}):
        errors.append("MOST profile must define its deprecated status")

    rights = profile.get("rights", {})
    for key in ("author_and_contributor_rights", "third_party_rights", "ownership_boundary"):
        if not rights.get(key):
            errors.append(f"rights.{key} must remain documented")

    deprecated_features = [
        item for item in features.get("features", [])
        if str(item.get("id", "")).startswith("MOST-RU-")
    ]
    if not deprecated_features or any(item.get("status") != "deprecated" for item in deprecated_features):
        errors.append("all MOST-RU feature entries must be deprecated")
    if "KEYWORD_ALIASES" in lexer_source or "russian_aliases" in c_source:
        errors.append("active Reaper lexer must not expose a localized alias table")
    if "KEYWORD_ALIASES" in service_source or "DECL_ALIASES" in service_source:
        errors.append("Language Service must not consume localized aliases")

    try:
        import sys
        sys.path.insert(0, str(root))
        from reaper.lexer import LexError, tokenize
        for source in ("пусть value0 := 1", "функция greet(name)", "emit λ", "emit 名"):
            try:
                tokenize(source)
            except LexError:
                pass
            else:
                errors.append(f"active lexer unexpectedly accepted non-ASCII syntax: {source}")
        if tokenize("make value0 := 1")[0].kind != "MAKE":
            errors.append("active lexer does not accept canonical ASCII declarations")
        tokens = tokenize('emit "Привіт" # комментарий')
        if not any(token.kind == "STRING" and token.value == "Привіт" for token in tokens):
            errors.append("active lexer must preserve UTF-8 string values")
    except Exception as exc:  # noqa: BLE001
        errors.append(f"active lexer conformance check failed: {exc}")

    return errors


def main() -> int:
    errors = validate()
    if errors:
        for error in errors:
            print(f"ERROR: {error}")
        return 1
    print("MOST archive valid: 54 historical aliases and 20 principles; active Reaper source is ASCII-only.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
