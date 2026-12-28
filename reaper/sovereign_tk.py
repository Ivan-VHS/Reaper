"""Sovereign Depth Edition 2.0 — reusable ttk surface and control styling."""
from __future__ import annotations

import tkinter as tk
from tkinter import ttk


def apply_sovereign_ttk(
    root: tk.Misc,
    *,
    style: ttk.Style | None = None,
    accent: str = "#D7B65A",
    accent_secondary: str = "#78C8B8",
) -> ttk.Style:
    """Apply a compact, high-contrast Sovereign theme without changing app data."""
    theme = style or ttk.Style(root)
    try:
        if "clam" in theme.theme_names():
            theme.theme_use("clam")
    except tk.TclError:
        pass

    canvas = "#080C12"
    surface = "#121923"
    raised = "#1B2633"
    elevated = "#263444"
    text = "#F2F5F8"
    muted = "#A6B3C1"
    line = "#344354"

    try:
        root.configure(background=canvas)
        root.option_add("*Text.background", surface)
        root.option_add("*Text.foreground", text)
        root.option_add("*Text.insertBackground", accent)
        root.option_add("*Text.selectBackground", accent)
        root.option_add("*Text.selectForeground", "#101318")
        root.option_add("*Listbox.background", surface)
        root.option_add("*Listbox.foreground", text)
        root.option_add("*Listbox.selectBackground", accent)
        root.option_add("*Listbox.selectForeground", "#101318")
    except tk.TclError:
        pass

    theme.configure(".", background=canvas, foreground=text, font=("Segoe UI", 10))
    theme.configure("TFrame", background=canvas)
    theme.configure("Page.TFrame", background=canvas)
    theme.configure("Panel.TFrame", background=surface, borderwidth=1, relief="solid")
    theme.configure("Raised.TFrame", background=raised, borderwidth=1, relief="solid")
    theme.configure("Floating.TFrame", background=elevated, borderwidth=1, relief="solid")
    theme.configure("TLabel", background=canvas, foreground=text)
    theme.configure("Panel.TLabel", background=surface, foreground=text)
    theme.configure("Muted.TLabel", background=surface, foreground=muted)
    theme.configure("Eyebrow.TLabel", background=surface, foreground=accent_secondary,
                    font=("Segoe UI", 8, "bold"))
    theme.configure("Hero.TLabel", background=canvas, foreground=text,
                    font=("Segoe UI Variable", 22, "bold"))
    theme.configure("Metric.TLabel", background=surface, foreground=accent,
                    font=("Cascadia Mono", 20, "bold"))
    theme.configure("TButton", background=raised, foreground=text, bordercolor=line,
                    lightcolor=raised, darkcolor=canvas, borderwidth=1,
                    focusthickness=2, focuscolor=accent, padding=(13, 9))
    theme.map("TButton", background=[("pressed", elevated), ("active", elevated),
                                     ("disabled", surface)],
              foreground=[("disabled", muted), ("active", text)])
    theme.configure("Accent.TButton", background=accent, foreground="#11151A",
                    bordercolor=accent, lightcolor=accent, darkcolor=accent,
                    font=("Segoe UI Semibold", 10), padding=(16, 10))
    theme.map("Accent.TButton", background=[("pressed", accent_secondary),
                                            ("active", accent_secondary)],
              foreground=[("disabled", muted)])
    theme.configure("TEntry", fieldbackground=surface, foreground=text,
                    insertcolor=accent, bordercolor=line, padding=(10, 8))
    theme.configure("TCombobox", fieldbackground=surface, foreground=text,
                    background=raised, arrowcolor=accent, bordercolor=line,
                    padding=(9, 7))
    theme.map("TCombobox", fieldbackground=[("readonly", surface)],
              foreground=[("readonly", text)])
    theme.configure("Treeview", background=surface, fieldbackground=surface,
                    foreground=text, bordercolor=line, rowheight=32)
    theme.configure("Treeview.Heading", background=raised, foreground=muted,
                    relief="flat", padding=(9, 8))
    theme.map("Treeview", background=[("selected", "#37445A")],
              foreground=[("selected", "#FFFFFF")])
    theme.configure("TScrollbar", background=raised, troughcolor=canvas,
                    bordercolor=canvas, arrowcolor=muted)
    theme.configure("TSeparator", background=line)
    return theme


__all__ = ["apply_sovereign_ttk"]
