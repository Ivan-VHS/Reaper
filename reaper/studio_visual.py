"""Reaper Studio's Sovereign appearance adapter.

The shell uses a dark-first graphite/white/gold vocabulary with an accessible
light variant. Product behavior, syntax semantics and editor layout stay local
to Reaper; this module only resolves presentation tokens.
"""
from __future__ import annotations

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
