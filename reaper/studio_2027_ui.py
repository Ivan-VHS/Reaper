"""Adapter from the Reaper-native Studio 2027 visual contract to the Tk desktop host.

The .rpr module is authoritative for design tokens and shell layout policy.
This module only translates those values into the host toolkit's palette shape.
"""
from __future__ import annotations

from functools import lru_cache
from pathlib import Path
from typing import Any

from reaper.runtime import Interpreter

_REPOSITORY_ROOT = Path(__file__).resolve().parents[1]
_VISUAL_ENTRY = _REPOSITORY_ROOT / "applications" / "studio_experience" / "visual_2027.rpr"


@lru_cache(maxsize=1)
def load_studio_2027_manifest() -> dict[str, Any]:
    """Execute the checked-in .rpr visual contract and return its manifest."""
    source = _VISUAL_ENTRY.read_text(encoding="utf-8")
    emitted: list[Any] = []
    Interpreter(output=emitted.append).run(source, str(_VISUAL_ENTRY))
    if len(emitted) != 1 or not isinstance(emitted[0], dict):
        raise ValueError("Studio 2027 visual entry must emit exactly one manifest object")
    manifest = emitted[0]
    if manifest.get("schema") != "reaper.studio-2027-visual-system.v1":
        raise ValueError("Studio 2027 visual manifest schema is not recognized")
    if manifest.get("version") != 1:
        raise ValueError("Studio 2027 visual manifest version is not supported")
    return manifest


def studio_2027_host_palette(theme: str) -> dict[str, str]:
    """Translate Reaper-owned visual tokens into the existing host theme contract."""
    if str(theme).casefold() not in {"dark", "mora", "night"}:
        return {}

    manifest = load_studio_2027_manifest()
    tokens = {
        str(item[0]): str(item[1])
        for item in manifest["palette"]
        if isinstance(item, list) and len(item) == 3
    }
    required = {
        "window", "surface", "surface_inset", "surface_raised", "text_primary", "text_secondary",
        "text_muted", "border", "border_active", "accent", "accent_hover",
        "accent_text", "selection", "selection_text", "syntax_keyword",
        "syntax_string", "syntax_number", "syntax_comment", "status_success",
        "status_warning", "status_error", "status_info", "disabled",
    }
    missing = required.difference(tokens)
    if missing:
        raise ValueError("Studio 2027 visual palette is missing: " + ", ".join(sorted(missing)))

    accent = tokens["accent"]
    accent_hover = tokens["accent_hover"]
    text = tokens["text_primary"]
    error = tokens["status_error"]
    return {
        "bg": tokens["window"],
        "surface": tokens["surface"],
        "surface_inset": tokens["surface_inset"],
        "elevated": tokens["surface_raised"],
        "fg": text,
        "secondary": tokens["text_secondary"],
        "muted": tokens["text_muted"],
        "heading": text,
        "blue": accent,
        "blue_hover": accent_hover,
        "on_blue": tokens["accent_text"],
        "red": error,
        "red_hover": error,
        "on_red": text,
        "border": tokens["border"],
        "focus": accent_hover,
        "selection": tokens["selection"],
        "selection_fg": tokens["selection_text"],
        "disabled": tokens["disabled"],
        "brand": accent,
        "brand_hover": accent_hover,
        "on_brand": tokens["accent_text"],
        "brand_secondary": tokens["status_info"],
        "on_brand_secondary": tokens["window"],
        "success": tokens["status_success"],
        "warning": tokens["status_warning"],
        "error": error,
        "info": tokens["status_info"],
        "syntax_keyword": tokens["syntax_keyword"],
        "syntax_string": tokens["syntax_string"],
        "syntax_number": tokens["syntax_number"],
        "syntax_comment": tokens["syntax_comment"],
    }


def apply_studio_2027_theme(root: Any) -> bool:
    """Apply the Reaper 2027 dark palette to a host root without changing its mode."""
    theme = getattr(root, "_dak_theme", "mora")
    try:
        palette = studio_2027_host_palette(str(theme))
    except Exception:
        # Keep the desktop usable with its last-known theme if a source contract fails.
        return False
    if not palette:
        return False
    current = dict(getattr(root, "_dak_palette", {}))
    current.update(palette)
    root._dak_palette = current
    return True
