#!/usr/bin/env python3
"""Validate the shared IVHS Triad 22 palette without third-party dependencies."""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path


def luminance(value: str) -> float:
    if not re.fullmatch(r"#[0-9A-Fa-f]{6}", value):
        raise ValueError(f"invalid color token: {value!r}")
    channels = [int(value[index:index + 2], 16) / 255.0 for index in (1, 3, 5)]
    linear = [
        channel / 12.92 if channel <= 0.04045
        else ((channel + 0.055) / 1.055) ** 2.4
        for channel in channels
    ]
    return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]


def contrast_ratio(foreground: str, background: str) -> float:
    first, second = sorted((luminance(foreground), luminance(background)), reverse=True)
    return (first + 0.05) / (second + 0.05)


def main() -> int:
    source = Path(__file__).with_name("ivhs-color-system-v1.json")
    try:
        data = json.loads(source.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        print(f"IVHS_COLOR_SYSTEM: FAIL: {error}", file=sys.stderr)
        return 1

    failures: list[str] = []
    palette = data.get("palette")
    if not isinstance(palette, list) or len(palette) != 22:
        failures.append("palette must contain exactly 22 entries")
    else:
        numbers = [entry.get("number") for entry in palette]
        names = [entry.get("name") for entry in palette]
        hexes = [entry.get("hex") for entry in palette]
        if numbers != list(range(1, 23)):
            failures.append("palette numbers must be consecutive 1..22")
        if len(set(names)) != 22 or len(set(hexes)) != 22:
            failures.append("palette names and hex values must be unique")
        for color in hexes:
            try:
                luminance(color)
            except (TypeError, ValueError) as error:
                failures.append(str(error))

    semantic = data.get("semantic", {})
    dark = semantic.get("dark", {})
    light = semantic.get("light", {})
    required = ("page", "surface", "text", "textSecondary", "textMuted", "accent", "warning", "warningText")
    for mode_name, mode in (("dark", dark), ("light", light)):
        for token in required:
            if token not in mode:
                failures.append(f"{mode_name} theme missing {token}")
        if all(token in mode for token in required):
            pairs = (
                ("text", "page"), ("text", "surface"),
                ("textSecondary", "surface"), ("textMuted", "page"),
                ("warningText", "warning"), ("warningText", "accent"),
            )
            for foreground, background in pairs:
                try:
                    ratio = contrast_ratio(mode[foreground], mode[background])
                except (TypeError, ValueError) as error:
                    failures.append(f"{mode_name} {foreground}/{background}: {error}")
                    continue
                if ratio < 4.5:
                    failures.append(
                        f"{mode_name} {foreground}/{background}: {ratio:.2f}:1 < 4.5:1"
                    )

    if failures:
        for failure in failures:
            print(f"IVHS_COLOR_SYSTEM: FAIL: {failure}", file=sys.stderr)
        return 1

    print("IVHS_COLOR_SYSTEM: PASS (22 colors; dark/light semantic contrast pairs >= 4.5:1)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
