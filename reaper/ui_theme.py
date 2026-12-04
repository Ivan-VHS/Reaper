"""MORA semantic themes and persona accent adapters for Reaper Studio."""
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
        "bg": "#050505", "surface": "#101010", "elevated": "#181818",
        "fg": "#FFFFFF", "secondary": "#D8D8D8", "muted": "#A3A3A3",
        "heading": "#FFFFFF", "blue": "#FFD700", "blue_hover": "#FFE36E", "on_blue": "#070707",
        "red": "#FF7777", "red_hover": "#FF9A9A", "on_red": "#070707",
        "border": "#343434", "focus": "#FFD700",
        "selection": "#3B3000", "selection_fg": "#FFFFFF", "disabled": "#858585",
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
    """Add distinct status roles while preserving Reaper's blue/red interaction identity."""
    for theme_name, palette in PALETTES.items():
        dark = theme_name in {"dark", "night", "mora"}
        palette.update({
            "success": "#2EAD68" if dark else "#187A45",
            "warning": "#FFD700" if dark else "#8A5A00",
            "error": "#FF6B72" if dark else "#B5122D",
            "info": "#6CA8FF" if dark else "#0039A6",
        })
        if theme_name == "mora":
            palette.update({
                "success": "#6EDAA3", "warning": "#FFD700",
                "error": "#FF7777", "info": "#79B8FF",
                "brand": "#FFD700", "brand_hover": "#FFE36E",
                "on_brand": "#070707", "brand_secondary": "#79B8FF",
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


def _read_ui_settings(app_key: str) -> dict[str, object]:
    try:
        payload = json.loads(_settings_path(app_key).read_text(encoding="utf-8"))
        return payload if isinstance(payload, dict) else {}
    except (OSError, ValueError, TypeError):
        return {}


def _write_ui_settings(app_key: str, payload: dict[str, object]) -> None:
    path = _settings_path(app_key)
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(
            json.dumps(payload, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )
    except OSError:
        return


def _load_theme(app_key: str) -> str:
    payload = _read_ui_settings(app_key)
    theme = payload.get("theme")
    if app_key == "reaper-studio":
        # Migrate the previous dark-shell identifiers to the canonical MORA
        # Light / MORA Dark pair without deleting the existing settings file.
        if theme in {"dark", "night"}:
            return "mora"
        if theme in {"dawn", "sunset"}:
            return "light"
    return theme if isinstance(theme, str) and theme in PALETTES else "mora"


def _save_theme(app_key: str, theme: str) -> None:
    payload = _read_ui_settings(app_key)
    payload.update({"version": 1, "theme": theme})
    _write_ui_settings(app_key, payload)


def _load_persona(app_key: str) -> str:
    from_environment = os.environ.get("MORA_UI_ACCENT", "").strip().casefold()
    if from_environment in MORA_PERSONA_PALETTES:
        return from_environment
    configured = _read_ui_settings(app_key).get("persona")
    if isinstance(configured, str) and configured.casefold() in MORA_PERSONA_PALETTES:
        return configured.casefold()
    return "harper"


def _save_persona(app_key: str, persona: str) -> None:
    payload = _read_ui_settings(app_key)
    payload.update({"version": 1, "persona": persona})
    _write_ui_settings(app_key, payload)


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
    inherited_theme = {"light": "light", "dark": "mora"}.get(mora_theme)
    selected = theme if theme in PALETTES else (
        inherited_theme or getattr(root, "_dak_theme", None) or _load_theme(app_key)
    )
    palette = dict(PALETTES[selected])
    persona_name = getattr(root, "_mora_persona_name", None) or _load_persona(app_key)
    root._mora_persona_name = persona_name  # type: ignore[attr-defined]
    persona = persona_palette_for(persona_name)
    persona_accent = persona["accent_light"] if selected == "light" else persona["accent"]
    palette.update({
        "persona_accent": persona_accent,
        "persona_deep": persona["deep"],
        "persona_secondary": persona["secondary"],
        "persona_highlight": persona["highlight"],
    })
    root._dak_theme = selected  # type: ignore[attr-defined]
    root._dak_palette = dict(palette)  # type: ignore[attr-defined]
    try:
        root.configure(background=palette["bg"])
        root.option_add("*Font", ("Segoe UI", 20))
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
    style.configure(".", font=("Segoe UI", 20), background=palette["bg"], foreground=palette["fg"])
    style.configure("TFrame", background=palette["bg"])
    style.configure("Pane.TFrame", background=palette["surface"])
    style.configure("TLabel", background=palette["bg"], foreground=palette["fg"])
    style.configure("Title.TLabel", background=palette["bg"], foreground=palette.get("persona_accent", palette["heading"]), font=("Segoe UI", 36, "bold"))
    style.configure("Section.TLabel", background=palette["bg"], foreground=palette.get("persona_accent", palette["heading"]), font=("Segoe UI", 22, "bold"), padding=(4, 5))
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
    style.configure("Treeview.Heading", background=palette["elevated"], foreground=palette.get("persona_accent", palette["fg"]), font=("Segoe UI", 20, "bold"), padding=(9, 9))
    style.map("Treeview", background=[("selected", palette["selection"])], foreground=[("selected", palette["selection_fg"])])
    style.configure("TLabelFrame", background=palette["bg"], foreground=palette["fg"], bordercolor=palette["border"])
    style.configure("TLabelFrame.Label", background=palette["bg"], foreground=palette["heading"], font=("Segoe UI", 10, "bold"))
    style.configure("TSeparator", background=palette["border"])
    style.configure("Horizontal.TProgressbar", background=palette["brand"], troughcolor=palette["elevated"])
    _paint_native_widgets(root, palette)
    root._anatidae_native_backdrop = apply_native_backdrop(root)  # type: ignore[attr-defined]
    _save_theme(app_key, selected)
    return selected


def toggle_theme(root: tk.Misc, app_key: str) -> str:
    current = getattr(root, "_dak_theme", _load_theme(app_key))
    next_mode = "light" if current in {"dark", "night", "mora"} else "mora"
    return apply_theme(root, app_key, next_mode)


def apply_ui_theme(root: tk.Misc, mode: str = "system") -> dict[str, str]:
    """Legacy API retained for callers that explicitly choose a theme mode."""
    colors = palette_for(mode)
    # The system-dark branch maps to the canonical graphite MORA Dark identity.
    selected = "mora" if colors["mode"] == "dark" else "light"
    apply_theme(root, "reaper-studio", selected)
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


MORA_SYNTAX_PALETTES: dict[str, dict[str, str]] = {
    "dark": {
        "declaration":"#79B8FF", "control":"#FF8A80", "import":"#E8C477",
        "reserved":"#B88B78", "type":"#8ED7E8", "function":"#E6AE78",
        "builtin":"#FFD36E", "string":"#A9C981", "escape":"#D9A5ED",
        "number":"#F4BD73", "constant":"#84DCC6", "operator":"#E18A9A",
        "pipeline":"#73BCE0", "punctuation":"#B5BEC7", "comment":"#A4ADB5",
        "identifier":"#F2F2F2", "property":"#B5D0BC", "parameter":"#D9C29B",
        "invalid":"#FF7777",
    },
    "light": {
        "declaration":"#155D9B", "control":"#9A3449", "import":"#795A17",
        "reserved":"#76564B", "type":"#126477", "function":"#894A1B",
        "builtin":"#75520C", "string":"#496C2B", "escape":"#744F8C",
        "number":"#875015", "constant":"#17695B", "operator":"#923B58",
        "pipeline":"#1D5D89", "punctuation":"#52606A", "comment":"#596A73",
        "identifier":"#17212B", "property":"#385D50", "parameter":"#684C39",
        "invalid":"#B42332",
    },
    "high_contrast": {
        "declaration":"#75D2FF", "control":"#FF9999", "import":"#FFE28A",
        "reserved":"#FFC29A", "type":"#A8F0FF", "function":"#FFD6A5",
        "builtin":"#FFEBAA", "string":"#D3F18B", "escape":"#F1B5FF",
        "number":"#FFD27A", "constant":"#91FFC0", "operator":"#FFB3B3",
        "pipeline":"#8BD9FF", "punctuation":"#E0E0E0", "comment":"#C5C5C5",
        "identifier":"#FFFFFF", "property":"#B9F0D5", "parameter":"#FFE0B8",
        "invalid":"#FFFFFF",
    },
}


MORA_PERSONA_PALETTES: dict[str, dict[str, str]] = {
    "cable": {"accent":"#E4AF65", "accent_light":"#7A4A18", "deep":"#28343F", "secondary":"#718052", "highlight":"#CB714F"},
    "harper": {"accent":"#66B9EC", "accent_light":"#1D5D86", "deep":"#142B40", "secondary":"#A5D9F1", "highlight":"#C7AA7D"},
    "ging": {"accent":"#A5B27D", "accent_light":"#465D37", "deep":"#2F4A3D", "secondary":"#A89A73", "highlight":"#82AFC4"},
    "shanks": {"accent":"#CB645A", "accent_light":"#94343D", "deep":"#4C202B", "secondary":"#F0E8DC", "highlight":"#D2AD6F"},
    "mora": {"accent":"#A78BFA", "accent_light":"#5842A1", "deep":"#181818", "secondary":"#55C9B5", "highlight":"#FFD700"},
}


def persona_palette_for(name: str | None = None) -> dict[str, str]:
    """Resolve one optional MORA accent family; status semantics stay independent."""
    selected = str(name or os.environ.get("MORA_UI_ACCENT", "harper")).casefold()
    return dict(MORA_PERSONA_PALETTES.get(selected, MORA_PERSONA_PALETTES["harper"]))



def set_persona_accent(root: tk.Misc, app_key: str, name: str) -> str:
    """Persist and apply one MORA accent family without changing theme mode."""
    selected = str(name or "").strip().casefold()
    if selected not in MORA_PERSONA_PALETTES:
        raise ValueError(f"unknown MORA accent: {name!r}")
    root._mora_persona_name = selected  # type: ignore[attr-defined]
    _save_persona(app_key, selected)
    current_theme = getattr(root, "_dak_theme", _load_theme(app_key))
    apply_theme(root, app_key, current_theme)
    return selected

def syntax_palette_for(mode: str = "dark") -> dict[str, str]:
    """Return the MORA semantic syntax spectrum without changing theme settings."""
    selected = str(mode or "dark").casefold()
    if selected in {"light", "dawn", "sunset"}:
        key = "light"
    elif selected in {"high-contrast", "high_contrast", "contrast"}:
        key = "high_contrast"
    else:
        key = "dark"
    return dict(MORA_SYNTAX_PALETTES[key])
