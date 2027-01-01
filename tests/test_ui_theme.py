import json

from reaper.ui_theme import (
    PALETTES, apply_native_backdrop, native_backdrop_policy,
    palette_contrast_issues, palette_for, persona_palette_for, syntax_palette_for,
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


def test_mora_nine_color_brand_scale_and_glass_materials():
    palette = palette_for("mora")
    expected = {
        "black_1": "#050507", "black_2": "#101116", "black_3": "#1E2028",
        "yellow_1": "#FFD600", "yellow_2": "#FFF07A", "yellow_3": "#B88600",
        "white_1": "#FFFFFF", "white_2": "#F2F3F5", "white_3": "#A1A6B3",
    }
    for token, color in expected.items():
        assert palette[token] == color
    assert palette["glass"] == "#101116B8"
    assert palette["active_glass"] == "#FFD60024"
    assert palette["active_glass_border"] == "#FFD60073"
    assert palette["light_glass"] == "#FFFFFFD1"
    assert palette["light_glass_border"] == "#0505071F"
