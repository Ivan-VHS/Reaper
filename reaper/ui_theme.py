"""UTKA Imperial Noir semantic theme primitives for Reaper Studio."""
from __future__ import annotations

import ctypes
import json
import os
import subprocess
import sys
from pathlib import Path
import tkinter as tk
from tkinter import ttk
from typing import Iterator

THEME_ENV = "REAPER_UI_THEME"

# Shared visual geometry. Blur is a native-overlay target, not a Tk widget effect.
VISUAL_SPACING_SCALE_PX = (4, 8, 12, 16, 24, 32, 48)
MINIMUM_INTERACTIVE_TARGET_PX = 44
FOCUS_RING_WIDTH_PX = 2
MATERIAL_BLUR_DEFAULT_PX = 18
MOTION_FEEDBACK_MS = (80, 140)
MOTION_PANEL_MS = (160, 240)
MOTION_CONTEXT_MS = (260, 380)
ECO_VISUALS_MAX_MS = 80


def spacing_px(index: int) -> int:
    """Resolve a spacing token; large indices intentionally saturate at the last token."""
    if isinstance(index, bool) or not isinstance(index, int) or index < 0:
        raise ValueError("spacing index must be a non-negative integer")
    return VISUAL_SPACING_SCALE_PX[min(index, len(VISUAL_SPACING_SCALE_PX) - 1)]
PALETTES: dict[str, dict[str, str]] = {
    "light": {
        "bg": "#F1F5F7", "surface": "#EDF4F7", "elevated": "#E4EDF1",
        "fg": "#122D3C", "secondary": "#365666", "muted": "#526F7D",
        "heading": "#286783", "blue": "#5B43B5", "blue_hover": "#1F536A", "on_blue": "#FFFFFF",
        "red": "#A44847", "red_hover": "#8F3A3A", "on_red": "#FFFFFF",
        "border": "#BFCDD3", "focus": "#875B24",
        "selection": "#D8E7ED", "selection_fg": "#122D3C", "disabled": "#6A7B83",
    },
    "dark": {
        "bg": "#081B29", "surface": "#102B3D", "elevated": "#17384B",
        "fg": "#FFFFFF", "secondary": "#C6D5DE", "muted": "#A1B6C1",
        "heading": "#FFFFFF", "blue": "#7EB9D1", "blue_hover": "#9ACBE0", "on_blue": "#08202C",
        "red": "#FF9A90", "red_hover": "#FFC0B6", "on_red": "#071A2D",
        "border": "#3F6172", "focus": "#8AB6FF",
        "selection": "#254A5E", "selection_fg": "#FFFFFF", "disabled": "#A6A6A6",
    },
    "mora": {
        "bg": "#050505", "surface": "#141414", "elevated": "#1F1F1F",
        "fg": "#FFFFFF", "secondary": "#F5EED6", "muted": "#D4D4D4",
        "heading": "#FFFFFF", "blue": "#FFE600", "blue_hover": "#E09F00", "on_blue": "#0A0A0A",
        "red": "#B51A10", "red_hover": "#8F3A3A", "on_red": "#FFFFFF",
        "border": "#4A4A4A", "focus": "#F7FF00",
        "selection": "#2E2E2E", "selection_fg": "#FFFFFF", "disabled": "#737373",
        "glass": "#141414", "glass_elevated": "#1F1F1F",
        "glass_border": "#4A4A4A", "gold_glint": "#FFE600",
        "progress_track": "#2E2E2E", "progress_fill": "#FFE600",
    },
}

