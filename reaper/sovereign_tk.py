"""Sovereign Depth 2.2 — shared native Tk/ttk visual adapter.

The adapter owns chrome, hierarchy, focus and control density. Product data and
diagnostic severity colors remain controlled by each application.
"""
from __future__ import annotations

import tkinter as tk
from tkinter import ttk


def apply_sovereign_ttk(
    root: tk.Misc,
    *,
    style: ttk.Style | None = None,
    accent: str = "#D7B65A",
    accent_secondary: str = "#78C8B8",
    density: str = "comfortable",
) -> ttk.Style:
    """Apply Sovereign controls while inheriting the active product theme."""
    if density not in {"comfortable", "compact"}:
        raise ValueError("density must be 'comfortable' or 'compact'")

    theme = style or ttk.Style(root)
    try:
        if "clam" in theme.theme_names():
            theme.theme_use("clam")
    except tk.TclError:
        pass

    palette = getattr(root, "_palette", None)
    if not isinstance(palette, dict):
        palette = getattr(root, "_dak_palette", None)
    if not isinstance(palette, dict):
        palette = {}

    def pick(*keys: str, fallback: str) -> str:
        for key in keys:
            value = palette.get(key)
            if isinstance(value, str) and value:
                return value
        return fallback

    canvas = pick("page", "bg", fallback="#080C12")
    surface = pick("surface", fallback="#121923")
    raised = pick("raised", "elevated", "surfaceRaised", fallback="#1B2633")
    floating = pick("active", "selection", "surfaceActive", fallback="#263648")
    text = pick("text", "fg", fallback="#F2F5F8")
    muted = pick("muted", "textMuted", "secondary", fallback="#A6B3C1")
    line = pick("border", fallback="#344354")
    accent = pick("accent", "blue", fallback=accent)
    accent_secondary = pick("accent_secondary", fallback=accent_secondary)

    pad_y = 8 if density == "comfortable" else 5
    row_height = 34 if density == "comfortable" else 28

    try:
        root.configure(background=canvas)
        root.option_add("*tearOff", False)
        for option, value in {
            "*Text.background": surface,
            "*Text.foreground": text,
            "*Text.insertBackground": accent,
            "*Text.selectBackground": accent,
            "*Text.selectForeground": text,
            "*Text.highlightBackground": line,
            "*Text.highlightColor": accent,
            "*Listbox.background": surface,
            "*Listbox.foreground": text,
            "*Listbox.selectBackground": floating,
            "*Listbox.selectForeground": text,
            "*Menu.background": surface,
            "*Menu.foreground": text,
            "*Menu.activeBackground": floating,
            "*Menu.activeForeground": text,
        }.items():
            root.option_add(option, value)
    except tk.TclError:
        pass

    theme.configure(".", background=canvas, foreground=text,
                    font=("Segoe UI", 10), borderwidth=0)
    theme.configure("TFrame", background=canvas)
    theme.configure("Page.TFrame", background=canvas)
    theme.configure("Pane.TFrame", background=surface, relief="solid", borderwidth=1)
    theme.configure("Panel.TFrame", background=surface, relief="solid", borderwidth=1)
    theme.configure("Raised.TFrame", background=raised, relief="solid", borderwidth=1)
    theme.configure("Floating.TFrame", background=floating, relief="ridge", borderwidth=1)
    theme.configure("Studio.Pane.TFrame", background=surface, relief="solid", borderwidth=1)
    theme.configure("Sovereign.Surface.TFrame", background=surface, relief="solid", borderwidth=1)
    theme.configure("Sovereign.Raised.TFrame", background=raised, relief="solid", borderwidth=1)
    theme.configure("Sovereign.Floating.TFrame", background=floating, relief="ridge", borderwidth=1)

    theme.configure("TLabel", background=canvas, foreground=text)
    theme.configure("Panel.TLabel", background=surface, foreground=text)
    theme.configure("Muted.TLabel", background=canvas, foreground=muted)
    theme.configure("Subtle.Panel.TLabel", background=surface, foreground=muted)
    theme.configure("Sovereign.Eyebrow.TLabel", background=surface, foreground=accent_secondary,
                    font=("Segoe UI", 8, "bold"))
    theme.configure("Sovereign.Title.TLabel", background=canvas, foreground=text,
                    font=("Segoe UI Variable", 21, "bold"))
    theme.configure("Sovereign.Metric.TLabel", background=surface, foreground=accent,
                    font=("Cascadia Mono", 20, "bold"))
    theme.configure("Sovereign.Status.TLabel", background=raised, foreground=accent_secondary,
                    font=("Cascadia Mono", 9, "bold"))

    theme.configure("TButton", background=raised, foreground=text, bordercolor=line,
                    lightcolor=raised, darkcolor=canvas, borderwidth=1, relief="flat",
                    focusthickness=2, focuscolor=accent, padding=(14, pad_y))
    theme.map("TButton",
              background=[("disabled", surface), ("pressed", floating), ("active", floating)],
              foreground=[("disabled", muted), ("pressed", text), ("active", text)])
    theme.configure("Accent.TButton", background=accent, foreground=pick("accent_ink", "on_blue", fallback="#10151B"),
                    bordercolor=accent, lightcolor=accent, darkcolor=accent,
                    font=("Segoe UI Semibold", 10), padding=(16, pad_y))
    theme.map("Accent.TButton",
              background=[("disabled", raised), ("pressed", accent_secondary), ("active", accent_secondary)],
              foreground=[("disabled", muted)])
    theme.configure("Sovereign.Primary.TButton", background=accent,
                    foreground=pick("accent_ink", "on_blue", fallback="#10151B"),
                    bordercolor=accent, padding=(16, pad_y), font=("Segoe UI Semibold", 10))
    theme.configure("Sovereign.Quiet.TButton", background=raised, foreground=text,
                    bordercolor=line, padding=(13, pad_y))
    theme.configure("Sovereign.Danger.TButton", background="#49292E", foreground="#FFDCDD",
                    bordercolor="#8B4A53", padding=(13, pad_y))
    theme.map("Sovereign.Quiet.TButton", background=[("active", floating), ("pressed", surface)])
    theme.map("Sovereign.Danger.TButton", background=[("active", "#62353B"), ("pressed", "#351D22")])

    theme.configure("TEntry", fieldbackground=surface, foreground=text,
                    insertcolor=accent, bordercolor=line, lightcolor=accent,
                    darkcolor=line, padding=(10, 8))
    theme.map("TEntry", bordercolor=[("focus", accent)],
              fieldbackground=[("disabled", raised)])
    theme.configure("TCombobox", fieldbackground=surface, foreground=text,
                    background=raised, arrowcolor=accent, bordercolor=line,
                    padding=(9, 7))
    theme.map("TCombobox", fieldbackground=[("readonly", surface), ("disabled", raised)],
              foreground=[("readonly", text), ("disabled", muted)],
              bordercolor=[("focus", accent)])

    theme.configure("Treeview", background=surface, fieldbackground=surface,
                    foreground=text, bordercolor=line, rowheight=row_height)
    theme.configure("Treeview.Heading", background=raised, foreground=muted,
                    relief="flat", padding=(10, pad_y), font=("Segoe UI Semibold", 9))
    theme.map("Treeview", background=[("selected", floating)],
              foreground=[("selected", text)])

    theme.configure("TNotebook", background=canvas, borderwidth=0,
                    tabmargins=(3, 4, 3, 0))
    theme.configure("TNotebook.Tab", background=raised, foreground=muted,
                    padding=(15, pad_y), borderwidth=0)
    theme.map("TNotebook.Tab", background=[("selected", surface), ("active", floating)],
              foreground=[("selected", accent), ("active", text)])

    theme.configure("Horizontal.TProgressbar", background=accent,
                    troughcolor=raised, bordercolor=line, thickness=8)
    theme.configure("Vertical.TProgressbar", background=accent,
                    troughcolor=raised, bordercolor=line, thickness=8)
    theme.configure("TScrollbar", background=raised, troughcolor=canvas,
                    bordercolor=canvas, arrowcolor=muted)
    theme.map("TScrollbar", background=[("active", floating)])
    theme.configure("Horizontal.TScale", background=surface, troughcolor=raised,
                    sliderthickness=16)
    theme.configure("Vertical.TScale", background=surface, troughcolor=raised,
                    sliderthickness=16)
    theme.configure("TSeparator", background=line)
    return theme


__all__ = ["apply_sovereign_ttk"]
