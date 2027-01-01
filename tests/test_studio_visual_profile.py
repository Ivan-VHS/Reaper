import re
from pathlib import Path

from reaper.studio_visual import (
    STUDIO_LIGHT,
    studio_layout_for_viewport,
    studio_layout_for_width,
    studio_logical_scale,
    studio_palette_for,
    studio_platform_fonts,
    studio_window_geometry,
)
from reaper.ui_theme import contrast_ratio


def test_light_studio_profile_matches_white_cobalt_direction():
    palette = studio_palette_for("light", {"brand": "#FFE600"})
    assert palette["bg"] == "#F2F5FA"
    assert palette["surface"] == "#FFFFFF"
    assert palette["editor_bg"] == "#FFFFFF"
    assert palette["brand"] == "#0F4AB5"
    assert palette["signal_bottom"] == "#0F4AB5"
    assert palette["brand_detail"] == "#3798E5"
    assert contrast_ratio(palette["muted"], palette["bg"]) >= 4.5
    assert contrast_ratio(palette["fg"], palette["surface"]) >= 7.0
    assert contrast_ratio(palette["on_brand"], palette["brand"]) >= 4.5


def test_studio_light_profile_is_product_local_and_immutable():
    source = {"brand": "#FFE600", "fg": "#FFFFFF"}
    resolved = studio_palette_for("light", source)
    assert source == {"brand": "#FFE600", "fg": "#FFFFFF"}
    assert resolved is not source
    assert STUDIO_LIGHT["brand"] == "#175FE8"


def test_dark_studio_profile_retains_signal_yellow_brand():
    palette = studio_palette_for(
        "mora",
        {"brand": "#FFD700", "fg": "#F7F7F3", "surface": "#111111"},
    )
    assert palette["brand"] == "#FFD700"
    assert palette["signal_bottom"] == "#DDAF28"
    assert palette["editor_bg"] == "#0D1422"


def test_workspace_density_breakpoints_are_bounded():
    assert studio_layout_for_width(320) == "compact"
    assert studio_layout_for_width(1119) == "compact"
    assert studio_layout_for_width(1120) == "balanced"
    assert studio_layout_for_width(1479) == "balanced"
    assert studio_layout_for_width(1480) == "wide"


def test_workspace_density_rejects_invalid_widths():
    for value in (True, 0, 319, 1280.5, "1600"):
        try:
            studio_layout_for_width(value)
        except ValueError:
            pass
        else:
            raise AssertionError(f"invalid width accepted: {value!r}")


def test_reaper_studio_uses_white_theme_on_first_launch(tmp_path, monkeypatch):
    from reaper.ui_theme import _load_theme

    monkeypatch.delenv("APPDATA", raising=False)
    monkeypatch.setenv("XDG_CONFIG_HOME", str(tmp_path))
    assert _load_theme("reaper-studio") == "light"



def test_white_cobalt_palette_matches_executable_reaper_source():
    source = Path(__file__).parents[1] / "studio" / "reaper_studio_white_cobalt_v1.rpr"
    content = source.read_text(encoding="utf-8")
    token_rows = re.findall(
        r'^\\s*\["([a-z_]+)",\s*"(#[0-9A-F]{6})",',
        content,
        re.MULTILINE,
    )
    assert len(token_rows) == len(STUDIO_LIGHT)
    assert dict(token_rows) == STUDIO_LIGHT


def test_white_cobalt_text_and_primary_button_contrast():
    palette = studio_palette_for("light")
    assert contrast_ratio(palette["fg"], palette["bg"]) >= 7.0
    assert contrast_ratio(palette["muted"], palette["bg"]) >= 4.5
    assert contrast_ratio(palette["on_brand"], palette["brand"]) >= 4.5
    assert contrast_ratio(palette["on_brand"], palette["signal_top"]) >= 4.5
    assert contrast_ratio(palette["on_brand"], palette["signal_bottom"]) >= 4.5
    assert contrast_ratio(palette["on_brand_secondary"], palette["brand_secondary"]) >= 4.5
