#!/usr/bin/env python3
"""Reject new foreign UI source files until their Reaper/Pytyliki replacement exists."""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path
from typing import Any

FRONTEND_SUFFIXES = {
    ".html", ".htm", ".xhtml", ".css", ".scss", ".sass", ".less",
    ".slint", ".qml", ".xaml", ".vue", ".svelte", ".astro",
}
JS_SUFFIXES = {".js", ".jsx", ".mjs", ".cjs", ".ts", ".tsx"}
GUI_IMPORTS = re.compile(
    r"(?im)^\s*(?:import\s+(?:tkinter(?:\.\w+)*|PySide\d*(?:\.\w+)*|"
    r"PyQt\d*(?:\.\w+)*|wx(?:\.\w+)*|kivy(?:\.\w+)*|"
    r"customtkinter(?:\.\w+)*|dearpygui(?:\.\w+)*)"
    r"|from\s+(?:tkinter(?:\.\w+)*|PySide\d*(?:\.\w+)*|"
    r"PyQt\d*(?:\.\w+)*|wx(?:\.\w+)*|kivy(?:\.\w+)*|"
    r"customtkinter(?:\.\w+)*|dearpygui(?:\.\w+)*)\s+import)\b"
)
RUST_UI = re.compile(
    r"(?i)\b(?:slint|tauri|iced|egui|eframe|gtk4?|dioxus|yew)::"
)
BROWSER_UI = re.compile(
    r"(?i)(?:\bdocument\s*\.\s*(?:querySelector|getElementById|createElement|createTextNode|body|documentElement)"
    r"|\bwindow\s*\.\s*(?:document|customElements|addEventListener)"
    r"|\bcustomElements\s*\.\s*define\b|\bHTMLElement\b|\bcreateRoot\s*\()"
)
JS_FRAMEWORKS = re.compile(
    r"""(?i)(?:\bfrom\s*["'](?:react|react-dom|preact|vue|svelte|solid-js|"""
    r"""@angular/core|lit|@builder.io/qwik|next|nuxt)(?:/[^"']*)?["']"""
    r"""|\brequire\s*\(\s*["'](?:react|react-dom|preact|vue|svelte|solid-js|"""
    r"""@angular/core|lit|@builder.io/qwik|next|nuxt)(?:/[^"']*)?["']\s*\))"""
)
PACKAGE_UI = re.compile(
    r'''(?im)^\s*["']?(?:react|react-dom|preact|vue|svelte|@sveltejs/kit|solid-js|'''
    r'''@angular/core|lit|@builder.io/qwik|vite|next|nuxt|@tauri-apps/api|'''
    r'''slint|iced|egui)["']?\s*[:=]'''
)
IGNORED_PREFIXES = {".github", "docs", "tests", "test", "conformance", "fixtures"}
REQUIRED_EVIDENCE = {
    "source_inventory",
    "internal_parse",
    "semantic_parity",
    "typed_ir",
    "renderer_parity",
    "interaction_parity",
    "accessibility_parity",
    "resource_and_capability_policy",
    "differential_tests",
    "target_build",
    "rollback_validation",
}


def _source_paths(inventory: dict[str, Any]) -> set[str]:
    paths: set[str] = set()
    for surface in inventory.get("surfaces", []):
        for path in surface.get("source_files", []):
            paths.add(Path(path).as_posix())
    return paths


def _fully_retired(path: str, inventory: dict[str, Any]) -> bool:
    receipts = inventory.get("retirement_receipts", {})
    receipt = receipts.get(path) if isinstance(receipts, dict) else None
    if not isinstance(receipt, dict):
        return False
    evidence = receipt.get("evidence")
    return (
        receipt.get("status") == "verified"
        and isinstance(evidence, list)
        and REQUIRED_EVIDENCE.issubset(set(evidence))
    )


def _ignored(path: str) -> bool:
    parts = Path(path).parts
    return bool(parts and parts[0] in IGNORED_PREFIXES)


def _read_text(root: Path, path: str) -> str:
    try:
        candidate = (root / path).resolve(strict=True)
        if root.resolve() not in candidate.parents:
            return ""
        if not candidate.is_file() or candidate.stat().st_size > 2 * 1024 * 1024:
            return ""
        return candidate.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""


def _is_frontend_content(path: str, content: str) -> bool:
    if _ignored(path):
        return False
    suffix = Path(path).suffix.lower()
    if suffix in FRONTEND_SUFFIXES:
        return True
    if suffix in JS_SUFFIXES:
        return bool(BROWSER_UI.search(content) or JS_FRAMEWORKS.search(content))
    if suffix == ".py":
        return bool(GUI_IMPORTS.search(content))
    if suffix == ".rs":
        return bool(RUST_UI.search(content))
    if suffix in {".json", ".toml"} and Path(path).name.lower() in {
        "package.json", "cargo.toml", "tauri.conf.json",
    }:
        return bool(PACKAGE_UI.search(content))
    return False


def _is_frontend_source(path: str, root: Path) -> bool:
    return _is_frontend_content(path, _read_text(root, path))


INVENTORY_IGNORED_PREFIXES = {".github", "tests", "test", "conformance", "fixtures"}


def _ignored_for_inventory(path: str) -> bool:
    parts = Path(path).parts
    return bool(parts and parts[0] in INVENTORY_IGNORED_PREFIXES)


