#!/usr/bin/env python3
"""Audit IVHS product profiles and semantic colour contracts without dependencies."""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Any

REPOSITORIES = ("DAK", "Reaper", "Pytyliki", "VentuSample", "OPlague", "SAM",
                "Kaskad", "Kungen", "Potreby", "DIND", "Noi", "Builder-UPT")
PROFILE = "ui-implementation-profile.v1.json"
CONTRACT = "Ivan-VHS/Reaper:docs/IVAN_VHS_STYLE_SYSTEM_V1.md"
HEX = re.compile(r"^#[0-9A-Fa-f]{6}$")
TOKEN_PATHS = (
    "design-system/ivhs-color-system-v1.json",
    "design-system/product-palette.v2.json",
    "design-system/oplague-imperial-blue.v1.json",
    "design-system/sovereign.tokens.v1.json",
    "ui_tokens.json",
    "color-covenant-2026.v1.json",
    "mora/theme.json",
)


def relative_contrast(foreground: str, background: str) -> float:
    """Calculate WCAG relative contrast for #RRGGBB colours."""
    def luminance(value: str) -> float:
        if not isinstance(value, str) or not HEX.fullmatch(value):
            raise ValueError(f"invalid RGB colour: {value!r}")
        channels = [int(value[index:index + 2], 16) / 255.0 for index in (1, 3, 5)]
        linear = [c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in channels]
        return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]
    lighter, darker = sorted((luminance(foreground), luminance(background)), reverse=True)
    return (lighter + 0.05) / (darker + 0.05)


def _themes(payload: Any) -> list[tuple[str, dict[str, Any]]]:
    if not isinstance(payload, dict):
        return []
    result: list[tuple[str, dict[str, Any]]] = []
    for name in ("semantic", "themes", "presentation_modes", "color", "colors"):
        value = payload.get(name)
        if not isinstance(value, dict):
            continue
        if any(key in value for key in ("text", "page", "surface", "canvas")):
            result.append((name, value))
        for theme, roles in value.items():
            if isinstance(roles, dict) and any(key in roles for key in ("text", "page", "surface", "canvas")):
                result.append((f"{name}.{theme}", roles))
    for name in ("dark", "light", "noir", "editorial"):
        roles = payload.get(name)
        if isinstance(roles, dict) and any(key in roles for key in ("text", "page", "surface", "canvas")):
            result.append((name, roles))
    return result


def audit_repository(root: Path, expected: str | None = None) -> dict[str, Any]:
    root = root.resolve()
    name = expected or root.name
    errors: list[str] = []
    warnings: list[str] = []
    checks: list[dict[str, Any]] = []
    profile_path = root / PROFILE
    if not root.is_dir():
        errors.append(f"repository directory does not exist: {root}")
    elif not profile_path.is_file():
        errors.append(f"missing {PROFILE}")
    else:
        try:
            profile = json.loads(profile_path.read_text(encoding="utf-8"))
        except (OSError, UnicodeError, json.JSONDecodeError) as exc:
            profile = None
            errors.append(f"{PROFILE}: cannot read JSON: {exc}")
        if isinstance(profile, dict):
            if profile.get("schema") != "ivhs.ui-implementation-profile.v1":
                errors.append("profile schema must be ivhs.ui-implementation-profile.v1")
            if profile.get("repository") != f"Ivan-VHS/{name}":
                errors.append(f"profile repository must be Ivan-VHS/{name}")
            for key in ("product", "status", "primary_surface"):
                if not isinstance(profile.get(key), str) or not profile[key].strip():
                    errors.append(f"profile field {key} must be a non-empty string")
            renderer = profile.get("renderer")
            for key in ("framework", "language", "platform", "maturity"):
                if not isinstance(renderer, dict) or not isinstance(renderer.get(key), str) or not renderer[key].strip():
                    errors.append(f"profile renderer.{key} must be a non-empty string")
            contracts = profile.get("shared_contracts")
            if not isinstance(contracts, list) or not all(isinstance(x, str) for x in contracts):
                errors.append("profile shared_contracts must be an array of strings")
            elif not any(CONTRACT in item for item in contracts):
                warnings.append(f"profile does not reference {CONTRACT}")
            for key in ("supporting_stack", "owned_surfaces", "guardrails", "next_steps", "validation"):
                if not isinstance(profile.get(key), list) or not profile[key]:
                    errors.append(f"profile field {key} must be a non-empty array")

    token_files = [root / item for item in TOKEN_PATHS if (root / item).is_file()]
    if not token_files:
        warnings.append("no recognised local token file found; palette audit skipped")
    for path in token_files:
        try:
            payload = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, UnicodeError, json.JSONDecodeError) as exc:
            errors.append(f"{path.relative_to(root)}: invalid JSON: {exc}")
            continue
        themes = _themes(payload)
        if not themes:
            warnings.append(f"{path.relative_to(root)}: no recognised semantic theme object; structural JSON check only")
        for theme, roles in themes:
            foreground = roles.get("text")
            backgrounds = [key for key in ("page", "surface", "canvas") if key in roles]
            if not isinstance(foreground, str) or not backgrounds:
                continue
            for key in backgrounds:
                try:
                    ratio = relative_contrast(foreground, str(roles[key]))
                except ValueError as exc:
                    errors.append(f"{path.relative_to(root)} [{theme}]: {exc}")
                    continue
                checks.append({"file": path.relative_to(root).as_posix(), "theme": theme,
                               "pair": f"text/{key}", "ratio": round(ratio, 2), "minimum": 4.5})
                if ratio < 4.5:
                    errors.append(f"{path.relative_to(root)} [{theme}]: text/{key} contrast {ratio:.2f}:1 < 4.5:1")
    return {"repository": f"Ivan-VHS/{name}", "errors": errors, "warnings": warnings,
            "palette_files": [p.relative_to(root).as_posix() for p in token_files],
            "contrast_checks": checks}


def audit_portfolio(root: Path) -> dict[str, Any]:
    results = [audit_repository(root / name, name) for name in REPOSITORIES]
    return {"schema": "ivan-vhs.portfolio-style-audit.v1", "repository_count": len(results),
            "error_count": sum(len(x["errors"]) for x in results),
            "warning_count": sum(len(x["warnings"]) for x in results), "repositories": results}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Audit Ivan-VHS profiles and local semantic palettes.")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--repo-root", type=Path, help="audit one repository checkout")
    group.add_argument("--portfolio-root", type=Path, help="audit sibling checkouts of all 12 repositories")
    parser.add_argument("--format", choices=("text", "json"), default="text")
    parser.add_argument("--strict", action="store_true", help="fail on warnings as well as errors")
    args = parser.parse_args(argv)
    report = audit_portfolio(args.portfolio_root) if args.portfolio_root else audit_repository(args.repo_root or Path.cwd())
    repositories = report.get("repositories", [report])
    for item in repositories:
        status = "FAIL" if item["errors"] else ("WARN" if item["warnings"] else "PASS")
        if args.format == "text":
            print(f"[{status}] {item['repository']}")
            for error in item["errors"]:
                print(f"  ERROR: {error}")
            for warning in item["warnings"]:
                print(f"  WARN: {warning}")
            if item["contrast_checks"]:
                print(f"  contrast pairs: {len(item['contrast_checks'])}")
    if args.format == "json":
        print(json.dumps(report, ensure_ascii=False, indent=2))
    errors = sum(len(x["errors"]) for x in repositories)
    warnings = sum(len(x["warnings"]) for x in repositories)
    return 1 if errors or (args.strict and warnings) else 0


if __name__ == "__main__":
    raise SystemExit(main())
