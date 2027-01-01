import json

from reaper.ui_theme import (
    PALETTES, apply_native_backdrop, native_backdrop_policy, canonical_theme_mode,
    palette_contrast_issues, palette_for, resolve_theme, next_theme_mode,
)


def test_light_and_dark_palettes_are_distinct_and_complete():
    light = palette_for("light")
    dark = palette_for("dark")
    assert light["page"] != dark["page"]
    assert light["accent"] and dark["accent"]
    assert light["editor_text"] and dark["editor_text"]


def test_reaper_2027_palette_matches_the_reaper_product_identity():
    theme = palette_for("reaper2027")
    assert theme["mode"] == "reaper2027"
    assert theme["page"] == "#0A0A0A"
    assert theme["surface"] == "#141414"
    assert theme["accent"] == "#FFE600"
    assert theme["on_brand"] == "#0A0A0A"
    assert palette_contrast_issues(PALETTES["reaper2027"]) == []


def test_reaper_studio_uses_the_new_brand_theme_for_a_fresh_profile(monkeypatch, tmp_path):
    from reaper.ui_theme import _load_theme

    monkeypatch.setattr(
        "reaper.ui_theme._settings_path",
        lambda _app_key: tmp_path / "missing-settings.json",
    )
    assert _load_theme("reaper-studio") == "reaper2027"


def test_system_mode_can_be_resolved_deterministically():
    assert palette_for("system", system_dark=True)["mode"] == "dark"
    assert palette_for("system", system_dark=False)["mode"] == "light"


def test_unknown_theme_is_rejected():
    try:
        palette_for("neon")
    except ValueError as error:
        assert "MORA Light or MORA Dark" in str(error)
    else:
        raise AssertionError("unknown themes must be rejected")


def test_every_palette_meets_stage_0_1_text_contrast():
    required_status_tokens = {"success", "warning", "error", "info"}
    for name, palette in PALETTES.items():
        assert required_status_tokens.issubset(palette), name
        assert palette_contrast_issues(palette) == [], name




def test_mora_glass_material_tokens_are_stable():
    palette = PALETTES["mora"]
    assert palette["glass"] == "#111315"
    assert palette["glass_elevated"] == "#1A1C20"
    assert palette["glass_border"] == "#34373D"
    assert palette["gold_glint"] == "#FFD700"
    assert palette["progress_track"] == "#292B2F"
    assert palette["progress_fill"] == "#FFE600"
    assert palette["surface_low"] == "#0D0E0F"
    assert palette["surface_high"] == "#262626"
    assert palette["edge_light"] == "#34373D"
    assert palette["edge_shadow"] == "#080808"

def test_native_backdrop_uses_windows_mica_with_portable_fallback():
    assert native_backdrop_policy("win32") == "mica"
    assert native_backdrop_policy("linux") == "opaque"
    assert native_backdrop_policy("darwin") == "opaque"
    if __import__("sys").platform != "win32":
        assert apply_native_backdrop(object()) is False




def test_mora_startup_mode_is_inherited_without_overriding_explicit_session_choice():
    from reaper.ui_theme import resolve_theme, canonical_theme_mode
    assert resolve_theme(inherited_theme="light", saved_theme="dark") == "light"
    assert resolve_theme(inherited_theme="dark", saved_theme="dawn") == "dark"
    assert resolve_theme(explicit_theme="mora", inherited_theme="light") == "dark"
    assert canonical_theme_mode("sunset") == "light"
    assert canonical_theme_mode("night") == "dark"


def test_mora_toggle_stays_within_two_appearance_modes():
    from reaper.ui_theme import next_theme_mode
    assert next_theme_mode("light") == "dark"
    assert next_theme_mode("dark") == "light"
    assert next_theme_mode("mora") == "light"
    assert next_theme_mode("dawn") == "dark"
