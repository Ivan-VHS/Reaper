"""Reaper Studio 2027 visual system and adaptive desktop geometry.

The light profile is the canonical white / cobalt concept. The dark Mora profile
remains available as a user-selected alternate. Geometry is calculated in
logical pixels; operating-system DPI scaling remains authoritative.
"""
from __future__ import annotations

import sys
from collections.abc import Mapping


STUDIO_LIGHT: dict[str, str] = {
    "bg": "#F2F5FA",
    "surface": "#FFFFFF",
    "elevated": "#F7F9FD",
    "fg": "#17243A",
    "secondary": "#35445D",
    "muted": "#64748B",
    "heading": "#101D33",
    "brand": "#175FE8",
    "brand_hover": "#0F4FCC",
    "on_brand": "#FFFFFF",
    "brand_secondary": "#DCE9FF",
    "on_brand_secondary": "#173A78",
    "border": "#D9E2EF",
    "border_strong": "#B9C8DC",
    "focus": "#175FE8",
    "selection": "#E6EFFF",
    "selection_fg": "#173A78",
    "disabled": "#748197",
    "editor_bg": "#FFFFFF",
    "editor_gutter": "#F4F7FC",
    "editor_fg": "#17243A",
    "editor_line": "#F3F7FF",
    "editor_line_number": "#64748B",
    "glass": "#F9FBFF",
    "glass_top": "#FFFFFF",
    "glass_bottom": "#F2F6FC",
    "glass_border": "#D6E1F0",
    "glass_glint": "#FFFFFF",
    "metal_shadow": "#E5EBF4",
    "metal_edge": "#CFD9E7",
    "metal_highlight": "#FFFFFF",
    "metal_lowlight": "#B7C5D8",
    "metal_top": "#FFFFFF",
    "metal_bottom": "#EEF3FA",
    "signal_top": "#175FE8",
    "signal_bottom": "#175FE8",
    "signal_ink": "#FFFFFF",
    "danger_top": "#B42318",
    "danger_bottom": "#B42318",
    "danger_ink": "#FFFFFF",
    "success": "#167A4A",
    "warning": "#865300",
    "error": "#B42318",
    "info": "#1755B4",
    "syntax_keyword": "#6B35C8",
    "syntax_string": "#087C79",
    "syntax_number": "#9B5700",
    "syntax_comment": "#64748B",
    "syntax_function": "#175FE8",
    "syntax_type": "#9A3DB0",
    "syntax_operator": "#35445D",
    "syntax_constant": "#B45309",
}

STUDIO_DARK_OVERRIDES: dict[str, str] = {
    "editor_bg": "#0D1422",
    "editor_gutter": "#121E31",
    "editor_fg": "#E8EEF8",
    "editor_line": "#17243A",
    "editor_line_number": "#A7B6CB",
    "syntax_keyword": "#C4A7FF",
    "syntax_string": "#6DD6C8",
    "syntax_number": "#F4C76B",
    "syntax_comment": "#92A2B8",
    "syntax_function": "#82B4FF",
    "syntax_type": "#D9A0EF",
    "syntax_operator": "#C9D4E4",
    "syntax_constant": "#F0B56B",
}

STUDIO_GEOMETRY = {
    "max_width": 2560,
    "max_height": 1440,
    "coverage_width": 0.94,
    "coverage_height": 0.90,
    "reference_width": 1600,
    "reference_height": 900,
}


def studio_palette_for(theme: str, base: Mapping[str, str] | None = None) -> dict[str, str]:
    """Resolve the Reaper Studio skin without mutating shared theme tokens."""
    normalized = str(theme or "light").strip().casefold()
    if normalized in {"light", "dawn", "sunset"}:
        return dict(STUDIO_LIGHT)

    palette = dict(base or {})
    palette.update(STUDIO_DARK_OVERRIDES)
    palette.setdefault("editor_bg", "#0D1422")
    palette.setdefault("editor_gutter", "#121E31")
    palette.setdefault("editor_fg", palette.get("fg", "#F7F7F3"))
    palette.setdefault("editor_line", "#17243A")
    palette.setdefault("editor_line_number", "#A7B6CB")
    palette.setdefault("signal_top", palette.get("brand", "#FFD700"))
    palette.setdefault("signal_bottom", palette.get("brand", "#FFD700"))
    palette.setdefault("signal_ink", palette.get("on_brand", "#080808"))
    return palette


