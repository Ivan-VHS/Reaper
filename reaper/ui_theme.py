"""Mora noir and signal-yellow theme primitives for Reaper Studio."""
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

from .syntax_spectrum import syntax_palette_for as _spectrum_palette_for

THEME_ENV = "REAPER_UI_THEME"


def syntax_palette_for(mode: str = "dark") -> dict[str, str]:
    """Expose Reaper Spectrum syntax colours independently from Studio chrome."""
    return _spectrum_palette_for(mode)
PALETTES: dict[str, dict[str, str]] = {
    "light": {
        "bg": "#F2F3F0", "surface": "#FFFFFF", "elevated": "#E9ECE8",
        "fg": "#151719", "secondary": "#41464B", "muted": "#626A70",
        "heading": "#151719", "blue": "#B99200", "blue_hover": "#A78200", "on_blue": "#101109",
        "red": "#A43E3B", "red_hover": "#862E2C", "on_red": "#FFFFFF",
        "border": "#D8DDDA", "focus": "#765900",
        "selection": "#F4E8B9", "selection_fg": "#2B2108", "disabled": "#687076",
    },
    "dark": {
        "bg": "#08090B", "surface": "#12151A", "elevated": "#191D23",
        "fg": "#F6F7F4", "secondary": "#D2D5D9", "muted": "#A5ABB4",
        "heading": "#F6F7F4", "blue": "#FFE600", "blue_hover": "#FFF29A", "on_blue": "#101109",
        "red": "#E37C78", "red_hover": "#F09B96", "on_red": "#111111",
        "border": "#343941", "focus": "#FFE600",
        "selection": "#3B3500", "selection_fg": "#FFFFFF", "disabled": "#7F8792",
    },
    "mora": {
        "bg": "#050505", "surface": "#101010", "elevated": "#181818", 
        "fg": "#FFFFFF", "secondary": "#D8D8D8", "muted": "#A3A3A3",
        "heading": "#FFFFFF", "blue": "#FFE600", "blue_hover": "#FFF29A", "on_blue": "#070707",
        "red": "#FF7777", "red_hover": "#FF9A9A", "on_red": "#070707",
        "border": "#343434", "focus": "#FFE600",
        "selection": "#29250D", "selection_fg": "#FFFFFF", "disabled": "#858585",
    },
    "reaper2027": {
        "bg": "#0A0A0A", "surface": "#141414", "elevated": "#1F1F1F",
        "fg": "#FFFFFF", "secondary": "#F5EED6", "muted": "#BDB8A7",
        "heading": "#FFFFFF", "blue": "#FFE600", "blue_hover": "#FFF36A", "on_blue": "#0A0A0A",
        "red": "#FF7A73", "red_hover": "#FF978F", "on_red": "#0A0A0A",
        "border": "#383838", "focus": "#FFE600",
        "selection": "#3C3500", "selection_fg": "#FFFFFF", "disabled": "#969696",
    },
}