# Preserve the previously shipped atmospheric theme presets alongside the
# 2026 light/dark semantic defaults. They remain selectable via REAPER_UI_THEME.
PALETTES.update({
    "dawn": {
        "bg": "#F3F6FA", "surface": "#FFFFFF", "elevated": "#EAF0F8",
        "fg": "#10243A", "secondary": "#365A83", "muted": "#526A82",
        "heading": "#0039A6", "blue": "#0039A6", "blue_hover": "#0A1E46", "on_blue": "#FFFFFF",
        "red": "#B51A10", "red_hover": "#D52B1E", "on_red": "#FFFFFF",
        "border": "#CBD6E4", "focus": "#D52B1E", "selection": "#0039A6",
        "selection_fg": "#FFFFFF", "disabled": "#74849A",
    },
    "sunset": {
        "bg": "#F5EFE8", "surface": "#FFF9F2", "elevated": "#EDE2D5",
        "fg": "#322B2A", "secondary": "#68564F", "muted": "#78685F",
        "heading": "#0039A6", "blue": "#0039A6", "blue_hover": "#0A1E46", "on_blue": "#FFFFFF",
        "red": "#B51A10", "red_hover": "#D52B1E", "on_red": "#FFFFFF",
        "border": "#D8C5B5", "focus": "#D52B1E", "selection": "#0039A6",
        "selection_fg": "#FFFFFF", "disabled": "#887D74",
    },
    "night": {
        "bg": "#050505", "surface": "#101010", "elevated": "#181818",
        "fg": "#FFFFFF", "secondary": "#E5E5E5", "muted": "#A6A6A6",
        "heading": "#FFFFFF", "blue": "#73B7FF", "blue_hover": "#9ACBFF", "on_blue": "#071A2D",
        "red": "#FF7D78", "red_hover": "#FFA39B", "on_red": "#190B0B",
        "border": "#3A3A3A", "focus": "#9ACBFF", "selection": "#174C7D",
        "selection_fg": "#FFFFFF", "disabled": "#A6A6A6",
    },
})



def contrast_ratio(foreground: str, background: str) -> float:
    """Return WCAG contrast ratio for two #RRGGBB colors."""
    def luminance(value: str) -> float:
        raw = value.lstrip("#")
        if len(raw) != 6:
            raise ValueError(f"Expected #RRGGBB color, got {value!r}")
        channels = [int(raw[i:i + 2], 16) / 255 for i in (0, 2, 4)]
        linear = [
            channel / 12.92 if channel <= 0.04045
            else ((channel + 0.055) / 1.055) ** 2.4
            for channel in channels
        ]
        return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]

    first, second = sorted((luminance(foreground), luminance(background)), reverse=True)
    return (first + 0.05) / (second + 0.05)


def _install_semantic_status_tokens() -> None:
    """Apply the canonical 22-color system to every persisted theme name."""
    for theme_name, palette in PALETTES.items():
        light = theme_name in {"light", "dawn", "sunset"}
        if light:
            palette.update({
                "bg": "#FCFBF7", "surface": "#FFFFFF", "elevated": "#F2F2F0",
                "fg": "#0A0A0A", "secondary": "#2E2E2E", "muted": "#4A4A4A",
                "heading": "#0A0A0A", "blue": "#FFE600", "blue_hover": "#E09F00", "on_blue": "#0A0A0A",
                "red": "#FF7D78", "red_hover": "#FFA39B", "on_red": "#190B0B",
                "border": "#D4D4D4", "focus": "#0A0A0A",
                "selection": "#FFF9B0", "selection_fg": "#0A0A0A", "disabled": "#4A4A4A",
                "glass": "#FFFFFF", "glass_elevated": "#F2F2F0", "glass_border": "#D4D4D4",
                "gold_glint": "#A66A00", "progress_track": "#E5E3DC", "progress_fill": "#FFE600",
                "surface_low": "#F4F3EE", "surface_high": "#FFFFFF",
                "edge_light": "#FFFFFF", "edge_shadow": "#C9C7C0",
                "success": "#176B45", "warning": "#7A4A00", "error": "#B51A10", "info": "#174C7D",
                "brand": "#FFE600", "brand_hover": "#E09F00", "on_brand": "#0A0A0A",
                "brand_secondary": "#CCA000", "on_brand_secondary": "#0A0A0A",
            })
        else:
            palette.update({
                "bg": "#050505", "surface": "#141414", "elevated": "#1F1F1F",
                "fg": "#FFFFFF", "secondary": "#F5EED6", "muted": "#D4D4D4",
                "heading": "#FFFFFF", "blue": "#FFE600", "blue_hover": "#E09F00", "on_blue": "#0A0A0A",
                "red": "#FFC400", "red_hover": "#E09F00", "on_red": "#0A0A0A",
                "border": "#4A4A4A", "focus": "#F7FF00",
                "selection": "#2E2E2E", "selection_fg": "#FFFFFF", "disabled": "#737373",
                "glass": "#111315", "glass_elevated": "#1A1C20", "glass_border": "#34373D",
                "gold_glint": "#FFD700", "progress_track": "#292B2F", "progress_fill": "#FFE600",
                "surface_low": "#0D0E0F", "surface_high": "#262626",
                "edge_light": "#34373D", "edge_shadow": "#080808",
                "success": "#79C99A", "warning": "#FFC400", "error": "#FF7D78", "info": "#79B8FF",
                "brand": "#FFE600", "brand_hover": "#E09F00", "on_brand": "#0A0A0A",
                "brand_secondary": "#CCA000", "on_brand_secondary": "#0A0A0A",
            })


