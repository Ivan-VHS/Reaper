"""Reaper Studio's Sovereign appearance adapter.

The shell uses a dark-first graphite/white/gold vocabulary with an accessible
light variant. Product behavior, syntax semantics and editor layout stay local
to Reaper; this module only resolves presentation tokens.
"""
from __future__ import annotations

import sys
from collections.abc import Mapping


STUDIO_LIGHT: dict[str, str] = {
    "bg": "#FAFAFA",
    "surface": "#FFFFFF",
    "elevated": "#F0F0F0",
    "fg": "#171717",
    "secondary": "#424242",
    "muted": "#696969",
    "heading": "#0A0A0A",
    "brand": "#D4AF37",
    "brand_hover": "#E6C75A",
    "on_brand": "#0A0A0A",
    "brand_secondary": "#F3E8C4",
    "on_brand_secondary": "#211B0A",
    "border": "#D4D4D4",
    "border_strong": "#AFAFAF",
    "focus": "#8A6D1F",
    "selection": "#F4E7B7",
    "selection_fg": "#211B0A",
    "disabled": "#777777",
    "editor_bg": "#FFFFFF",
    "editor_gutter": "#F2F2F2",
    "editor_fg": "#171717",
    "glass": "#FFFFFF",
    "glass_top": "#FFFFFF",
    "glass_bottom": "#F0F0F0",
    "glass_border": "#D4D4D4",
    "glass_glint": "#FFFFFF",
    "metal_shadow": "#C9C9C9",
    "metal_edge": "#B8B8B8",
    "metal_highlight": "#FFFFFF",
    "metal_lowlight": "#AFAFAF",
    "metal_top": "#F5F5F5",
    "metal_bottom": "#E5E5E5",
    "signal_top": "#E6C75A",
    "signal_bottom": "#D4AF37",
    "signal_ink": "#0A0A0A",
    "danger_top": "#F87171",
    "danger_bottom": "#DC2626",
    "danger_ink": "#FFFFFF",
    "success": "#16A34A",
    "warning": "#F97316",
    "error": "#DC2626",
    "info": "#3B82F6",
    "syntax_keyword": "#7047A3",
    "syntax_string": "#087C79",
    "syntax_number": "#9B5700",
    "syntax_comment": "#696969",
    "syntax_function": "#8A6D1F",
    "syntax_type": "#9A3DB0",
    "syntax_operator": "#424242",
    "syntax_constant": "#B45309",
}

STUDIO_DARK_OVERRIDES: dict[str, str] = {
    "bg": "#0A0A0A",
    "surface": "#1A1A1A",
    "elevated": "#2A2A2A",
    "fg": "#FFFFFF",
    "secondary": "#D0D0D0",
    "muted": "#8A8A8A",
    "heading": "#FFFFFF",
    "brand": "#D4AF37",
    "brand_hover": "#E6C75A",
    "on_brand": "#0A0A0A",
    "brand_secondary": "#403719",
    "on_brand_secondary": "#FFFFFF",
    "border": "#383838",
    "border_strong": "#555555",
    "focus": "#D4AF37",
    "selection": "#403719",
    "selection_fg": "#FFFFFF",
    "glass": "#1A1A1A",
    "glass_top": "#2A2A2A",
    "glass_bottom": "#111111",
    "glass_border": "#383838",
    "glass_glint": "#555555",
    "metal_shadow": "#050505",
    "metal_edge": "#383838",
    "metal_highlight": "#555555",
    "metal_lowlight": "#0A0A0A",
    "metal_top": "#2A2A2A",
    "metal_bottom": "#1A1A1A",
    "signal_top": "#E6C75A",
    "signal_bottom": "#D4AF37",
    "signal_ink": "#0A0A0A",
    "danger_top": "#F87171",
    "danger_bottom": "#DC2626",
    "danger_ink": "#FFFFFF",
    "success": "#16A34A",
    "warning": "#F97316",
    "error": "#DC2626",
    "info": "#3B82F6",
    "editor_bg": "#0A0A0A",
    "editor_gutter": "#141414",
    "editor_fg": "#FFFFFF",
    "syntax_keyword": "#C4A7FF",
    "syntax_string": "#6DD6C8",
    "syntax_number": "#F4C76B",
    "syntax_comment": "#8A8A8A",
    "syntax_function": "#E6C75A",
    "syntax_type": "#D9A0EF",
    "syntax_operator": "#D0D0D0",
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
    """Resolve the Reaper Studio Sovereign skin without mutating shared tokens."""
    normalized = str(theme or "mora").strip().casefold()
    if normalized in {"light", "dawn", "sunset"}:
        return dict(STUDIO_LIGHT)

    palette = dict(base or {})
    palette.update(STUDIO_DARK_OVERRIDES)
    palette.setdefault("editor_bg", "#0A0A0A")
    palette.setdefault("editor_gutter", "#141414")
    palette.setdefault("editor_fg", palette.get("fg", "#FFFFFF"))
    palette.setdefault("signal_top", "#E6C75A")
    palette.setdefault("signal_bottom", "#D4AF37")
    palette.setdefault("signal_ink", "#0A0A0A")
    palette.setdefault("syntax_keyword", "#C4A7FF")
    palette.setdefault("syntax_string", "#6DD6C8")
    palette.setdefault("syntax_number", "#F4C76B")
    palette.setdefault("syntax_comment", "#8A8A8A")
    palette.setdefault("syntax_function", "#E6C75A")
    palette.setdefault("syntax_type", "#D9A0EF")
    palette.setdefault("syntax_operator", "#D0D0D0")
    palette.setdefault("syntax_constant", "#F0B56B")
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
