"""Canonical Reaper Spectrum syntax colours shared by every editor adapter.

The language palette is independent from MORA product chrome. Editor adapters
consume these stable semantic roles and keep lexical classification separate
from parser acceptance.
"""
from __future__ import annotations

SPECTRUM_SCHEMA = "reaper.syntax-spectrum.v1"

DARK_SYNTAX_PALETTE: dict[str, str] = {
    "declaration": "#C792EA", "control": "#FF9E64",
    "function": "#82AAFF", "type": "#56D6C9",
    "string": "#C3E88D", "constant": "#FFCB6B",
    "number": "#F78C6C", "import": "#B4A0F5",
    "reserved": "#B7A1C8", "builtin": "#4FC1FF",
    "operator": "#D6DEEB", "pipeline": "#56D6C9",
    "punctuation": "#AEB9C5", "comment": "#A1ADB8",
    "identifier": "#E7EDF5", "property": "#A8C8B3",
    "parameter": "#E3CBA5", "escape": "#D9A5ED",
    "invalid": "#FF7777",
}

LIGHT_SYNTAX_PALETTE: dict[str, str] = {
    "declaration": "#70409B", "control": "#A94D20",
    "function": "#285AA5", "type": "#08766F",
    "string": "#426E1D", "constant": "#875C00",
    "number": "#A64D20", "import": "#5B4A9E",
    "reserved": "#73577F", "builtin": "#006D9E",
    "operator": "#34465D", "pipeline": "#08766F",
    "punctuation": "#52606A", "comment": "#596A73",
    "identifier": "#17212B", "property": "#385D50",
    "parameter": "#684C39", "escape": "#744F8C",
    "invalid": "#B42332",
}

HIGH_CONTRAST_SYNTAX_PALETTE: dict[str, str] = {
    **DARK_SYNTAX_PALETTE,
    "declaration": "#D9B3FF", "control": "#FFB47D",
    "function": "#A5C8FF", "type": "#8AF2E4",
    "string": "#D9F5A5", "constant": "#FFE18A",
    "number": "#FFC08F", "import": "#C8B8FF",
    "reserved": "#D5C5E5", "builtin": "#8AD8FF",
    "operator": "#FFFFFF", "pipeline": "#8AF2E4",
    "punctuation": "#E2E8F0", "comment": "#D0D7E0",
    "identifier": "#FFFFFF", "property": "#C6E8D5",
    "parameter": "#F4DEBD", "escape": "#F1B5FF",
    "invalid": "#FF9B9B",
}

SYNTAX_PALETTES = {
    "dark": DARK_SYNTAX_PALETTE,
    "light": LIGHT_SYNTAX_PALETTE,
    "high_contrast": HIGH_CONTRAST_SYNTAX_PALETTE,
}
SYNTAX_ROLES = tuple(DARK_SYNTAX_PALETTE)

def syntax_palette_for(mode: str = "dark") -> dict[str, str]:
    """Return an independent copy of the selected semantic syntax palette."""
    selected = str(mode or "dark").strip().casefold().replace("-", "_")
    selected = {
        "mora": "dark", "night": "dark", "system": "dark",
        "dawn": "light", "sunset": "light",
        "highcontrast": "high_contrast", "contrast": "high_contrast",
    }.get(selected, selected)
    try:
        return dict(SYNTAX_PALETTES[selected])
    except KeyError as exc:
        raise ValueError("Syntax palette must be dark, light or high_contrast") from exc
