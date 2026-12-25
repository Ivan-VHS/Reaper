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
    "elevated": "#E9EFF7",
    "fg": "#10131B",
    "secondary": "#35445D",
    "muted": "#5D6B80",
    "heading": "#101D33",
    "brand": "#0F4AB5",
    "brand_hover": "#0B3F9B",
    "on_brand": "#FFFFFF",
    "brand_secondary": "#DCE8F7",
    "on_brand_secondary": "#173A78",
    "border": "#D6E0ED",
    "border_strong": "#B0C1D8",
    "focus": "#0F4AB5",
    "selection": "#DCE9FA",
    "selection_fg": "#173A78",
    "disabled": "#5D6B80",
    "editor_bg": "#FFFFFF",
    "editor_gutter": "#F3F6FB",
    "editor_fg": "#10131B",
    "glass": "#F7FAFE",
    "glass_top": "#FFFFFF",
    "glass_bottom": "#EEF3FA",
    "glass_border": "#D6E1F0",
    "glass_glint": "#FFFFFF",
    "metal_shadow": "#B8C5D6",
    "metal_edge": "#B0C1D8",
    "metal_highlight": "#FFFFFF",
    "metal_lowlight": "#91A4BE",
    "metal_top": "#FFFFFF",
    "metal_bottom": "#EAF0F8",
    "signal_top": "#1E62C8",
    "signal_bottom": "#0F4AB5",
    "signal_ink": "#FFFFFF",
    "danger_top": "#E58C8C",
    "danger_bottom": "#B42318",
    "danger_ink": "#FFFFFF",
    "success": "#167A4A",
    "warning": "#865300",
    "error": "#B42318",
    "info": "#1755B4",
    "syntax_keyword": "#5B46A5",
    "syntax_string": "#087C79",
    "syntax_number": "#8A4F00",
    "syntax_comment": "#5D6B80",
    "syntax_function": "#0F4AB5",
    "syntax_type": "#7A3E9B",
    "syntax_operator": "#35445D",
    "syntax_constant": "#8A4F00",
    "brand_detail": "#3798E5",
}

STUDIO_DARK_OVERRIDES: dict[str, str] = {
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
