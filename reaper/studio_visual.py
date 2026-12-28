"""Reaper Studio's product-specific visual profile.

The light profile follows the white/cobalt 2027 concept. Dark mode retains
Reaper's black/signal-yellow identity. Tokens stay local to Studio so the
shared application theme API is not silently recolored for other products.
"""
from __future__ import annotations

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
    "glass": "#F9FBFF",
    "glass_top": "#FFFFFF",
    "glass_bottom": "#F2F6FC",
    "glass_border": "#D6E1F0",
    "glass_glint": "#FFFFFF",
    "metal_shadow": "#B8C5D6",
    "metal_edge": "#CFD9E7",
    "metal_highlight": "#FFFFFF",
    "metal_lowlight": "#B7C5D8",
    "metal_top": "#FFFFFF",
    "metal_bottom": "#EEF3FA",
    "signal_top": "#4D8DFF",
    "signal_bottom": "#175FE8",
    "signal_ink": "#FFFFFF",
    "danger_top": "#E58C8C",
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
    # Reaper's editor surface is a deep indigo instrument, distinct from the
    # ecosystem's yellow diagnostic consoles. Material tokens feed HardwareButton.
    "bg": "#090F1C",
    "surface": "#111A2B",
    "elevated": "#18243A",
    "fg": "#EAF0FA",
    "secondary": "#C1CCDE",
    "muted": "#93A3BB",
    "heading": "#F8FAFF",
    "brand": "#8FAAFF",
    "brand_hover": "#B2C4FF",
    "on_brand": "#10192B",
    "brand_secondary": "#263A62",
    "on_brand_secondary": "#E6EDFF",
    "border": "#33435C",
    "border_strong": "#506487",
    "focus": "#8FE4F2",
    "selection": "#24395C",
    "selection_fg": "#F2F6FF",
    "glass": "#121D30",
    "glass_top": "#263957",
    "glass_bottom": "#111A2B",
    "glass_border": "#526B94",
    "glass_glint": "#DDE8FF",
    "metal_shadow": "#050914",
    "metal_edge": "#526688",
    "metal_highlight": "#B6C9F1",
    "metal_lowlight": "#0A1020",
    "metal_top": "#364B70",
    "metal_bottom": "#141E31",
    "signal_top": "#A9C1FF",
    "signal_bottom": "#668BEB",
    "signal_ink": "#091326",
    "danger_top": "#F2A29A",
    "danger_bottom": "#B42318",
    "danger_ink": "#FFFFFF",
    "success": "#76D9B0",
    "warning": "#F0C36C",
    "error": "#FF817F",
    "info": "#84C7F4",
    "editor_bg": "#0D1422",
    "editor_gutter": "#121E31",
    "editor_fg": "#E8EEF8",
    "syntax_keyword": "#C4A7FF",
    "syntax_string": "#6DD6C8",
    "syntax_number": "#F4C76B",
    "syntax_comment": "#92A2B8",
    "syntax_function": "#82B4FF",
    "syntax_type": "#D9A0EF",
    "syntax_operator": "#C9D4E4",
    "syntax_constant": "#F0B56B",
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
    palette.setdefault("signal_top", "#FFF1B5")
    palette.setdefault("signal_bottom", "#DDAF28")
    palette.setdefault("signal_ink", "#18150A")
    palette.setdefault("syntax_keyword", "#C4A7FF")
    palette.setdefault("syntax_string", "#6DD6C8")
    palette.setdefault("syntax_number", "#F4C76B")
    palette.setdefault("syntax_comment", "#92A2B8")
    palette.setdefault("syntax_function", "#82B4FF")
    palette.setdefault("syntax_type", "#D9A0EF")
    palette.setdefault("syntax_operator", "#C9D4E4")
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
