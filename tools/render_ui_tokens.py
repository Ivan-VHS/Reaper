from __future__ import annotations

import re
from pathlib import Path
from typing import Any

from reaper.runtime import Interpreter


ROOT = Path(__file__).resolve().parents[1]
EXPORT_SOURCE = ROOT / "tools" / "ui_tokens_export.rpr"
COLOR_RE = re.compile(r"^#[0-9A-Fa-f]{6}$")
FONT_RE = re.compile(r"^[A-Za-z0-9 _-]+$")
SEMANTIC_COLOR_VARIABLES = {
    "page": "--rpr-color-canvas",
    "surface": "--rpr-color-panel",
    "surface_raised": "--rpr-color-raised",
    "surface_active": "--rpr-color-action-secondary",
    "text": "--rpr-color-text-primary",
    "text_secondary": "--rpr-color-text-secondary",
    "text_muted": "--rpr-color-text-muted",
    "border": "--rpr-color-border-subtle",
    "border_strong": "--rpr-color-border-strong",
    "action": "--rpr-color-action-primary",
    "action_hover": "--rpr-color-action-hover",
    "on_action": "--rpr-color-text-on-action",
    "selection": "--rpr-color-selection",
    "focus": "--rpr-color-focus",
    "warning": "--rpr-color-warning",
    "success": "--rpr-color-success",
    "danger": "--rpr-color-danger",
    "info": "--rpr-color-info",
    "identity": "--rpr-color-identity",
    "brand_signal": "--rpr-color-brand-signal",
}
FONT_VARIABLES = {
    "ui": "--rpr-font-ui",
    "body": "--rpr-font-body",
    "engineering": "--rpr-font-engineering",
    "display": "--rpr-font-display",
    "editorial": "--rpr-font-editorial",
    "code": "--rpr-font-code",
    "data": "--rpr-font-data",
    "handwritten": "--rpr-font-handwritten",
}
METRIC_VARIABLES = {
    "spacing_unit": "--rpr-space-unit",
    "radius_control": "--rpr-radius-control",
    "radius_card": "--rpr-radius-card",
    "radius_panel": "--rpr-radius-panel",
    "radius_window": "--rpr-radius-window",
    "focus_width": "--rpr-focus-width",
    "minimum_target": "--rpr-target-min",
    "motion_fast_ms": "--rpr-motion-fast",
    "motion_standard_ms": "--rpr-motion-standard",
    "motion_spatial_ms": "--rpr-motion-spatial",
    "eco_motion_max_ms": "--rpr-motion-eco-max",
}


def _export_runtime_values() -> dict[str, Any]:
    if not EXPORT_SOURCE.is_file():
        raise FileNotFoundError(f"Missing Reaper UI token export source: {EXPORT_SOURCE}")
    interpreter = Interpreter(
        output=lambda _line: None,
        max_steps=350_000,
        max_call_depth=96,
        max_collection_items=16_384,
        max_text_length=1_000_000,
        allow_native_ffi=False,
        max_heap_bytes=16 * 1024 * 1024,
        max_open_resources=8,
    )
    interpreter.run(
        EXPORT_SOURCE.read_text(encoding="utf-8"),
        filename=str(EXPORT_SOURCE),
        engine="treewalk",
    )
    names = ("dark_profile", "light_profile", "typography_roles", "layout_metrics", "visual_policy", "palette_catalog")
    return {name: interpreter.globals.get(name) for name in names}


def _rows_to_map(rows: Any, *, label: str, expected: int | None = None) -> dict[str, Any]:
    if not isinstance(rows, list) or (expected is not None and len(rows) != expected):
        raise ValueError(f"Reaper token export contains an invalid {label} row set")
    result: dict[str, Any] = {}
    for row in rows:
        if not isinstance(row, list) or len(row) != 2 or not isinstance(row[0], str):
            raise ValueError(f"Reaper token export contains an invalid {label} row")
        if row[0] in result:
            raise ValueError(f"Reaper token export contains duplicate {label}: {row[0]}")
        result[row[0]] = row[1]
    return result


