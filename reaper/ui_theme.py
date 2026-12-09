"""Dak white-blue-red theme primitives for Reaper Studio."""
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
        "glass": "#111315", "glass_elevated": "#1A1C20",
        "glass_border": "#34373D", "gold_glint": "#FFD700",
        "progress_track": "#292B2F", "progress_fill": "#FFD700",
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



# Natural 3x3 triads. The second color is composited at 10% for native glass
# surfaces; CTA remains a dedicated 10% accent, never a general body color.
NATURAL_TRIADS: dict[str, tuple[str, str, str]] = {
    "triad-1-volcanic-amber": ("#0A0B0E", "#F4F5F7", "#FFB800"),
    "triad-2-fjord-copper": ("#0D1B2A", "#E0E6ED", "#FF6B35"),
    "triad-3-pine-saffron": ("#11221B", "#F7F5EE", "#F2A900"),
    "triad-4-alpine-cobalt": ("#F8FAFC", "#0F172A", "#0066FF"),
    "triad-5-dune-terracotta": ("#FAF6F0", "#231F20", "#D94E34"),
    "triad-6-eucalyptus-coral": ("#EEF4F2", "#16262E", "#FF4F5E"),
    "triad-7-ocean-bioluminescence": ("#06121E", "#E6F4F1", "#00E5A8"),
    "triad-8-fig-nectar": ("#1B1026", "#F9F6F2", "#F5B700"),
    "triad-9-basalt-moss": ("#0C0F0D", "#F2F4F3", "#A3E635"),
}


def _hex_mix(first: str, second: str, amount: float) -> str:
    left = tuple(int(first[index:index + 2], 16) for index in (1, 3, 5))
    right = tuple(int(second[index:index + 2], 16) for index in (1, 3, 5))
    channels = tuple(round(a + (b - a) * amount) for a, b in zip(left, right))
    return "#" + "".join(f"{channel:02X}" for channel in channels)


def _relative_luminance(value: str) -> float:
    raw = value.lstrip("#")
    if len(raw) != 6:
        raise ValueError(f"Expected #RRGGBB color, got {value!r}")
    channels = [int(raw[index:index + 2], 16) / 255 for index in (0, 2, 4)]
    linear = [
        channel / 12.92 if channel <= 0.04045
        else ((channel + 0.055) / 1.055) ** 2.4
        for channel in channels
    ]
    return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]


def _contrast_ink(background: str) -> str:
    return (
        "#000000"
        if contrast_ratio("#000000", background) >= contrast_ratio("#FFFFFF", background)
        else "#FFFFFF"
    )


def _make_triad_palette(dominant: str, structure: str, cta: str) -> dict[str, str]:
    dark = _relative_luminance(dominant) < 0.18
    surface = _hex_mix(dominant, structure, 0.10)
    elevated = _hex_mix(dominant, structure, 0.16)
    fg = _contrast_ink(dominant)
    surface_fg = _contrast_ink(surface)
    danger = "#FF7B7B" if dark else "#A52A2A"
    focus = cta if contrast_ratio(cta, dominant) >= 3.0 else _hex_mix(cta, "#000000", 0.20)
    return {
        "bg": dominant, "surface": surface, "elevated": elevated,
        "fg": fg, "secondary": _hex_mix(fg, dominant, 0.12),
        "muted": _hex_mix(fg, dominant, 0.30), "heading": fg,
        "blue": cta, "blue_hover": _hex_mix(cta, "#FFFFFF" if dark else "#000000", 0.08),
        "on_blue": _contrast_ink(cta), "red": danger,
        "red_hover": _hex_mix(danger, "#FFFFFF" if dark else "#000000", 0.08),
        "on_red": _contrast_ink(danger), "border": _hex_mix(dominant, structure, 0.16),
        "focus": focus, "selection": _hex_mix(dominant, cta, 0.25),
        "selection_fg": _contrast_ink(_hex_mix(dominant, cta, 0.25)),
        "disabled": _hex_mix(fg, dominant, 0.30),
        "success": "#6EDAA3" if dark else "#176B43",
        "warning": "#FFD166" if dark else "#835500",
        "error": danger, "info": "#79B8FF" if dark else "#1658A5",
        "brand": cta, "brand_hover": _hex_mix(cta, "#FFFFFF" if dark else "#000000", 0.08),
        "on_brand": _contrast_ink(cta),
        "brand_secondary": "#79B8FF" if dark else "#1658A5",
        "on_brand_secondary": _contrast_ink("#79B8FF" if dark else "#1658A5"),
        "page": dominant, "surface_alt": elevated, "text": fg,
        "accent": cta, "accent_hover": _hex_mix(cta, "#FFFFFF" if dark else "#000000", 0.08),
        "danger": danger, "editor": surface, "editor_text": surface_fg,
        "log": surface, "log_text": surface_fg, "glass": surface,
        "glass_elevated": elevated, "glass_border": _hex_mix(dominant, structure, 0.16),
        "gold_glint": cta, "progress_track": elevated, "progress_fill": cta,
        "dominant": dominant, "structure": structure, "cta": cta,
    }