def palette_contrast_issues(palette: dict[str, str]) -> list[str]:
    """Return WCAG AA text-pair violations for a semantic desktop palette."""
    required_pairs = (
        ("fg", "bg"), ("fg", "surface"), ("muted", "bg"),
        ("heading", "bg"), ("on_blue", "blue"), ("on_red", "red"),
        ("selection_fg", "selection"), ("success", "bg"),
        ("warning", "bg"), ("error", "bg"), ("info", "bg"), ("on_brand", "brand"),
        ("on_brand_secondary", "brand_secondary"),
    )
    issues = []
    for foreground, background in required_pairs:
        if foreground not in palette or background not in palette:
            issues.append(f"missing token: {foreground}/{background}")
        elif contrast_ratio(palette[foreground], palette[background]) < 4.5:
            issues.append(
                f"{foreground}/{background} contrast is below 4.5:1"
            )
    return issues


_install_semantic_status_tokens()


def set_dpi_awareness() -> None:
    """Request per-monitor DPI awareness on Windows before creating Tk."""
    if os.name != "nt":
        return
    try:
        user32 = ctypes.windll.user32
        setter = getattr(user32, "SetProcessDpiAwarenessContext", None)
        if setter is not None:
            setter(ctypes.c_void_p(-4))  # PER_MONITOR_AWARE_V2
        else:
            user32.SetProcessDPIAware()
    except (AttributeError, OSError):
        return


def _settings_path(app_key: str) -> Path:
    base = os.environ.get("APPDATA")
    if base:
        return Path(base) / app_key / "ui-settings.json"
    config_home = Path(os.environ.get("XDG_CONFIG_HOME", Path.home() / ".config"))
    return config_home / app_key / "ui-settings.json"


def _load_theme(app_key: str) -> str:
    try:
        payload = json.loads(_settings_path(app_key).read_text(encoding="utf-8"))
        theme = payload.get("theme") if isinstance(payload, dict) else None
        return theme if theme in PALETTES else "mora"
    except (OSError, ValueError, TypeError):
        return "mora"


