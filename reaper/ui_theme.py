"""MORA Light/Dark theme primitives for Reaper Studio."""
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
      "bg": "#EDE7DC",
      "surface": "#F8F4EC",
      "elevated": "#FFFDF8",
      "fg": "#272018",
      "secondary": "#51463B",
      "muted": "#706255",
      "heading": "#272018",
      "blue": "#835719",
      "blue_hover": "#A6752C",
      "on_blue": "#FFFFFF",
      "red": "#AA4541",
      "red_hover": "#8E3532",
      "on_red": "#FFFFFF",
      "border": "#D5C7B4",
      "focus": "#3E756B",
      "selection": "#EBDCC5",
      "selection_fg": "#272018",
      "disabled": "#8C8175"
    },
    "dark": {
      "bg": "#0B0C0E",
      "surface": "#181B20",
      "elevated": "#252A32",
      "fg": "#F5F1E8",
      "secondary": "#D7D0C5",
      "muted": "#B4AA9B",
      "heading": "#F5F1E8",
      "blue": "#D7A34A",
      "blue_hover": "#F0C26B",
      "on_blue": "#1A1308",
      "red": "#E17470",
      "red_hover": "#F28E88",
      "on_red": "#270D0A",
      "border": "#45454A",
      "focus": "#86B7AA",
      "selection": "#3D2C17",
      "selection_fg": "#F5F1E8",
      "disabled": "#9D968C"
    },

}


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
    """Install the warm industrial-glass roles without collapsing status meaning."""
    light_tokens = {
        "bg": "#F1EAE0", "surface": "#FBF7F0", "elevated": "#E8DED0",
        "fg": "#201913", "secondary": "#4B3B2D", "muted": "#625140",
        "heading": "#201913", "blue": "#80502C", "blue_hover": "#704323",
        "on_blue": "#FFFFFF", "red": "#9F3F34", "red_hover": "#87332A",
        "on_red": "#FFFFFF", "border": "#CCBDAA", "focus": "#70471F",
        "selection": "#E8D5B8", "selection_fg": "#201913", "disabled": "#655645",
        "glass": "#FBF7F0", "glass_elevated": "#E8DED0", "glass_border": "#CCBDAA",
        "gold_glint": "#81521D", "progress_track": "#DED3C4", "progress_fill": "#A87538",
        "success": "#376A48", "warning": "#795523", "error": "#923D34", "info": "#305D72",
        "brand": "#80502C", "brand_hover": "#704323", "on_brand": "#FFFFFF",
        "brand_secondary": "#62502F", "on_brand_secondary": "#FFFFFF",
    }
    dark_tokens = {
        "bg": "#0C0B09", "surface": "#181511", "elevated": "#25201A",
        "fg": "#F3EDE4", "secondary": "#D8C9B6", "muted": "#B3A18D",
        "heading": "#F3EDE4", "blue": "#E8BE76", "blue_hover": "#F1D39A",
        "on_blue": "#21180F", "red": "#E8897D", "red_hover": "#F1A197",
        "on_red": "#210F0D", "border": "#5A4937", "focus": "#E8BE76",
        "selection": "#403326", "selection_fg": "#F3EDE4", "disabled": "#8D7B69",
        "glass": "#181511", "glass_elevated": "#25201A", "glass_border": "#5A4937",
        "gold_glint": "#E8BE76", "progress_track": "#3C332A", "progress_fill": "#E8BE76",
        "success": "#8FC6A0", "warning": "#E8BE76", "error": "#E8897D", "info": "#86B9D5",
        "brand": "#E8BE76", "brand_hover": "#F1D39A", "on_brand": "#21180F",
        "brand_secondary": "#B08A55", "on_brand_secondary": "#160F08",
    }
    for theme_name, palette in PALETTES.items():
        palette.update(light_tokens if theme_name in {"light", "dawn", "sunset"} else dark_tokens)

        palette.update({
            "brand": palette["blue"],
            "brand_hover": palette["blue_hover"],
            "on_brand": palette["on_blue"],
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

def _install_material_tokens() -> None:
    """Add explicit opaque metal, glass and inset-editor materials to every theme."""
    for theme_name, palette in PALETTES.items():
        light = theme_name in {"light", "dawn", "sunset"}
        if light:
            palette.update({
                "metal_shadow": "#A8A59B",
                "metal_edge": "#AAA99F",
                "metal_top": "#F2F0E8",
                "metal_bottom": "#C9C8C0",
                "metal_highlight": "#FFFFFF",
                "metal_lowlight": "#9C9A91",
                "metal_lamp": "#777E82",
                "glass": "#E3EBEE",
                "glass_top": "#F8FCFD",
                "glass_bottom": "#CBD9DE",
                "glass_border": "#9BAEB5",
                "glass_glint": "#FFFFFF",
                "editor_bg": "#F4F4F0",
                "editor_rim": "#B8B9B2",
                "editor_gutter": "#E4E4DE",
                "signal_top": "#FFF5C8",
                "signal_bottom": "#E4B52F",
                "signal_ink": "#17150E",
                "danger_top": "#F3C6C0",
                "danger_bottom": "#BC4E45",
            })
        else:
            palette.update({
                "metal_shadow": "#030405",
                "metal_edge": "#58636B",
                "metal_top": "#3B444B",
                "metal_bottom": "#1A2025",
                "metal_highlight": "#82909A",
                "metal_lowlight": "#090D10",
                "metal_lamp": "#8EA2AC",
                "glass": "#26343D",
                "glass_top": "#40545F",
                "glass_bottom": "#1A2932",
                "glass_border": "#657985",
                "glass_glint": "#9FC5D2",
                "editor_bg": "#101519",
                "editor_rim": "#34414A",
                "editor_gutter": "#1B242A",
                "signal_top": "#FFF1B5",
                "signal_bottom": "#DDAF28",
                "signal_ink": "#17140A",
                "danger_top": "#F0A39A",
                "danger_bottom": "#B9433B",
            })


_install_material_tokens()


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


def canonical_theme_mode(theme: str | None, *, system_dark: bool | None = None) -> str:
    """Normalize historic palette labels to the only two user-facing MORA modes."""
    mode = str(theme or "").strip().casefold()
    if mode in {"light", "dawn", "sunset"}:
        return "light"
    if mode in {"dark", "mora", "night"}:
        return "dark"
    if mode == "system":
        return "dark" if (_system_dark() if system_dark is None else system_dark) else "light"
    raise ValueError("Theme must be MORA Light or MORA Dark")


def _load_theme(app_key: str) -> str:
    try:
        payload = json.loads(_settings_path(app_key).read_text(encoding="utf-8"))
        theme = payload.get("theme") if isinstance(payload, dict) else None
        return theme if theme in PALETTES else "light"
    except (OSError, ValueError, TypeError):
        return "light"


def _write_ui_settings(app_key: str, payload: dict[str, object]) -> None:
    path = _settings_path(app_key)
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(
            json.dumps({"version": 2, "theme": canonical_theme_mode(theme)}, ensure_ascii=False, indent=2) + "\n",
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


def resolve_theme(
    explicit_theme: str | None = None,
    current_theme: str | None = None,
    inherited_theme: str | None = None,
    saved_theme: str | None = None,
) -> str:
    """Resolve session choice, current mode, MORA hand-off, saved mode, then Dark."""
    for candidate in (explicit_theme, current_theme, inherited_theme, saved_theme, "dark"):
        if candidate:
            try:
                return canonical_theme_mode(candidate)
            except ValueError:
                continue
    return "dark"


def palette_for(mode: str = "system", *, system_dark: bool | None = None) -> dict[str, str]:
    """Return semantic tokens for MORA Light or Dark; normalize legacy labels."""
    requested = str(mode or "system").casefold()
    override = os.environ.get("MORA_THEME_MODE", "").casefold()
    if requested == "system" and override in {"light", "dark"}:
        requested = override
    if requested == "system":
        requested = "dark" if (_system_dark() if system_dark is None else system_dark) else "light"
    if requested not in PALETTES:
        raise ValueError("Unknown theme. Choose system, a legacy theme, or triad-1 through triad-9.")
    result = dict(PALETTES[requested])
    issues = palette_contrast_issues(result)
    if issues:
        raise ValueError("MORA theme fails WCAG AA contrast: " + "; ".join(issues))
    result.update({
        "mode": canonical, "page": result["bg"], "surface_alt": result["elevated"],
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
    style.configure(".", font=("Segoe UI", 10), background=palette["bg"], foreground=palette["fg"])
    style.configure("TFrame", background=palette["bg"])
    style.configure("Pane.TFrame", background=palette["surface"], borderwidth=1, bordercolor=palette["border"], lightcolor=edge_light, darkcolor=edge_shadow, relief="raised")
    style.configure("Workbench.TFrame", background=palette.get("surface_low", palette["surface"]), borderwidth=2, bordercolor=palette["border"], lightcolor=edge_light, darkcolor=edge_shadow, relief="sunken")
    style.configure("Inset.TFrame", background=palette["surface"], borderwidth=1, bordercolor=palette["border"], lightcolor=edge_shadow, darkcolor=edge_light, relief="sunken")
    style.configure("Toolbar.TFrame", background=palette["elevated"], borderwidth=1, relief="raised")
    style.configure("Status.TFrame", background=palette["elevated"], borderwidth=1, relief="sunken")
    style.configure("Glass.TFrame", background=glass, borderwidth=1, bordercolor=glass_edge, lightcolor=palette.get("gold_glint", edge_light), darkcolor=edge_shadow, relief="raised")
    style.configure("TLabel", background=palette["bg"], foreground=palette["fg"], font=("Segoe UI", 10))
    style.configure("Title.TLabel", background=palette["bg"], foreground=palette["heading"], font=("Segoe UI", 18, "bold"))
    style.configure("Section.TLabel", background=palette["bg"], foreground=palette["heading"], font=("Segoe UI", 11, "bold"), padding=(4, 5))
    style.configure("PaneTitle.TLabel", background=palette["elevated"], foreground=palette["secondary"], font=("Segoe UI", 9, "bold"), padding=(8, 6))
    style.configure("Muted.TLabel", background=palette["bg"], foreground=palette["muted"], font=("Segoe UI", 9))
    style.configure("Status.TLabel", background=palette.get("editor_bg", palette["surface"]), foreground=palette["secondary"], font=("Cascadia Mono", 9))
    style.configure("Instrument.TLabel", background=palette.get("editor_bg", palette["surface"]), foreground=palette["brand"], font=("Cascadia Mono", 9, "bold"))

    style.configure(
        "TButton", background=palette["surface"], foreground=palette["fg"],
        bordercolor=palette["border"], lightcolor=palette["surface"], darkcolor=palette["border"],
        borderwidth=1, relief="flat", focusthickness=2, focuscolor=palette["focus"],
        padding=(10, 6),
    )
    style.map(
        "TButton",
        background=[("disabled", palette["elevated"]), ("pressed", palette["selection"]), ("active", palette["surface_high"] if "surface_high" in palette else palette["elevated"])],
        foreground=[("disabled", palette["disabled"]), ("pressed", palette["selection_fg"]), ("active", palette["fg"])],
        relief=[("pressed", "sunken"), ("!pressed", "raised")],
    )
    style.configure(
        "Primary.TButton", background=palette["brand"], foreground=palette["on_brand"],
        bordercolor=palette["brand"], lightcolor=palette["brand"], darkcolor=palette["brand"],
        padding=(12, 7),
    )
    style.map(
        "Primary.TButton",
        background=[("disabled", palette["elevated"]), ("pressed", palette["brand"]), ("active", palette["brand_hover"])],
        foreground=[("disabled", palette["disabled"]), ("!disabled", palette["on_brand"])],
        relief=[("pressed", "sunken"), ("!pressed", "raised")],
    )
    style.configure(
        "Danger.TButton", background=palette["surface"], foreground=palette["fg"],
        bordercolor=palette["red"], lightcolor=palette["surface"], darkcolor=palette["red"],
        padding=(10, 6),
    )
    style.map(
        "Danger.TButton",
        background=[("disabled", palette["elevated"]), ("pressed", palette["selection"]), ("active", palette["surface"])],
        foreground=[("disabled", palette["disabled"]), ("!disabled", palette["fg"])],
        relief=[("pressed", "sunken"), ("!pressed", "raised")],
    )
    style.configure("TEntry", fieldbackground=palette["surface"], foreground=palette["fg"], bordercolor=palette["border"], padding=(8, 6))
    style.map("TEntry", fieldbackground=[("focus", palette["surface"])], bordercolor=[("focus", palette["focus"])])
    style.configure("TNotebook", background=palette["bg"], borderwidth=0, tabmargins=(0, 3, 0, 0))
    style.configure("TNotebook.Tab", background=palette["elevated"], foreground=palette["secondary"], padding=(12, 8))
    style.map(
        "TNotebook.Tab",
        background=[("selected", palette["surface"]), ("active", palette["selection"])],
        foreground=[("selected", palette["fg"]), ("active", palette["fg"])],
    )
    style.configure(
        "Treeview", background=palette["surface"], fieldbackground=palette["surface"],
        foreground=palette["fg"], rowheight=34, bordercolor=palette["border"], relief="flat",
    )
    style.configure(
        "Project.Treeview",
        background=glass, fieldbackground=glass, foreground=palette["fg"],
        rowheight=32, borderwidth=0, relief="flat", font=("Segoe UI", 9),
    )
    style.map(
        "Project.Treeview",
        background=[("selected", palette["selection"])],
        foreground=[("selected", palette["selection_fg"])],
    )
    style.configure("Treeview.Heading", background=palette["elevated"], foreground=palette["fg"], borderwidth=1, bordercolor=palette["border"], lightcolor=edge_light, darkcolor=edge_shadow, relief="raised", font=("Segoe UI", 9, "bold"), padding=(8, 7))
    style.map("Treeview", background=[("selected", palette["selection"])], foreground=[("selected", palette["selection_fg"])])
    style.configure("TLabelframe", background=palette["surface"], foreground=palette["fg"], bordercolor=palette["border"], lightcolor=edge_light, darkcolor=edge_shadow, borderwidth=1, relief="raised", padding=8)
    style.configure("TLabelframe.Label", background=palette["surface"], foreground=palette["heading"], font=("Segoe UI", 9, "bold"))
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
    root._anatidae_native_titlebar = apply_native_titlebar(
        root, dark=selected not in {"light", "dawn", "sunset"}
    )  # type: ignore[attr-defined]
    root._anatidae_native_backdrop = apply_native_backdrop(root)  # type: ignore[attr-defined]
    _save_theme(app_key, selected)
    return selected


def next_theme_mode(current: str) -> str:
    """Toggle exclusively between MORA Light and MORA Dark."""
    return "light" if canonical_theme_mode(current) == "dark" else "dark"


def toggle_theme(root: tk.Misc, app_key: str) -> str:
    current = getattr(root, "_dak_theme", _load_theme(app_key))
    order = ("night", "dawn", "sunset", "mora")
    if current in {"light", "dark"}:
        current = "night" if current == "dark" else "dawn"
    next_mode = order[(order.index(current) + 1) % len(order)] if current in order else order[0]
    return apply_theme(root, app_key, next_mode)


def apply_ui_theme(root: tk.Misc, mode: str = "system") -> dict[str, str]:
    """Apply inherited MORA Light/Dark unless the session explicitly selects a mode."""
    inherited = os.environ.get("MORA_THEME_MODE", "").strip().casefold()
    if mode == "system" and inherited in {"light", "dark"}:
        mode = inherited
    colors = palette_for(mode)
    # The system-dark branch maps to the canonical graphite MORA Dark identity.
    selected = "mora" if colors["mode"] == "dark" else "light"
    apply_theme(root, "reaper-studio", selected)
    return colors


def native_backdrop_policy(platform_name: str | None = None) -> str:
    """Choose Windows 11 Mica when available; keep a solid cross-platform fallback."""
    return "mica" if (platform_name or sys.platform) == "win32" else "opaque"


def apply_native_titlebar(root: tk.Misc, *, dark: bool) -> bool:
    """Request a dark/light Windows title bar independently of Tk widget colors."""
    if sys.platform != "win32":
        return False
    try:
        root.update_idletasks()
        dwmapi = ctypes.WinDLL("dwmapi", use_last_error=True)
        set_attribute = dwmapi.DwmSetWindowAttribute
        set_attribute.argtypes = (
            ctypes.c_void_p, ctypes.c_uint, ctypes.c_void_p, ctypes.c_uint,
        )
        set_attribute.restype = ctypes.c_long
        value = ctypes.c_int(1 if dark else 0)
        handle = ctypes.c_void_p(root.winfo_id())
        # Attribute 20 is the current SDK name; 19 supports older Windows builds.
        for attribute in (20, 19):
            result = set_attribute(
                handle, attribute, ctypes.byref(value), ctypes.sizeof(value)
            )
            if result == 0:
                return True
        return False
    except (AttributeError, OSError, tk.TclError, TypeError, ValueError):
        return False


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
