import json

from reaper.ui_theme import (
    NATURAL_TRIADS, PALETTES, apply_native_backdrop, native_backdrop_policy,
    palette_contrast_issues, palette_for,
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
    assert palette["glass"] == "#26343D"
    assert palette["glass_top"] == "#40545F"
    assert palette["glass_bottom"] == "#1A2932"
    assert palette["glass_border"] == "#657985"
    assert palette["glass_glint"] == "#9FC5D2"
    assert palette["metal_top"] == "#3B444B"
    assert palette["metal_bottom"] == "#1A2025"
    assert palette["metal_highlight"] == "#82909A"
    assert palette["editor_bg"] == "#101519"
    assert palette["editor_gutter"] == "#1B242A"
    assert palette["signal_top"] == "#FFF1B5"
    assert palette["signal_bottom"] == "#DDAF28"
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



def test_all_theme_profiles_have_complete_tactile_material_tokens():
    required = {
        "metal_shadow", "metal_edge", "metal_top", "metal_bottom",
        "metal_highlight", "metal_lowlight", "glass", "glass_top",
        "glass_bottom", "glass_border", "glass_glint", "editor_bg",
        "editor_rim", "editor_gutter", "signal_top", "signal_bottom",
    }
    for name, palette in PALETTES.items():
        assert required.issubset(palette), name
