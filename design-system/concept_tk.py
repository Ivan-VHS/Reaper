"""Concept-family geometry adapter for native Tk workbenches.

This module intentionally changes relief, spacing and component geometry only.
Product palettes, status colours and measured values remain owned by each app.
"""
from __future__ import annotations

import tkinter as tk
from tkinter import ttk
from typing import Final

_FAMILIES: Final = {
    "aether": {"relief": "flat", "raised": "groove", "padding": (13, 9), "rowheight": 34, "radius_hint": 16},
    "neonpulse": {"relief": "ridge", "raised": "raised", "padding": (12, 9), "rowheight": 32, "radius_hint": 9},
    "bioroot": {"relief": "groove", "raised": "raised", "padding": (14, 10), "rowheight": 36, "radius_hint": 18},
    "chronos": {"relief": "ridge", "raised": "raised", "padding": (12, 8), "rowheight": 32, "radius_hint": 7},
    "voxel": {"relief": "solid", "raised": "raised", "padding": (12, 9), "rowheight": 36, "radius_hint": 2},
    "origami": {"relief": "raised", "raised": "raised", "padding": (13, 9), "rowheight": 36, "radius_hint": 4},
}


def apply_concept_tk(root: tk.Misc, style: ttk.Style, family: str) -> None:
    """Apply tactile component geometry without changing product-owned colours."""
    if family not in _FAMILIES:
        raise ValueError(f"Unknown concept family: {family!r}")

    material = _FAMILIES[family]
    relief = str(material["relief"])
    raised = str(material["raised"])
    padding = material["padding"]
    rowheight = int(material["rowheight"])

    try:
        root.option_add("*tearOff", False)
    except tk.TclError:
        pass

    # Apply the material geometry to existing controls immediately. Colour
    # roles are deliberately untouched, so each product keeps its own identity.
    try:
        style.configure("TButton", borderwidth=1, relief=raised, padding=padding)
        style.map("TButton", relief=[("pressed", "sunken"), ("!pressed", raised)])
        style.configure("TLabelFrame", borderwidth=1, relief=relief, padding=padding)
        style.configure("TNotebook.Tab", padding=padding)
        style.configure("Treeview", rowheight=rowheight, relief="sunken", borderwidth=1)
        style.configure("Treeview.Heading", relief=raised, padding=(9, 7))
    except tk.TclError:
        pass

    # Custom named styles let new surfaces opt into the same material language.
    try:
        style.configure(
            "CV.Card.TFrame",
            borderwidth=1,
            relief=relief,
            padding=padding,
        )
        style.configure(
            "CV.Inset.TFrame",
            borderwidth=1,
            relief="sunken",
            padding=(10, 8),
        )
        style.configure(
            "CV.Toolbar.TFrame",
            borderwidth=1,
            relief=raised,
            padding=(8, 6),
        )
        style.configure(
            "CV.Section.TLabelframe",
            borderwidth=1,
            relief=relief,
            padding=padding,
        )
        style.configure(
            "CV.Section.TLabelframe.Label",
            padding=(5, 2),
        )
        style.configure(
            "CV.Action.TButton",
            borderwidth=1,
            relief=raised,
            padding=padding,
            focusthickness=2,
        )
        style.map(
            "CV.Action.TButton",
            relief=[("pressed", "sunken"), ("!pressed", raised)],
        )
        style.configure(
            "CV.Instrument.Treeview",
            borderwidth=1,
            relief="sunken",
            rowheight=rowheight,
        )
        style.configure(
            "CV.Instrument.Treeview.Heading",
            relief=raised,
            padding=(9, 7),
        )
        style.configure(
            "CV.Folio.TNotebook.Tab",
            padding=(13, 8),
        )
    except tk.TclError:
        # Platform-specific ttk themes may not expose every optional option.
        # Keep the native UI usable and preserve its canonical palette.
        return


__all__ = ["apply_concept_tk"]