# Preserve historical user settings without maintaining duplicate palettes.
# These names are compatibility aliases; the canonical visual identities are light/dark.
PALETTES.update({
    "dawn": dict(PALETTES["light"]),
    "sunset": dict(PALETTES["light"]),
    "night": dict(PALETTES["dark"]),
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
    """Keep success, warning, error and info roles distinct from brand chrome."""
    for theme_name, palette in PALETTES.items():
        dark = theme_name in {"dark", "night", "mora", "reaper2027"}
        palette.update({
            "success": "#2EAD68" if dark else "#187A45",
            "warning": "#FFD600" if dark else "#8A5A00",
            "error": "#FF6B72" if dark else "#B5122D",
            "info": "#6CA8FF" if dark else "#0039A6",
        })
        if theme_name == "mora":
            palette.update({
                "success": "#6EDAA3", "warning": "#FFE600",
                "error": "#FF7777", "info": "#D7D7D2",
                "brand": "#FFE600", "brand_hover": "#FFF29A",
                "on_brand": "#070707", "brand_secondary": "#D7D7D2",
                "on_brand_secondary": "#070707",
            })
            continue

        palette.update({
            "brand": palette["blue"],
            "brand_hover": palette["blue_hover"],
            "on_brand": palette["on_blue"],
            "brand_secondary": palette["focus"],
            "on_brand_secondary": (
                "#071A2D"
                if contrast_ratio("#071A2D", palette["focus"])
                >= contrast_ratio("#FFFFFF", palette["focus"])
                else "#FFFFFF"
            ),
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


# Normalize every selectable Studio palette to the shared Mora surface language.
# Light mode remains available, but its brand, focus and action colors are still yellow.
for _theme_name, _palette in PALETTES.items():
    _light = _theme_name in {"light", "dawn", "sunset"}
    if _light:
        _palette.update({
            "bg": "#FFFFFF", "surface": "#F5F5F5", "elevated": "#ECECEC",
            "fg": "#080808", "secondary": "#303030", "muted": "#666666",
            "heading": "#080808", "blue": "#B18F00", "blue_hover": "#8C7200",
            "on_blue": "#080808", "red": "#AA4541", "red_hover": "#8F3431",
            "on_red": "#FFFFFF", "border": "#D0D0D0", "focus": "#8C7200",
            "selection": "#FFF1A3", "selection_fg": "#080808", "disabled": "#767676",
        })
    else:
        _palette.update({
            "bg": "#080808", "surface": "#141414", "elevated": "#202020",
            "fg": "#FFFFFF", "secondary": "#E5E5E5", "muted": "#A6A6A6",
            "heading": "#FFFFFF", "blue": "#FFD700", "blue_hover": "#FFE45C",
            "on_blue": "#080808", "red": "#FF7777", "red_hover": "#FF9A9A",
            "on_red": "#080808", "border": "#3A3A3A", "focus": "#FFD700",
            "selection": "#2B2200", "selection_fg": "#FFFFFF", "disabled": "#858585",
        })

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
    fallback = "reaper2027" if app_key == "reaper-studio" else "mora"
    try:
        payload = json.loads(_settings_path(app_key).read_text(encoding="utf-8"))
        theme = payload.get("theme") if isinstance(payload, dict) else None
        if theme == "mora" and app_key == "reaper-studio":
            return "reaper2027"
        return theme if theme in PALETTES else fallback
    except (OSError, ValueError, TypeError):
        return fallback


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
        root.option_add("*Font", ("Segoe UI", 12))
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
    style.configure(".", font=("Segoe UI", 12), background=palette["bg"], foreground=palette["fg"])
    style.configure("TFrame", background=palette["bg"])
    style.configure("Pane.TFrame", background=palette["surface"])
    style.configure("Sovereign.Panel.TFrame", background=palette["surface"], relief="solid", borderwidth=1)
    style.configure("Sovereign.Raised.TFrame", background=palette["elevated"], relief="solid", borderwidth=1)
    style.configure("Sovereign.Eyebrow.TLabel", background=palette["surface"], foreground="#72D4FF",
                    font=("Segoe UI", 9, "bold"))
    style.configure("Sovereign.Metric.TLabel", background=palette["surface"], foreground=palette["blue"],
                    font=("Cascadia Mono", 20, "bold"))
    style.configure("TLabel", background=palette["bg"], foreground=palette["fg"])
    style.configure("Title.TLabel", background=palette["bg"], foreground=palette["heading"], font=("Segoe UI", 20, "bold"))
    style.configure("Section.TLabel", background=palette["bg"], foreground=palette["heading"], font=("Segoe UI", 12, "bold"), padding=(4, 5))
    style.configure("Muted.TLabel", background=palette["bg"], foreground=palette["muted"])
    style.configure(
        "TButton", background=palette["surface"], foreground=palette["fg"],
        bordercolor=palette["border"], lightcolor=palette["surface"], darkcolor=palette["border"],
        borderwidth=1, relief="flat", focusthickness=2, focuscolor=palette["focus"],
        padding=(14, 13),
    )
    style.map(
        "TButton",
        background=[("disabled", palette["elevated"]), ("pressed", palette["selection"]), ("active", palette["elevated"])],
        foreground=[("disabled", palette["disabled"]), ("pressed", palette["selection_fg"]), ("active", palette["fg"])],
    )
    style.configure(
        "Primary.TButton", background=palette["brand"], foreground=palette["on_brand"],
        bordercolor=palette["brand"], lightcolor=palette["brand"], darkcolor=palette["brand"],
        padding=(15, 13),
    )
    style.map(
        "Primary.TButton",
        background=[("disabled", palette["elevated"]), ("pressed", palette["brand"]), ("active", palette["brand_hover"])],
        foreground=[("disabled", palette["disabled"]), ("!disabled", palette["on_brand"])],
    )
    style.configure(
        "Danger.TButton", background=palette["surface"], foreground=palette["fg"],
        bordercolor=palette["red"], lightcolor=palette["surface"], darkcolor=palette["red"],
        padding=(14, 13),
    )
    style.map(
        "Danger.TButton",
        background=[("disabled", palette["elevated"]), ("pressed", palette["selection"]), ("active", palette["surface"])],
        foreground=[("disabled", palette["disabled"]), ("!disabled", palette["fg"])],
    )
    style.configure("TEntry", fieldbackground=palette["surface"], foreground=palette["fg"], bordercolor=palette["border"], padding=(8, 7))
    style.map("TEntry", fieldbackground=[("focus", palette["surface"])], bordercolor=[("focus", palette["focus"])])
    style.configure("TNotebook", background=palette["bg"], borderwidth=0, tabmargins=(0, 3, 0, 0))
    style.configure("TNotebook.Tab", background=palette["elevated"], foreground=palette["secondary"], padding=(16, 13))
    style.map(
        "TNotebook.Tab",
        background=[("selected", palette["surface"]), ("active", palette["selection"])],
        foreground=[("selected", palette["fg"]), ("active", palette["fg"])],
    )
    style.configure(
        "Treeview", background=palette["surface"], fieldbackground=palette["surface"],
        foreground=palette["fg"], rowheight=42, bordercolor=palette["border"], relief="flat",
    )
    style.configure("Treeview.Heading", background=palette["elevated"], foreground=palette["fg"], font=("Segoe UI", 12, "bold"), padding=(9, 9))
    style.map("Treeview", background=[("selected", palette["selection"])], foreground=[("selected", palette["selection_fg"])])
    style.configure("TLabelFrame", background=palette["bg"], foreground=palette["fg"], bordercolor=palette["border"])
    style.configure("TLabelFrame.Label", background=palette["bg"], foreground=palette["heading"], font=("Segoe UI", 12, "bold"))
    style.configure("TSeparator", background=palette["border"])
    style.configure("Horizontal.TProgressbar", background=palette["brand"], troughcolor=palette["elevated"])
    style.configure(
        "TCombobox",
        fieldbackground=palette["surface"], background=palette["elevated"],
        foreground=palette["fg"], bordercolor=palette["border"],
        arrowcolor=palette["brand"], padding=(9, 7),
    )
    style.map(
        "TCombobox",
        fieldbackground=[("readonly", palette["surface"]), ("focus", palette["surface"])],
        foreground=[("readonly", palette["fg"]), ("disabled", palette["disabled"])],
        bordercolor=[("focus", palette["focus"])],
    )
    style.configure(
        "TSpinbox",
        fieldbackground=palette["surface"], background=palette["elevated"],
        foreground=palette["fg"], bordercolor=palette["border"],
        arrowcolor=palette["brand"], padding=(8, 6),
    )
    style.map(
        "TSpinbox",
        fieldbackground=[("readonly", palette["surface"]), ("focus", palette["surface"])],
        foreground=[("disabled", palette["disabled"])],
        bordercolor=[("focus", palette["focus"])],
    )
    for widget_style in ("TCheckbutton", "TRadiobutton"):
        style.configure(
            widget_style,
            background=palette["bg"], foreground=palette["fg"],
            indicatorcolor=palette["surface"], padding=(5, 6),
        )
        style.map(
            widget_style,
            background=[("active", palette["bg"])],
            foreground=[("disabled", palette["disabled"]), ("active", palette["heading"])],
            indicatorcolor=[("selected", palette["brand"]), ("active", palette["elevated"])],
        )
    style.configure(
        "TScale",
        background=palette["bg"], troughcolor=palette["elevated"],
        bordercolor=palette["border"], lightcolor=palette["brand"],
        darkcolor=palette["border"],
    )
    style.configure(
        "TScrollbar",
        background=palette["elevated"], troughcolor=palette["bg"],
        bordercolor=palette["border"], arrowcolor=palette["secondary"],
    )
    style.configure("Card.TFrame", background=palette["surface"], borderwidth=1, relief="solid")
    style.configure(
        "CardTitle.TLabel", background=palette["surface"],
        foreground=palette["heading"], font=("Segoe UI", 12, "bold"),
    )
    style.configure(
        "Status.TLabel", background=palette["bg"],
        foreground=palette["muted"], font=("Segoe UI", 9),
    )
    style.configure(
        "Toolbar.TFrame", background=palette["elevated"], borderwidth=1,
        relief="solid",
    )
    style.configure(
        "Toolbar.TButton", padding=(12, 9),
        background=palette["elevated"], foreground=palette["fg"],
    )
    style.map(
        "Toolbar.TButton",
        background=[("pressed", palette["selection"]), ("active", palette["surface"])],
        foreground=[("active", palette["heading"])],
    )
    style.configure("StudioHeader.TFrame", background=palette["elevated"], borderwidth=1, relief="solid")
    style.configure("StudioBrand.TLabel", background=palette["elevated"], foreground=palette["fg"], font=("Segoe UI Semibold", 13))
    style.configure("StudioMeta.TLabel", background=palette["elevated"], foreground=palette["muted"], font=("Segoe UI", 8))
    style.configure("FileContext.TLabel", background=palette["elevated"], foreground=palette["secondary"], font=("Cascadia Code", 9))
    style.configure("Status.TLabel", background=palette["bg"], foreground=palette["muted"], font=("Segoe UI", 9), padding=(4, 3))
    _paint_native_widgets(root, palette)
    root._anatidae_native_backdrop = apply_native_backdrop(root)  # type: ignore[attr-defined]
    _save_theme(app_key, selected)
    return selected


def toggle_theme(root: tk.Misc, app_key: str) -> str:
    current = getattr(root, "_dak_theme", _load_theme(app_key))
    if app_key == "reaper-studio":
        order = ("reaper2027", "light")
        if current in {"dark", "night", "mora"}:
            current = "reaper2027"
        elif current in {"dawn", "sunset"}:
            current = "light"
    else:
        order = ("mora", "light")
        if current in {"dark", "night", "dawn", "sunset"}:
            current = "mora" if current in {"dark", "night"} else "light"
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


def apply_studio_surface(root: tk.Misc, theme: str | None = None) -> dict[str, str]:
    """Apply the canonical white/cobalt Studio chrome to any Reaper window.

    The calling window inherits the selected theme from its nearest Studio
    ancestor. Product previews and user-authored canvases remain independent.
    """
    from tkinter import font as tkfont
    from .studio_visual import studio_palette_for, studio_platform_fonts

    owner: tk.Misc | None = root
    inherited_theme: str | None = None
    inherited_palette: dict[str, str] | None = None
    while owner is not None:
        inherited_theme = inherited_theme or getattr(owner, "_dak_theme", None)
        inherited_palette = inherited_palette or getattr(owner, "_dak_palette", None)
        if inherited_theme and inherited_palette:
            break
        owner = getattr(owner, "master", None)

    selected = theme or inherited_theme or _load_theme("reaper-studio")
    palette = studio_palette_for(selected, inherited_palette or PALETTES.get(selected, PALETTES["light"]))
    root._studio_palette = palette  # type: ignore[attr-defined]
    root._studio_theme_name = selected  # type: ignore[attr-defined]

    try:
        root.configure(background=palette["bg"])
        fonts = studio_platform_fonts()
        available = {name.casefold() for name in tkfont.families(root)}
        fallback = tkfont.nametofont("TkDefaultFont").actual("family")
        ui_font = fonts["ui"] if fonts["ui"].casefold() in available else fallback
        heading_font = fonts["heading"] if fonts["heading"].casefold() in available else ui_font
        mono_font = fonts["mono"] if fonts["mono"].casefold() in available else tkfont.nametofont("TkFixedFont").actual("family")
        root._studio_fonts = {"ui": ui_font, "heading": heading_font, "mono": mono_font}  # type: ignore[attr-defined]
        root.option_add("*Font", (ui_font, 10))
        for key, value in {
            "*Text.background": palette["surface"],
            "*Text.foreground": palette["fg"],
            "*Text.insertBackground": palette["focus"],
            "*Text.selectBackground": palette["selection"],
            "*Text.selectForeground": palette["selection_fg"],
            "*Text.highlightBackground": palette["border"],
            "*Text.highlightColor": palette["focus"],
            "*Listbox.background": palette["surface"],
            "*Listbox.foreground": palette["fg"],
            "*Listbox.selectBackground": palette["selection"],
            "*Listbox.selectForeground": palette["selection_fg"],
            "*Entry.background": palette["surface"],
            "*Entry.foreground": palette["fg"],
            "*Entry.insertBackground": palette["focus"],
        }.items():
            root.option_add(key, value)
    except tk.TclError:
        fonts = studio_platform_fonts()
        ui_font = fonts["ui"]
        heading_font = fonts["heading"]
        mono_font = fonts["mono"]

    style = ttk.Style(root)
    try:
        if "clam" in style.theme_names():
            style.theme_use("clam")
    except tk.TclError:
        pass

    bg, surface, raised = palette["bg"], palette["surface"], palette["elevated"]
    fg, secondary, muted = palette["fg"], palette["secondary"], palette["muted"]
    accent, on_accent = palette["brand"], palette["on_brand"]
    border = palette["border"]
    border_strong = palette.get("border_strong", border)
    focus = palette["focus"]
    selected_bg, selected_fg = palette["selection"], palette["selection_fg"]

    style.configure(".", font=(ui_font, 10), background=bg, foreground=fg)
    style.configure("TFrame", background=bg)
    style.configure("Pane.TFrame", background=surface)
    style.configure("Card.TFrame", background=surface, borderwidth=1, relief="solid")
    style.configure("TLabel", background=bg, foreground=fg, font=(ui_font, 10))
    style.configure("Title.TLabel", background=bg, foreground=palette["heading"], font=(heading_font, 18, "bold"))
    style.configure("Section.TLabel", background=bg, foreground=palette["heading"], font=(heading_font, 11, "bold"), padding=(0, 4))
    style.configure("Muted.TLabel", background=bg, foreground=muted, font=(ui_font, 9))
    style.configure("PaneTitle.TLabel", background=surface, foreground=fg, font=(heading_font, 10, "bold"), padding=(0, 3))
    style.configure("CardTitle.TLabel", background=surface, foreground=fg, font=(heading_font, 11, "bold"))
    style.configure("Status.TLabel", background=raised, foreground=secondary, font=(ui_font, 9), padding=(8, 4))
    style.configure("TButton", background=raised, foreground=fg, bordercolor=border_strong, lightcolor=raised, darkcolor=border, borderwidth=1, relief="flat", padding=(12, 9), focusthickness=2, focuscolor=focus, font=(ui_font, 9))
    style.map("TButton", background=[("disabled", raised), ("pressed", selected_bg), ("active", surface)], foreground=[("disabled", palette["disabled"]), ("active", fg)], bordercolor=[("focus", focus)])
    style.configure("Primary.TButton", background=accent, foreground=on_accent, bordercolor=accent, lightcolor=accent, darkcolor=accent, borderwidth=1, relief="flat", padding=(13, 9), focusthickness=2, focuscolor=focus, font=(heading_font, 9, "bold"))
    style.map("Primary.TButton", background=[("disabled", raised), ("pressed", accent), ("active", palette.get("brand_hover", accent))], foreground=[("disabled", palette["disabled"]), ("!disabled", on_accent)])
    style.configure("Danger.TButton", background=surface, foreground=palette["error"], bordercolor=palette["error"], relief="flat", borderwidth=1, padding=(12, 9), focusthickness=2, focuscolor=focus)
    style.configure("Toolbar.TButton", background=raised, foreground=fg, bordercolor=border_strong, relief="flat", padding=(11, 8), focusthickness=2, focuscolor=focus)
    style.map("Toolbar.TButton", background=[("pressed", selected_bg), ("active", surface)], foreground=[("active", fg)])
    style.configure("TEntry", fieldbackground=surface, foreground=fg, insertcolor=focus, bordercolor=border_strong, padding=(9, 7))
    style.map("TEntry", fieldbackground=[("focus", surface)], bordercolor=[("focus", focus)])
    style.configure("TCombobox", fieldbackground=surface, background=raised, foreground=fg, bordercolor=border, arrowcolor=accent, bordercolor=border_strong, padding=(8, 6))
    style.map("TCombobox", fieldbackground=[("readonly", surface), ("focus", surface)], foreground=[("readonly", fg)], bordercolor=[("focus", focus)])
    style.configure("TNotebook", background=surface, borderwidth=0, tabmargins=(0, 3, 0, 0))
    style.configure("TNotebook.Tab", background=raised, foreground=secondary, padding=(12, 8), font=(heading_font, 9))
    style.map("TNotebook.Tab", background=[("selected", surface), ("active", selected_bg)], foreground=[("selected", accent), ("active", fg)])
    style.configure("Treeview", background=surface, fieldbackground=surface, foreground=fg, bordercolor=border, relief="flat", rowheight=34, font=(ui_font, 9))
    style.configure("Treeview.Heading", background=raised, foreground=secondary, bordercolor=border, relief="flat", padding=(9, 7), font=(heading_font, 8, "bold"))
    style.map("Treeview", background=[("selected", selected_bg)], foreground=[("selected", selected_fg)])
    style.map("Treeview.Heading", background=[("active", selected_bg)], foreground=[("active", fg)])
    style.configure("TLabelFrame", background=bg, foreground=fg, bordercolor=border, padding=(10, 8))
    style.configure("TLabelFrame.Label", background=bg, foreground=secondary, font=(heading_font, 9, "bold"))
    style.configure("TSeparator", background=border)
    style.configure("Horizontal.TProgressbar", background=accent, troughcolor=raised, bordercolor=border, thickness=6)
    style.configure("Vertical.TScrollbar", background=raised, troughcolor=bg, bordercolor=bg, arrowcolor=secondary)
    style.configure("Horizontal.TScrollbar", background=raised, troughcolor=bg, bordercolor=bg, arrowcolor=secondary)
    for widget_style in ("TCheckbutton", "TRadiobutton"):
        style.configure(widget_style, background=bg, foreground=fg, indicatorcolor=surface, padding=(5, 5), font=(ui_font, 9))
        style.map(widget_style, background=[("active", bg)], foreground=[("disabled", palette["disabled"]), ("active", fg)], indicatorcolor=[("selected", accent), ("active", raised)])
    _paint_native_widgets(root, palette)
    return palette


def fit_studio_window(
    window: tk.Misc,
    *,
    preferred_width: int,
    preferred_height: int,
    min_width: int = 640,
    min_height: int = 420,
    aspect_ratio: float | None = None,
) -> tuple[int, int]:
    """Fit a Reaper window to the current monitor without forcing clipped ratios."""
    from .studio_visual import studio_window_geometry

    try:
        screen_width = int(window.winfo_screenwidth())
        screen_height = int(window.winfo_screenheight())
        width, height, left, top = studio_window_geometry(
            screen_width,
            screen_height,
            preferred_width=preferred_width,
            preferred_height=preferred_height,
            aspect_ratio=aspect_ratio,
        )
        window.geometry(f"{width}x{height}+{left}+{top}")
        window.minsize(min(min_width, width), min(min_height, height))
        return width, height
    except (tk.TclError, TypeError, ValueError):
        return preferred_width, preferred_height


def studio_font(
    root: tk.Misc,
    role: str = "ui",
    size: int = 10,
    weight: str | None = None,
) -> tuple[str, int] | tuple[str, int, str]:
    """Resolve a cross-platform Reaper font tuple for a specific native surface."""
    from tkinter import font as tkfont

    if isinstance(size, bool) or not isinstance(size, int) or size < 1:
        raise ValueError("font size must be a positive integer")
    fonts = getattr(root, "_studio_fonts", {})
    fallback = tkfont.nametofont("TkDefaultFont", root=root).actual("family")
    family = fonts.get(role, fallback)
    if weight is None:
        return family, size
    return family, size, weight