def studio_layout_for_width(width: int) -> str:
    """Return a stable density profile for the available logical width."""
    if isinstance(width, bool) or not isinstance(width, int) or width < 320:
        raise ValueError("workspace width must be an integer of at least 320")
    if width < 1120:
        return "compact"
    if width < 1480:
        return "balanced"
    return "wide"


def studio_layout_for_viewport(width: int, height: int) -> str:
    """Choose a workspace profile without relying on physical monitor resolution."""
    for value, label in ((width, "width"), (height, "height")):
        if isinstance(value, bool) or not isinstance(value, int) or value < 1:
            raise ValueError(f"viewport {label} must be a positive integer")
    if width < 960 or height < 620:
        return "compact"
    if width < 1480 or height < 820:
        return "balanced"
    if width >= 2560:
        return "ultra"
    return "wide"


def studio_window_geometry(
    screen_width: int,
    screen_height: int,
    *,
    preferred_width: int = 1600,
    preferred_height: int = 900,
    max_width: int = STUDIO_GEOMETRY["max_width"],
    max_height: int = STUDIO_GEOMETRY["max_height"],
    width_coverage: float = STUDIO_GEOMETRY["coverage_width"],
    height_coverage: float = STUDIO_GEOMETRY["coverage_height"],
    aspect_ratio: float | None = None,
) -> tuple[int, int, int, int]:
    """Return a centered, work-area-bounded logical window geometry.

    A preferred aspect ratio is retained only on landscape work areas. Portrait
    or short work areas reflow naturally instead of shrinking into a clipped
    16:9 rectangle. The caller must pass Tk logical dimensions, not raw pixels.
    """
    integers = (screen_width, screen_height, preferred_width, preferred_height, max_width, max_height)
    if any(isinstance(value, bool) or not isinstance(value, int) or value < 1 for value in integers):
        raise ValueError("screen, preferred and maximum dimensions must be positive integers")
    if not (0.5 <= width_coverage <= 1.0 and 0.5 <= height_coverage <= 1.0):
        raise ValueError("screen coverage must be between 0.5 and 1.0")
    if aspect_ratio is not None and (not isinstance(aspect_ratio, (int, float)) or isinstance(aspect_ratio, bool) or aspect_ratio <= 0):
        raise ValueError("aspect_ratio must be a positive number or None")

    available_width = max(1, min(max_width, int(screen_width * width_coverage)))
    available_height = max(1, min(max_height, int(screen_height * height_coverage)))
    width = min(preferred_width, available_width)
    height = min(preferred_height, available_height)

    if aspect_ratio is not None and available_width / max(1, available_height) >= 1.2:
        width = min(width, int(available_height * float(aspect_ratio)))
        height = min(height, int(width / float(aspect_ratio)))
        width = min(width, int(height * float(aspect_ratio)))

    width = max(1, width)
    height = max(1, height)
    left = max(0, (screen_width - width) // 2)
    top = max(0, (screen_height - height) // 2)
    return width, height, left, top


def studio_platform_fonts(platform_name: str | None = None) -> dict[str, str]:
    """Return native-first font preferences with system-safe fallbacks."""
    platform_name = (platform_name or sys.platform).casefold()
    if platform_name.startswith("win"):
        return {"ui": "Segoe UI", "heading": "Segoe UI Semibold", "mono": "Cascadia Code"}
    if platform_name == "darwin" or platform_name.startswith("mac"):
        return {"ui": "Helvetica Neue", "heading": "Helvetica Neue", "mono": "Menlo"}
    return {"ui": "Inter", "heading": "Inter", "mono": "DejaVu Sans Mono"}


def studio_logical_scale(dpi: float) -> float:
    """Convert a Tk-reported DPI value into a conservative type/layout scale hint."""
    if isinstance(dpi, bool) or not isinstance(dpi, (int, float)) or dpi <= 0:
        raise ValueError("dpi must be a positive number")
    return max(0.85, min(1.75, float(dpi) / 96.0))
