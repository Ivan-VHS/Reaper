#!/usr/bin/env python3
"""Validate the shared MORA SVG sprite without third-party dependencies."""
from __future__ import annotations

import argparse
import sys
from pathlib import Path
from xml.etree import ElementTree as ET

SVG_NS = "{http://www.w3.org/2000/svg}"
REQUIRED = {
    "mora-home", "mora-grid", "mora-search", "mora-settings", "mora-history",
    "mora-folder", "mora-terminal", "mora-play", "mora-pause", "mora-stop",
    "mora-refresh", "mora-check", "mora-alert", "mora-info", "mora-device",
    "mora-audio", "mora-wave", "mora-proof", "mora-command", "mora-lock",
    "mora-export", "mora-plus", "mora-close", "mora-back", "mora-chevron", "mora-eye",
}


def validate_sprite(path: Path) -> list[str]:
    try:
        root = ET.parse(path).getroot()
    except (OSError, ET.ParseError) as exc:
        return [f"cannot parse SVG sprite: {exc}"]
    errors: list[str] = []
    if root.tag != SVG_NS + "svg":
        errors.append("sprite root must be an SVG element")
    symbols = root.findall(SVG_NS + "symbol")
    ids = [symbol.get("id", "") for symbol in symbols]
    if len(ids) != len(set(ids)):
        errors.append("symbol ids must be unique")
    if not REQUIRED.issubset(set(ids)):
        errors.append("sprite is missing required MORA v1 symbol ids")
    if len(symbols) < len(REQUIRED):
        errors.append(f"sprite needs at least {len(REQUIRED)} symbols")
    for symbol in symbols:
        if symbol.get("viewBox") != "0 0 24 24":
            errors.append(f"{symbol.get('id')}: canonical viewBox must be 0 0 24 24")
        if not list(symbol):
            errors.append(f"{symbol.get('id')}: symbol must contain vector geometry")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sprite", required=True)
    args = parser.parse_args()
    errors = validate_sprite(Path(args.sprite))
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("MORA_ICONOGRAPHY_V1:PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