def _validate_theme(profile: Any, theme_name: str) -> dict[str, str]:
    if not isinstance(profile, list) or len(profile) != 2 or profile[0] != "OK":
        raise ValueError(f"Reaper rejected the {theme_name} UI theme")
    rows = _rows_to_map(profile[1], label=f"{theme_name} color")
    missing = set(SEMANTIC_COLOR_VARIABLES) - rows.keys()
    if missing:
        raise ValueError(f"Reaper {theme_name} theme is missing tokens: {sorted(missing)}")
    validated: dict[str, str] = {}
    for name, value in rows.items():
        if not isinstance(value, str) or not COLOR_RE.fullmatch(value):
            raise ValueError(f"Reaper {theme_name} token {name} is not a #RRGGBB color")
        validated[name] = value.upper()
    return validated


def _font_stack(value: Any, role: str) -> str:
    if not isinstance(value, list) or not value:
        raise ValueError(f"Reaper typography role {role} has no font fallback stack")
    names: list[str] = []
    for name in value:
        if not isinstance(name, str) or not FONT_RE.fullmatch(name):
            raise ValueError(f"Reaper typography role {role} contains an unsafe font family")
        names.append(name if name in {"sans-serif", "serif", "monospace", "cursive"} else f'"{name}"')
    return ", ".join(names)


def _css_theme(theme_name: str, colors: dict[str, str], fonts: dict[str, str], metrics: dict[str, Any]) -> str:
    declarations = [
        f"  color-scheme: {theme_name};",
    ]
    declarations.extend(f"  {variable}: {colors[token]};" for token, variable in SEMANTIC_COLOR_VARIABLES.items())
    declarations.extend(f"  {variable}: {fonts[role]};" for role, variable in FONT_VARIABLES.items())
    for token, variable in METRIC_VARIABLES.items():
        value = metrics.get(token)
        if not isinstance(value, (int, float)) or isinstance(value, bool) or value < 0:
            raise ValueError(f"Reaper metric {token} is invalid")
        unit = "ms" if token.endswith("_ms") else "px"
        declarations.append(f"  {variable}: {value:g}{unit};")
    declarations.append("  --rpr-font-size: 1rem;")
    selector = ":root, [data-rpr-theme=\"dark\"]" if theme_name == "dark" else "[data-rpr-theme=\"light\"]"
    return selector + " {\n" + "\n".join(declarations) + "\n}"


def render_ui_token_css(values: dict[str, Any] | None = None) -> str:
    values = _export_runtime_values() if values is None else values
    dark = _validate_theme(values.get("dark_profile"), "dark")
    light = _validate_theme(values.get("light_profile"), "light")
    typography = _rows_to_map(values.get("typography_roles"), label="typography", expected=8)
    fonts = {role: _font_stack(typography[role], role) for role in FONT_VARIABLES}
    metrics = _rows_to_map(values.get("layout_metrics"), label="metric", expected=11)
    visual = _rows_to_map(values.get("visual_policy"), label="visual policy", expected=8)
    palette = values.get("palette_catalog")
    if not isinstance(palette, list) or len(palette) != 66:
        raise ValueError("Reaper color palette must contain exactly 66 swatches")
    if visual.get("neon_palette") is not False or visual.get("neon_glow") is not False:
        raise ValueError("Reaper visual policy must keep neon effects disabled")
    if visual.get("reduced_motion_supported") is not True:
        raise ValueError("Reaper visual policy must support reduced motion")

    return "\n\n".join((
        "/* Generated from stdlib/ecosystem_ui_tokens.rpr by tools/render_ui_tokens.py. */",
        _css_theme("dark", dark, fonts, metrics),
        _css_theme("light", light, fonts, metrics),
        "@media (prefers-reduced-motion: reduce) {\n"
        "  [data-rpr-node], [data-rpr-node] *, [data-rpr-node]::before, [data-rpr-node]::after {\n"
        "    animation-duration: 0.01ms !important;\n"
        "    transition-duration: 0.01ms !important;\n"
        "    scroll-behavior: auto !important;\n"
        "  }\n"
        "}",
        "",
    ))


def main() -> int:
    css = render_ui_token_css()
    output = ROOT / "build" / "web" / "reaper_ui_tokens.generated.css"
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(css, encoding="utf-8", newline="\n")
    print(f"Generated Reaper UI token stylesheet: {output}")
    print(f"Bytes: {output.stat().st_size}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
