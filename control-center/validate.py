#!/usr/bin/env python3
"""Validate Control Center metadata and native application entrypoints."""
from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FILE = Path(__file__).with_name("catalog.json")
NATIVE_KONTEXA_FILES = (
    "kontexa/desktop.py",
    "kontexa/desktop_contract.py",
    "kontexa/server.py",
    "kontexa/engine.py",
    "kontexa/provider.py",
    "tests/test_kontexa_desktop.py",
)


def resolve_repository_path(value: object) -> Path | None:
    if not isinstance(value, str) or not value.strip():
        return None
    target = (ROOT / value).resolve()
    try:
        target.relative_to(ROOT.resolve())
    except ValueError:
        return None
    return target


def main() -> int:
    try:
        data = json.loads(FILE.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"catalog error: {exc}", file=sys.stderr)
        return 2

    errors: list[str] = []
    if data.get("schema") != "ivhs.control-center.v1":
        errors.append("unsupported Control Center schema")
    if data.get("repo") != "Ivan-VHS/Reaper":
        errors.append("catalogue repository identity mismatch")

    main_app = data.get("mainApplication", {})
    if not isinstance(main_app, dict):
        errors.append("mainApplication must be an object")
    else:
        main_path = main_app.get("path")
        main_target = resolve_repository_path(main_path)
        if main_target is None or not main_target.is_file():
            errors.append("Reaper Studio main desktop entrypoint missing")
        elif main_path != "reaper_desktop.py":
            errors.append("main application must remain Reaper Studio")

    for relative_path in NATIVE_KONTEXA_FILES:
        target = resolve_repository_path(relative_path)
        if target is None or not target.is_file():
            errors.append(f"missing native Kontexa asset: {relative_path}")

    native_item_found = False
    group_ids: set[str] = set()
    groups = data.get("groups")
    if not isinstance(groups, list) or not groups:
        errors.append("catalogue has no component groups")
        groups = []

    for group in groups:
        if not isinstance(group, dict):
            errors.append("invalid component group")
            continue
        group_id = group.get("id")
        if not isinstance(group_id, str) or not group_id or group_id in group_ids:
            errors.append(f"invalid or duplicate group id: {group_id!r}")
        else:
            group_ids.add(group_id)
        items = group.get("items")
        if not isinstance(items, list):
            errors.append(f"group {group_id!r} has no item list")
            continue
        for item in items:
            if not isinstance(item, dict):
                errors.append(f"group {group_id!r} has invalid item")
                continue
            relative_path = item.get("path")
            target = resolve_repository_path(relative_path)
            if target is None or not target.exists():
                errors.append(f"missing or unsafe path: {relative_path!r}")
            if relative_path == "kontexa/desktop.py" and item.get("name") == "Kontexa Native Workbench":
                native_item_found = True

    if not native_item_found:
        errors.append("native Kontexa Workbench is missing from the application catalogue")

    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1

    preview = FILE.parent / "index.html"
    print(
        f"Control Center OK: {data['repo']} · {len(groups)} layers · "
        f"{sum(len(group.get('items', [])) for group in groups)} entries · "
        f"native Kontexa verified · HTML preview "
        f"{'available' if preview.is_file() else 'not installed'}."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
