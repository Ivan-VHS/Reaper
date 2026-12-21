"""Reaper Style Fabric v1: bounded style selection and scope analysis.

The registry is metadata. This module validates style declarations and nested
regions; it does not claim that pending styles have executable parsers or
FlowIR lowerers.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from types import MappingProxyType
from typing import Iterable, Mapping

_MANIFEST_PATH = Path(__file__).with_name("style_fabric.v1.json")
_STYLE_ID = re.compile(r"^[A-Z][A-Z0-9_]{0,31}$")
_ENABLE = re.compile(r"^styles\s+enable\s+\[(?P<items>.*)\]$", re.I)
_DEFAULT = re.compile(r"^style\s+default\s+(?P<style>[A-Za-z][A-Za-z0-9_-]*)$", re.I)
_USING = re.compile(r"^using\s+(?P<style>[A-Za-z][A-Za-z0-9_-]*)\s*:\s*(?:#.*)?$", re.I)


class StyleFabricError(ValueError):
    """Stable, source-aware failure from Style Fabric validation."""

    def __init__(self, code: str, message: str, line: int | None = None) -> None:
        self.code = code
        self.message = message
        self.line = line
        prefix = f"line {line}: " if line is not None else ""
        super().__init__(f"{prefix}[{code}] {message}")


@dataclass(frozen=True, slots=True)
class StyleDescriptor:
    style_id: str
    label: str
    paradigm: str
    ir_target: str
    capabilities: tuple[str, ...]
    status: str


@dataclass(frozen=True, slots=True)
class StyleSelection:
    enabled: tuple[str, ...]
    default_style: str

    def as_dict(self) -> dict[str, object]:
        return {"enabled": list(self.enabled), "default": self.default_style}


@dataclass(frozen=True, slots=True)
class StyleRegion:
    style_id: str
    start_line: int
    end_line: int
    indent: int
    parent_style: str | None

    def as_dict(self) -> dict[str, object]:
        return {
            "style": self.style_id,
            "start_line": self.start_line,
            "end_line": self.end_line,
            "indent": self.indent,
            "parent_style": self.parent_style,
        }


@dataclass(frozen=True, slots=True)
class StylePlan:
    source_name: str
    selection: StyleSelection
    regions: tuple[StyleRegion, ...]

    def as_dict(self) -> dict[str, object]:
        return {
            "schema": "reaper.style-plan/v1",
            "source_name": self.source_name,
            "selection": self.selection.as_dict(),
            "regions": [region.as_dict() for region in self.regions],
            "lowering": "style-specific adapters are required before execution",
        }


def _load_catalog() -> tuple[Mapping[str, object], Mapping[str, StyleDescriptor]]:
    try:
        if _MANIFEST_PATH.stat().st_size > 256_000:
            raise RuntimeError("style manifest exceeds the 256 KB limit")
        raw = json.loads(_MANIFEST_PATH.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise RuntimeError(f"cannot load Reaper Style Fabric manifest: {error}") from error

    if not isinstance(raw, dict) or raw.get("schema") != "reaper.style-fabric.v1":
        raise RuntimeError("unsupported Reaper Style Fabric manifest schema")
    if raw.get("version") != "1.0.0":
        raise RuntimeError("unsupported Reaper Style Fabric manifest version")
    styles = raw.get("styles")
    limits = raw.get("limits")
    if not isinstance(styles, list) or not isinstance(limits, dict):
        raise RuntimeError("style manifest requires styles and limits")
    if limits.get("max_enabled_styles") != len(styles):
        raise RuntimeError("max_enabled_styles must match the style catalogue")

    catalog: dict[str, StyleDescriptor] = {}
    for item in styles:
        if not isinstance(item, dict):
            raise RuntimeError("style manifest entries must be objects")
        style_id = item.get("id")
        if not isinstance(style_id, str) or not _STYLE_ID.fullmatch(style_id):
            raise RuntimeError("style manifest contains an invalid style ID")
        if style_id in catalog:
            raise RuntimeError(f"duplicate style ID: {style_id}")
        fields = ("label", "paradigm", "ir_target", "status")
        if any(not isinstance(item.get(field), str) or not item[field] for field in fields):
            raise RuntimeError(f"style {style_id} has incomplete metadata")
        capabilities = item.get("capabilities")
        if not isinstance(capabilities, list) or not all(
            isinstance(value, str) and value for value in capabilities
        ):
            raise RuntimeError(f"style {style_id} has invalid capabilities")
        catalog[style_id] = StyleDescriptor(
            style_id, item["label"], item["paradigm"], item["ir_target"],
            tuple(capabilities), item["status"],
        )
    if not catalog or raw.get("default_style") not in catalog:
        raise RuntimeError("default style must refer to a registered style")
    return MappingProxyType(raw), MappingProxyType(catalog)


_MANIFEST, _CATALOG = _load_catalog()
_DEFAULT_STYLE = str(_MANIFEST["default_style"])
_LIMITS = _MANIFEST["limits"]


def available_styles() -> tuple[StyleDescriptor, ...]:
    return tuple(_CATALOG.values())


def get_style(style_id: str) -> StyleDescriptor:
    if not isinstance(style_id, str):
        raise TypeError("style ID must be a string")
    normalized = style_id.strip().upper()
    try:
        return _CATALOG[normalized]
    except KeyError as error:
        raise StyleFabricError("RPR-E0301", f"unknown Reaper style: {style_id!r}") from error


def validate_style_selection(
    enabled: Iterable[str] | None = None,
    default_style: str | None = None,
) -> StyleSelection:
    values = (_DEFAULT_STYLE,) if enabled is None else enabled
    if isinstance(values, (str, bytes)):
        raise TypeError("enabled styles must be an iterable of IDs, not a string")
    try:
        raw_ids = tuple(values)
    except TypeError as error:
        raise TypeError("enabled styles must be iterable") from error
    if not raw_ids:
        raise StyleFabricError("RPR-E0303", "at least one style must be enabled")
    if len(raw_ids) > int(_LIMITS["max_enabled_styles"]):
        raise StyleFabricError("RPR-E0303", "enabled style count exceeds the manifest limit")

    normalized: list[str] = []
    for raw_id in raw_ids:
        if not isinstance(raw_id, str) or not _STYLE_ID.fullmatch(raw_id.strip().upper()):
            raise StyleFabricError("RPR-E0301", f"invalid style ID: {raw_id!r}")
        style_id = raw_id.strip().upper()
        get_style(style_id)
        if style_id in normalized:
            raise StyleFabricError("RPR-E0302", f"style {style_id} is enabled more than once")
        normalized.append(style_id)

    selected_default = (default_style or (
        _DEFAULT_STYLE if _DEFAULT_STYLE in normalized else normalized[0]
    )).strip().upper()
    get_style(selected_default)
    if selected_default not in normalized:
        raise StyleFabricError("RPR-E0304", f"default style {selected_default} must also be enabled")
    return StyleSelection(tuple(normalized), selected_default)


def _indent_width(line: str) -> int:
    expanded = line.expandtabs(4)
    return len(expanded) - len(expanded.lstrip(" "))


def analyze_style_source(source: str, source_name: str = "<memory>") -> StylePlan:
    """Validate top-level selection and indented, possibly nested using-blocks."""
    if not isinstance(source, str):
        raise TypeError("source must be text")
    if len(source) > int(_LIMITS["max_source_chars"]):
        raise StyleFabricError("RPR-E0310", "source exceeds the character limit")
    lines = source.splitlines()
    if len(lines) > 250_000:
        raise StyleFabricError("RPR-E0310", "source contains too many lines")

    enabled_declaration: tuple[str, ...] | None = None
    default_declaration: str | None = None
    for line_number, line in enumerate(lines, 1):
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        if stripped.lower().startswith("styles enable"):
            if _indent_width(line) != 0 or enabled_declaration is not None:
                raise StyleFabricError("RPR-E0306", "styles enable must be unique and top-level", line_number)
            match = _ENABLE.fullmatch(stripped)
            if match is None:
                raise StyleFabricError("RPR-E0306", "expected styles enable [MORPH, RAIL]", line_number)
            names = tuple(item.strip().upper() for item in match.group("items").split(","))
            if not names or any(not item for item in names):
                raise StyleFabricError("RPR-E0306", "style list cannot contain empty entries", line_number)
            enabled_declaration = names
        elif stripped.lower().startswith("style default"):
            if _indent_width(line) != 0 or default_declaration is not None:
                raise StyleFabricError("RPR-E0306", "style default must be unique and top-level", line_number)
            match = _DEFAULT.fullmatch(stripped)
            if match is None:
                raise StyleFabricError("RPR-E0306", "expected style default RAIL", line_number)
            default_declaration = match.group("style").upper()

    selection = validate_style_selection(
        enabled_declaration or ((default_declaration or _DEFAULT_STYLE),),
        default_declaration,
    )

    regions: list[dict[str, object]] = []
    stack: list[int] = []
    for line_number, line in enumerate(lines, 1):
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        indent = _indent_width(line)
        while stack and indent <= int(regions[stack[-1]]["indent"]):
            region = regions[stack.pop()]
            if region["body_end"] is None:
                raise StyleFabricError("RPR-E0307", f"using {region['style_id']} has no indented body", int(region["start_line"]))
            region["end_line"] = region["body_end"]
        for index in stack:
            if indent > int(regions[index]["indent"]):
                regions[index]["body_end"] = line_number

        match = _USING.fullmatch(stripped)
        if match is None:
            continue
        style_id = match.group("style").upper()
        get_style(style_id)
        if style_id not in selection.enabled:
            raise StyleFabricError("RPR-E0305", f"style {style_id} is used but not enabled", line_number)
        if len(regions) >= int(_LIMITS["max_style_regions"]):
            raise StyleFabricError("RPR-E0308", "style region count exceeds its limit", line_number)
        if len(stack) >= int(_LIMITS["max_nesting_depth"]):
            raise StyleFabricError("RPR-E0309", "style nesting depth exceeds its limit", line_number)
        parent = str(regions[stack[-1]]["style_id"]) if stack else None
        regions.append({
            "style_id": style_id, "start_line": line_number, "end_line": None,
            "body_end": None, "indent": indent, "parent_style": parent,
        })
        stack.append(len(regions) - 1)

    while stack:
        region = regions[stack.pop()]
        if region["body_end"] is None:
            raise StyleFabricError("RPR-E0307", f"using {region['style_id']} has no indented body", int(region["start_line"]))
        region["end_line"] = region["body_end"]

    frozen = tuple(
        StyleRegion(
            str(item["style_id"]), int(item["start_line"]), int(item["end_line"]),
            int(item["indent"]),
            item["parent_style"] if isinstance(item["parent_style"], str) else None,
        )
        for item in regions
    )
    return StylePlan(source_name, selection, frozen)


def lower_style_source(source: str, source_name: str = "<memory>"):
    """Lower RAIL source through Reaper's existing parser and verified CanonicalIR.

    Style declarations are masked but retain their physical source lines. The
    RAIL body is not dedented, so token/source-map coordinates remain anchored
    to the original source buffer.
    """
    from .ir import lower as lower_to_ir
    from .parser import parse

    plan = analyze_style_source(source, source_name)
    if plan.selection.default_style != "RAIL":
        raise StyleFabricError(
            "RPR-E0311",
            f"style {plan.selection.default_style} has no executable lowering adapter",
        )
    if len(plan.regions) > 1 or (
        plan.regions and (
            plan.regions[0].style_id != "RAIL"
            or plan.regions[0].parent_style is not None
        )
    ):
        raise StyleFabricError(
            "RPR-E0311",
            "composed or nested style regions require style-specific FlowIR adapters",
        )

    masked_lines = source.splitlines(keepends=True)
    header_lines = {region.start_line for region in plan.regions}
    for line_number, line in enumerate(masked_lines, 1):
        stripped = line.strip()
        is_declaration = (
            stripped.lower().startswith("styles enable ")
            or stripped.lower().startswith("style default ")
        )
        if is_declaration or line_number in header_lines:
            if line.endswith("\r\n"):
                masked_lines[line_number - 1] = "\r\n"
            elif line.endswith("\n") or line.endswith("\r"):
                masked_lines[line_number - 1] = line[-1]
            else:
                masked_lines[line_number - 1] = ""

    tree = parse("".join(masked_lines), source_name)
    return lower_to_ir(tree, source_name)

def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper-style-fabric",
        description="List Reaper styles or validate a style-scope plan.",
    )
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--list", action="store_true")
    group.add_argument("--check", metavar="SOURCE")
    group.add_argument("--compile", metavar="SOURCE", help="lower RAIL source into verified Reaper CanonicalIR")
    parser.add_argument("--json", action="store_true")
    arguments = parser.parse_args(argv)

    if arguments.list:
        payload = {
            "schema": "reaper.style-fabric.v1",
            "version": _MANIFEST["version"],
            "default_style": _DEFAULT_STYLE,
            "styles": [
                {
                    "id": item.style_id, "label": item.label, "paradigm": item.paradigm,
                    "ir_target": item.ir_target, "capabilities": list(item.capabilities),
                    "status": item.status,
                }
                for item in available_styles()
            ],
        }
        if arguments.json:
            print(json.dumps(payload, ensure_ascii=False, sort_keys=True, indent=2))
        else:
            for item in available_styles():
                print(f"{item.style_id:10} {item.label} [{item.status}]")
        return 0

    path = Path(arguments.check or arguments.compile)
    try:
        if path.stat().st_size > int(_LIMITS["max_source_chars"]) * 4:
            raise StyleFabricError("RPR-E0310", "source file exceeds the byte limit")
        source = path.read_text(encoding="utf-8")
        if arguments.compile:
            module = lower_style_source(source, str(path))
        else:
            plan = analyze_style_source(source, str(path))
    except (OSError, UnicodeError, StyleFabricError) as error:
        print(str(error), file=sys.stderr)
        return 1

    if arguments.compile:
        if arguments.json:
            print(module.to_json(indent=2))
        else:
            print(f"RAIL source lowered and verified: {len(module.code)} instructions")
        return 0

    payload = plan.as_dict()
    if arguments.json:
        print(json.dumps(payload, ensure_ascii=False, sort_keys=True, indent=2))
    else:
        print(
            f"Style plan valid: default={plan.selection.default_style}, "
            f"enabled={','.join(plan.selection.enabled)}, regions={len(plan.regions)}"
        )
        for region in plan.regions:
            parent = f" nested in {region.parent_style}" if region.parent_style else ""
            print(f"  {region.style_id}: lines {region.start_line}-{region.end_line}{parent}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
