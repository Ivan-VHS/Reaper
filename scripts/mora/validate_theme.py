#!/usr/bin/env python3
"""Validate MORA v3 token parity, accessibility and interaction invariants."""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

SCHEMA_ID = "mora.theme.v1"
DESIGN_MANIFEST = "Future Dirty Swag & Uptown Bounce 2026"
COLOR_RE = re.compile(r"^#[0-9A-Fa-f]{6}(?:[0-9A-Fa-f]{2})?$")
PALETTE_ROLES = (
    "page", "canvas", "shell", "surface", "elevated", "text", "secondary",
    "muted", "brand", "brandHover", "onBrand", "secondaryAccent",
    "onSecondaryAccent", "border", "selection", "danger", "onDanger",
    "success", "warning", "error", "info",
)


def luminance(value: str) -> float:
    if not isinstance(value, str) or not COLOR_RE.fullmatch(value):
        raise ValueError(f"invalid color: {value!r}")
    raw = value[1:7]
    channels = [int(raw[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    linear = [
        channel / 12.92 if channel <= 0.04045
        else ((channel + 0.055) / 1.055) ** 2.4
        for channel in channels
    ]
    return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]


def contrast(foreground: str, background: str) -> float:
    first, second = sorted((luminance(foreground), luminance(background)), reverse=True)
    return (first + 0.05) / (second + 0.05)


def validate_theme(theme: object) -> list[str]:
    errors: list[str] = []
    if not isinstance(theme, dict):
        return ["theme must be a JSON object"]
    if theme.get("schema") != SCHEMA_ID:
        errors.append(f"schema must be {SCHEMA_ID}")
    if theme.get("name") != "MORA" or theme.get("version") != 3:
        errors.append("theme identity must be MORA version 3")
    if theme.get("designManifest") != DESIGN_MANIFEST:
        errors.append("designManifest must match the 2026 visual direction")

    palettes = theme.get("palettes")
    if not isinstance(palettes, dict):
        errors.append("palettes must be an object")
        palettes = {}
    for mode in ("dark", "light"):
        palette = palettes.get(mode)
        if not isinstance(palette, dict):
            errors.append(f"missing canonical MORA {mode} palette")
            continue
        for role in PALETTE_ROLES:
            value = palette.get(role)
            if not isinstance(value, str) or not COLOR_RE.fullmatch(value):
                errors.append(f"{mode}.{role} must be a #RRGGBB or #RRGGBBAA color")
        if all(isinstance(palette.get(k), str) and COLOR_RE.fullmatch(palette[k]) for k in ("text", "page", "surface", "muted", "brand", "onBrand", "secondaryAccent", "onSecondaryAccent", "success", "warning", "error", "info")):
            pairs = (
                ("text", "page", 4.5), ("text", "surface", 4.5),
                ("muted", "page", 4.5), ("onBrand", "brand", 4.5),
                ("onSecondaryAccent", "secondaryAccent", 4.5),
                ("success", "page", 4.5), ("warning", "page", 4.5),
                ("error", "page", 4.5), ("info", "page", 4.5),
            )
            for foreground, background, minimum in pairs:
                try:
                    ratio = contrast(palette[foreground], palette[background])
                    if ratio < minimum:
                        errors.append(f"{mode}.{foreground}/{background} contrast {ratio:.2f}:1 is below {minimum}:1")
                except ValueError as exc:
                    errors.append(str(exc))

    if theme.get("gridPx") != 8:
        errors.append("gridPx must remain 8")
    spacing = theme.get("spacing")
    if not isinstance(spacing, list) or not all(isinstance(x, int) and x > 0 for x in spacing) or not {4, 8, 12, 16, 24, 32, 48}.issubset(set(spacing)):
        errors.append("spacing must include the shared 4/8/12/16/24/32/48 px scale")
    interaction = theme.get("interaction")
    if not isinstance(interaction, dict) or interaction.get("minimumTargetPx") != 44 or not isinstance(interaction.get("focusRingPx"), (int, float)) or interaction.get("focusRingPx") < 2:
        errors.append("interaction must provide 44 px targets and at least a 2 px focus ring")
    motion = theme.get("motion")
    if not isinstance(motion, dict) or motion.get("reducedMotionMs") != 0 or not isinstance(motion.get("ecoVisualsMaxMs"), int) or motion.get("ecoVisualsMaxMs") > 80:
        errors.append("motion must honor reduced motion and cap eco visuals at 80 ms")
    accents = theme.get("productAccents")
    if not isinstance(accents, dict) or not accents:
        errors.append("productAccents must declare at least one product identity accent")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--theme", required=True, help="path to mora/theme.json")
    args = parser.parse_args()
    try:
        theme = json.loads(Path(args.theme).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"MORA theme read failed: {exc}", file=sys.stderr)
        return 2
    errors = validate_theme(theme)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("MORA_THEME_V3:PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