def _save_theme(app_key: str, theme: str) -> None:
    path = _settings_path(app_key)
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(
            json.dumps({"version": 1, "theme": theme}, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )
    except OSError:
        return


def _system_dark() -> bool:
    if sys.platform == "win32":
        try:
            import winreg
            with winreg.OpenKey(
                winreg.HKEY_CURRENT_USER,
                r"Software\Microsoft\Windows\CurrentVersion\Themes\Personalize",
            ) as key:
                value, _ = winreg.QueryValueEx(key, "AppsUseLightTheme")
                return int(value) == 0
        except (OSError, ImportError, ValueError):
            return False
    if sys.platform == "darwin":
        try:
            result = subprocess.run(
                ["defaults", "read", "-g", "AppleInterfaceStyle"],
                capture_output=True, text=True, timeout=1, check=False,
            )
            return result.stdout.strip().casefold() == "dark"
        except (OSError, subprocess.SubprocessError):
            return False
    gtk_theme = os.environ.get("GTK_THEME", "").casefold()
    return gtk_theme.endswith(":dark") or "-dark" in gtk_theme


def palette_for(mode: str = "system", *, system_dark: bool | None = None) -> dict[str, str]:
    """Compatibility adapter for the previous Reaper theme API."""
    requested = str(mode or "system").casefold()
    override = os.environ.get(THEME_ENV, "").casefold()
    if requested == "system" and override in PALETTES:
        requested = override
    if requested == "system":
        requested = "dark" if (_system_dark() if system_dark is None else system_dark) else "light"
    if requested not in PALETTES:
        raise ValueError("Theme must be 'system', 'light', 'dark', 'dawn', 'sunset' or 'night'")
    result = dict(PALETTES[requested])
    issues = palette_contrast_issues(result)
    if issues:
        raise ValueError("Theme palette fails Stage 0.1 UI/UX contrast contract: " + "; ".join(issues))
    result.update({
        "mode": requested, "page": result["bg"], "surface_alt": result["elevated"],
        "text": result["fg"], "accent": result["brand"], "accent_hover": result["brand_hover"],
        "danger": result["red"], "editor": result["surface"],
        "editor_text": result["fg"], "log": result["surface"], "log_text": result["fg"],
    })
    return result


def _walk(widget: tk.Misc) -> Iterator[tk.Misc]:
    for child in widget.winfo_children():
        yield child
        yield from _walk(child)


def _paint_native_widgets(root: tk.Misc, palette: dict[str, str]) -> None:
    for widget in _walk(root):
        try:
            widget_class = widget.winfo_class()
            if widget_class in {"Text", "Listbox", "Entry"}:
                widget.configure(
                    background=palette["surface"], foreground=palette["fg"],
                    insertbackground=palette["fg"], selectbackground=palette["selection"],
                    selectforeground=palette["selection_fg"],
                    highlightbackground=palette["border"], highlightcolor=palette["focus"],
                    highlightthickness=1, relief="flat", borderwidth=1,
                )
            elif widget_class == "Menu":
                widget.configure(
                    background=palette["surface"], foreground=palette["fg"],
                    activebackground=palette["selection"],
                    activeforeground=palette["selection_fg"],
                    selectcolor=palette["blue"], relief="flat", borderwidth=0,
                )
        except tk.TclError:
            continue


def apply_theme(root: tk.Misc, app_key: str, theme: str | None = None) -> str:
    """Apply and persist light/dark semantic tokens across all Studio surfaces."""
    mora_theme = os.environ.get("MORA_THEME_MODE", "").strip().casefold()
    inherited_theme = mora_theme if mora_theme in {"light", "dark"} else None
    selected = theme if theme in PALETTES else (
        getattr(root, "_dak_theme", None) or _load_theme(app_key)
    )
    palette = PALETTES[selected]
    root._dak_theme = selected  # type: ignore[attr-defined]
    root._dak_palette = dict(palette)  # type: ignore[attr-defined]
    try:
        root.configure(background=palette["bg"])
        root.option_add("*Font", ("Segoe UI", 10))
        for key, value in {
            "*Text.background": palette["surface"], "*Text.foreground": palette["fg"],
            "*Text.insertBackground": palette["fg"], "*Text.selectBackground": palette["selection"],
            "*Text.selectForeground": palette["selection_fg"], "*Text.highlightBackground": palette["border"],
            "*Text.highlightColor": palette["focus"], "*Listbox.background": palette["surface"],
            "*Listbox.foreground": palette["fg"], "*Listbox.selectBackground": palette["selection"],
            "*Listbox.selectForeground": palette["selection_fg"],
        }.items():
            root.option_add(key, value)
    except tk.TclError:
        pass

    style = ttk.Style(root)
    try:
        if "clam" in style.theme_names():
            style.theme_use("clam")
    except tk.TclError:
        pass

    # Instrument-grade surfaces: crisp edges, shallow depth and readable type.
    # The host compositor may add Mica; these Tk surfaces remain opaque.
    edge_light = palette.get("edge_light", palette["surface"])
    edge_shadow = palette.get("edge_shadow", palette["border"])
    glass = palette.get("glass", palette["surface"])
    glass_edge = palette.get("glass_border", palette["border"])

    style.configure(".", font=("Segoe UI", 10), background=palette["bg"], foreground=palette["fg"])
    style.configure("TFrame", background=palette["bg"])
    style.configure("Pane.TFrame", background=palette["surface"], borderwidth=1, relief="flat")
    style.configure("Workbench.TFrame", background=palette.get("surface_low", palette["surface"]), borderwidth=1, relief="sunken")
    style.configure("Inset.TFrame", background=palette["surface"], borderwidth=1, relief="sunken")
    style.configure("Toolbar.TFrame", background=palette["elevated"], borderwidth=1, relief="raised")
    style.configure("Status.TFrame", background=palette["elevated"], borderwidth=1, relief="sunken")
    style.configure("Glass.TFrame", background=glass, borderwidth=1, bordercolor=glass_edge, lightcolor=palette.get("gold_glint", edge_light), darkcolor=edge_shadow, relief="raised")
    style.configure("TLabel", background=palette["bg"], foreground=palette["fg"], font=("Segoe UI", 10))
    style.configure("Title.TLabel", background=palette["bg"], foreground=palette["heading"], font=("Segoe UI", 18, "bold"))
    style.configure("Section.TLabel", background=palette["bg"], foreground=palette["heading"], font=("Segoe UI", 11, "bold"), padding=(4, 5))
    style.configure("PaneTitle.TLabel", background=palette["elevated"], foreground=palette["secondary"], font=("Segoe UI", 9, "bold"), padding=(8, 6))
    style.configure("Muted.TLabel", background=palette["bg"], foreground=palette["muted"], font=("Segoe UI", 9))
    style.configure("Status.TLabel", background=palette["elevated"], foreground=palette["secondary"], font=("Cascadia Mono", 9))
    style.configure("Instrument.TLabel", background=palette["elevated"], foreground=palette["brand"], font=("Cascadia Mono", 9, "bold"))

    style.configure(
        "TButton", background=palette["surface"], foreground=palette["fg"],
        bordercolor=palette["border"], lightcolor=edge_light, darkcolor=edge_shadow,
        borderwidth=1, relief="raised", focusthickness=2, focuscolor=palette["focus"],
        padding=(10, 7), font=("Segoe UI", 9, "bold"),
    )
    style.map(
        "TButton",
        background=[("disabled", palette["elevated"]), ("pressed", palette["selection"]), ("active", palette["surface_high"] if "surface_high" in palette else palette["elevated"])],
        foreground=[("disabled", palette["disabled"]), ("pressed", palette["selection_fg"]), ("active", palette["fg"])],
        relief=[("pressed", "sunken"), ("!pressed", "raised")],
    )
    style.configure(
        "Toolbar.TButton", background=palette["elevated"], foreground=palette["fg"],
        bordercolor=palette["border"], lightcolor=edge_light, darkcolor=edge_shadow,
        borderwidth=1, relief="raised", padding=(10, 7), font=("Segoe UI", 9, "bold"),
    )
    style.map(
        "Toolbar.TButton",
        background=[("pressed", palette["selection"]), ("active", palette["surface_high"] if "surface_high" in palette else palette["surface"])],
        relief=[("pressed", "sunken"), ("!pressed", "raised")],
    )
    style.configure(
        "Primary.TButton", background=palette["brand"], foreground=palette["on_brand"],
        bordercolor=palette["brand"], lightcolor=palette.get("gold_glint", edge_light), darkcolor=edge_shadow,
        borderwidth=1, relief="raised", padding=(12, 8), font=("Segoe UI", 9, "bold"),
    )
    style.map(
        "Primary.TButton",
        background=[("disabled", palette["elevated"]), ("pressed", palette["brand"]), ("active", palette["brand_hover"])],
        foreground=[("disabled", palette["disabled"]), ("!disabled", palette["on_brand"])],
        relief=[("pressed", "sunken"), ("!pressed", "raised")],
    )
    style.configure(
        "Danger.TButton", background=palette["surface"], foreground=palette["fg"],
        bordercolor=palette["red"], lightcolor=edge_light, darkcolor=edge_shadow,
        borderwidth=1, relief="raised", padding=(10, 7), font=("Segoe UI", 9, "bold"),
    )
    style.map(
        "Danger.TButton",
        background=[("disabled", palette["elevated"]), ("pressed", palette["selection"]), ("active", palette["surface"])],
        foreground=[("disabled", palette["disabled"]), ("!disabled", palette["fg"])],
        relief=[("pressed", "sunken"), ("!pressed", "raised")],
    )
    style.configure("TEntry", fieldbackground=palette["surface"], foreground=palette["fg"], bordercolor=palette["border"], relief="sunken", borderwidth=1, padding=(8, 6))
    style.map("TEntry", fieldbackground=[("focus", palette["surface"])], bordercolor=[("focus", palette["focus"])])
    style.configure("TNotebook", background=palette["bg"], borderwidth=0, tabmargins=(0, 2, 0, 0))
    style.configure("TNotebook.Tab", background=palette["elevated"], foreground=palette["secondary"], padding=(12, 7), font=("Segoe UI", 9, "bold"))
    style.map(
        "TNotebook.Tab",
        background=[("selected", palette["surface"]), ("active", palette["selection"])],
        foreground=[("selected", palette["fg"]), ("active", palette["fg"])],
    )
    style.configure(
        "Treeview", background=palette["surface"], fieldbackground=palette["surface"],
        foreground=palette["fg"], rowheight=30, bordercolor=palette["border"], relief="flat",
        font=("Cascadia Mono", 9),
    )
    style.configure("Treeview.Heading", background=palette["elevated"], foreground=palette["fg"], font=("Segoe UI", 9, "bold"), padding=(8, 6))
    style.map("Treeview", background=[("selected", palette["selection"])], foreground=[("selected", palette["selection_fg"])])
    style.configure("TLabelFrame", background=palette["bg"], foreground=palette["fg"], bordercolor=palette["border"])
    style.configure("TLabelFrame.Label", background=palette["bg"], foreground=palette["heading"], font=("Segoe UI", 9, "bold"))
    style.configure("TSeparator", background=palette["border"])
    style.configure("Horizontal.TProgressbar", background=palette["brand"], troughcolor=palette["progress_track"])
    
    # Product-level surfaces used by Studio panes and future inspectors.
    style.configure(
        "Hero.TFrame", background=palette["surface"], borderwidth=1,
        bordercolor=palette["border"], relief="raised", padding=(18, 14),
    )
    style.configure(
        "Card.TFrame", background=palette["elevated"], borderwidth=1,
        bordercolor=palette["border"], relief="raised", padding=(14, 12),
    )
    style.configure(
        "Inspector.TFrame", background=palette["surface"], borderwidth=1,
        bordercolor=palette["border"], relief="sunken", padding=(12, 10),
    )
    style.configure(
        "HeroTitle.TLabel", background=palette["surface"],
        foreground=palette["heading"], font=("Segoe UI", 20, "bold"),
    )
    style.configure(
        "Eyebrow.TLabel", background=palette["surface"],
        foreground=palette["brand"], font=("Cascadia Mono", 8, "bold"),
        padding=(0, 2),
    )
    style.configure(
        "Metric.TLabel", background=palette["elevated"],
        foreground=palette["brand"], font=("Cascadia Mono", 17, "bold"),
    )
    style.configure(
        "CardTitle.TLabel", background=palette["elevated"],
        foreground=palette["heading"], font=("Segoe UI", 10, "bold"),
        padding=(2, 4),
    )
    style.configure(
        "Readout.TLabel", background=palette["elevated"],
        foreground=palette["secondary"], font=("Cascadia Mono", 9),
        padding=(8, 6),
    )
    style.configure(
        "Quiet.TButton", background=palette["surface"],
        foreground=palette["secondary"], bordercolor=palette["border"],
        lightcolor=edge_light, darkcolor=edge_shadow, borderwidth=1,
        relief="raised", padding=(10, 7), font=("Segoe UI", 9, "bold"),
    )
    style.map(
        "Quiet.TButton",
        background=[("disabled", palette["elevated"]), ("pressed", palette["selection"]), ("active", palette["elevated"])],
        foreground=[("disabled", palette["disabled"]), ("active", palette["fg"])],
        relief=[("pressed", "sunken"), ("!pressed", "raised")],
    )
    style.configure(
        "Treeview", background=palette["surface"], fieldbackground=palette["surface"],
        foreground=palette["fg"], rowheight=34, bordercolor=palette["border"],
        relief="flat", font=("Cascadia Mono", 9),
    )
    style.configure(
        "Treeview.Heading", background=palette["elevated"],
        foreground=palette["secondary"], font=("Segoe UI", 9, "bold"),
        padding=(10, 8), relief="flat",
    )
    style.map(
        "Treeview",
        background=[("selected", palette["selection"])],
        foreground=[("selected", palette["selection_fg"])],
    )
    style.configure(
        "Vertical.TScrollbar", background=palette["elevated"],
        troughcolor=palette["bg"], bordercolor=palette["border"],
        arrowcolor=palette["secondary"], gripcount=0,
    )
    _paint_native_widgets(root, palette)
    root._anatidae_native_backdrop = apply_native_backdrop(root)  # type: ignore[attr-defined]
    _save_theme(app_key, selected)
    return selected


def toggle_theme(root: tk.Misc, app_key: str) -> str:
    current = getattr(root, "_dak_theme", _load_theme(app_key))
    order = ("mora", "dawn", "sunset", "night")
    if current in {"light", "dark"}:
        current = "night" if current == "dark" else "dawn"
    next_mode = order[(order.index(current) + 1) % len(order)] if current in order else order[0]
    return apply_theme(root, app_key, next_mode)


def apply_ui_theme(root: tk.Misc, mode: str = "system") -> dict[str, str]:
    """Legacy API retained for callers that explicitly choose a theme mode."""
    colors = palette_for(mode)
    apply_theme(root, "reaper-studio", colors["mode"])
    return colors


def native_backdrop_policy(platform_name: str | None = None) -> str:
    """Choose Windows 11 Mica when available; keep a solid cross-platform fallback."""
    return "mica" if (platform_name or sys.platform) == "win32" else "opaque"


def apply_native_backdrop(root: tk.Misc) -> bool:
    """Request the Windows system Mica backdrop without making it a runtime dependency."""
    if native_backdrop_policy() != "mica":
        return False
    try:
        root.update_idletasks()
        handle = root.winfo_id()
        dwmapi = ctypes.WinDLL("dwmapi", use_last_error=True)
        set_attribute = dwmapi.DwmSetWindowAttribute
        set_attribute.argtypes = (
            ctypes.c_void_p, ctypes.c_uint, ctypes.c_void_p, ctypes.c_uint,
        )
        set_attribute.restype = ctypes.c_long
        backdrop_type = ctypes.c_int(2)  # DWMSBT_MAINWINDOW
        result = set_attribute(
            ctypes.c_void_p(handle), 38, ctypes.byref(backdrop_type),
            ctypes.sizeof(backdrop_type),
        )
        return result == 0
    except (AttributeError, OSError, tk.TclError, TypeError, ValueError):
        return False