PALETTES.update({
    name: _make_triad_palette(*colors)
    for name, colors in NATURAL_TRIADS.items()
})


def _install_semantic_status_tokens() -> None:
    """Add distinct status roles while preserving Reaper's blue/red interaction identity."""
    for theme_name, palette in PALETTES.items():
        dark = _relative_luminance(palette["bg"]) < 0.18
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


def _load_theme(app_key: str) -> str:
    try:
        payload = json.loads(_settings_path(app_key).read_text(encoding="utf-8"))
        theme = payload.get("theme") if isinstance(payload, dict) else None
        return theme if theme in PALETTES else "triad-1-volcanic-amber"
    except (OSError, ValueError, TypeError):
        return "triad-1-volcanic-amber"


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
        raise ValueError("Unknown theme. Choose system, a legacy theme, or triad-1 through triad-9.")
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
        root.option_add("*Font", ("Segoe UI", 50))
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
    style.configure(".", font=("Segoe UI", 50), background=palette["bg"], foreground=palette["fg"])
    style.configure("TFrame", background=palette["bg"])
    style.configure("Pane.TFrame", background=palette["surface"])
    style.configure("TLabel", background=palette["bg"], foreground=palette["fg"])
    style.configure("Title.TLabel", background=palette["bg"], foreground=palette["heading"], font=("Segoe UI", 90, "bold"))
    style.configure("Section.TLabel", background=palette["bg"], foreground=palette["heading"], font=("Segoe UI", 55, "bold"), padding=(4, 5))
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
    style.configure("Treeview.Heading", background=palette["elevated"], foreground=palette["fg"], font=("Segoe UI", 50, "bold"), padding=(9, 9))
    style.map("Treeview", background=[("selected", palette["selection"])], foreground=[("selected", palette["selection_fg"])])
    style.configure("TLabelFrame", background=palette["bg"], foreground=palette["fg"], bordercolor=palette["border"])
    style.configure("TLabelFrame.Label", background=palette["bg"], foreground=palette["heading"], font=("Segoe UI", 25, "bold"))
    style.configure("TSeparator", background=palette["border"])
    style.configure("Horizontal.TProgressbar", background=palette["brand"], troughcolor=palette["elevated"])
    _paint_native_widgets(root, palette)
    root._anatidae_native_backdrop = apply_native_backdrop(root)  # type: ignore[attr-defined]
    _save_theme(app_key, selected)
    return selected


def toggle_theme(root: tk.Misc, app_key: str) -> str:
    current = getattr(root, "_dak_theme", _load_theme(app_key))
    order = tuple(NATURAL_TRIADS)
    if current not in order:
        current = order[0]
    next_mode = order[(order.index(current) + 1) % len(order)]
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