def validate_inventory_coverage(
    inventory: dict[str, Any], root: Path, tracked_paths: list[str]
) -> list[str]:
    """Require every tracked application frontend source to have an inventory entry."""
    indexed_paths = _source_paths(inventory)
    missing: list[str] = []

    for raw_path in tracked_paths:
        path = Path(raw_path).as_posix()
        if _ignored_for_inventory(path):
            continue

        suffix = Path(path).suffix.lower()
        tracked_source = (
            suffix in FRONTEND_SUFFIXES
            or suffix in {".js", ".jsx", ".ts", ".tsx"}
            or _is_frontend_source(path, root)
        )
        if tracked_source and path not in indexed_paths:
            missing.append(path)

    return [
        f"{path}: tracked frontend source is missing from .vhs/frontend-migration.v1.json"
        for path in sorted(set(missing))
    ]


def _deleted_frontend_paths(
    changes: list[tuple[str, str]], base: str, root: Path
) -> set[str]:
    deleted: set[str] = set()
    for status, raw_path in changes:
        if status != "D":
            continue
        path = Path(raw_path).as_posix()
        if _ignored(path):
            continue
        if Path(path).suffix.lower() in FRONTEND_SUFFIXES:
            deleted.add(path)
            continue
        result = subprocess.run(
            ["git", "show", f"{base}:{path}"],
            cwd=root,
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
        if result.returncode == 0 and _is_frontend_content(path, result.stdout):
            deleted.add(path)
    return deleted


def _changed_paths(base: str, root: Path) -> list[tuple[str, str]]:
    command = [
        "git", "diff", "--name-status", "-z", "--diff-filter=ACDMR",
        f"{base}...HEAD",
    ]
    result = subprocess.run(
        command, cwd=root, check=True, capture_output=True, text=True,
        encoding="utf-8", errors="replace",
    )
    fields = result.stdout.split("\0")
    changes: list[tuple[str, str]] = []
    index = 0
    while index < len(fields):
        status = fields[index]
        index += 1
        if not status:
            continue
        kind = status[0]
        if kind in {"R", "C"}:
            if index + 1 >= len(fields):
                raise ValueError("truncated rename/copy record from git diff")
            old_path, new_path = fields[index], fields[index + 1]
            index += 2
            if old_path:
                changes.append(("D" if kind == "R" else "C", old_path))
            if new_path:
                changes.append(("A" if kind == "R" else "C", new_path))
        else:
            if index >= len(fields):
                raise ValueError("truncated path record from git diff")
            path = fields[index]
            index += 1
            if path:
                changes.append((kind, path))
    return changes


def validate_changes(
    changes: list[tuple[str, str]],
    inventory: dict[str, Any],
    root: Path,
    base_inventory: dict[str, Any] | None = None,
    base_frontend_paths: set[str] | None = None,
) -> list[str]:
    # Only base-branch entries count as existing legacy sources. Adding a path
    # to the PR inventory cannot grandfather a new frontend.
    legacy_paths = _source_paths(base_inventory or inventory)
    deleted_frontends = base_frontend_paths or set()
    errors: list[str] = []

    for status, raw_path in changes:
        path = Path(raw_path).as_posix()
        is_legacy = path in legacy_paths or path in deleted_frontends

        if status == "D" and is_legacy and not _fully_retired(path, inventory):
            errors.append(
                f"{path}: legacy frontend removal is blocked until all "
                "eleven migration evidence items are recorded"
            )
            continue

        if status in {"A", "C"} and _is_frontend_source(path, root) and not is_legacy:
            errors.append(
                f"{path}: new foreign frontend source is blocked; author UI "
                "semantics in Reaper and native host/rendering mechanisms in Pytyliki"
            )
            continue

        if status == "M" and _is_frontend_source(path, root) and not is_legacy:
            errors.append(
                f"{path}: foreign frontend source is not in the base inventory; "
                "register existing legacy sources before changing them"
            )

    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", required=True, help="Git base ref, e.g. origin/main")
    parser.add_argument("--inventory", default=".vhs/frontend-migration.v1.json")
    args = parser.parse_args()
    root = Path.cwd()
    try:
        inventory_path = Path(args.inventory)
        inventory = json.loads((root / inventory_path).read_text(encoding="utf-8"))
        base_blob = subprocess.run(
            ["git", "show", f"{args.base}:{inventory_path.as_posix()}"],
            cwd=root, check=True, capture_output=True, text=True,
            encoding="utf-8", errors="replace",
        )
        base_inventory = json.loads(base_blob.stdout)
        changes = _changed_paths(args.base, root)
        tracked_result = subprocess.run(
            ["git", "ls-files", "-z"],
            cwd=root,
            check=True,
            capture_output=True,
        )
        tracked_paths = [
            path.decode("utf-8", errors="replace")
            for path in tracked_result.stdout.split(b"\\0")
            if path
        ]
        coverage_errors = validate_inventory_coverage(inventory, root, tracked_paths)
        deleted_frontends = _deleted_frontend_paths(changes, args.base, root)
        errors = coverage_errors + validate_changes(
            changes, inventory, root, base_inventory, deleted_frontends
        )
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"UI_MIGRATION_GATE:FAIL: {error}", file=sys.stderr)
        return 2
    if errors:
        for error in errors:
            print(f"UI_MIGRATION_GATE:BLOCK: {error}", file=sys.stderr)
        return 1
    print(f"UI_MIGRATION_GATE:PASS ({len(changes)} changed paths inspected)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
