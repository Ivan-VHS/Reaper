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


def test_light_studio_profile_uses_sovereign_gold_not_cobalt():
    palette = studio_palette_for("light", {"brand": "#D4AF37"})
    assert palette["bg"] == "#FAFAFA"
    assert palette["surface"] == "#FFFFFF"
    assert palette["editor_bg"] == "#FFFFFF"
    assert palette["brand"] == "#D4AF37"
    assert palette["signal_bottom"] == "#D4AF37"
    assert palette["on_brand"] == "#0A0A0A"
    assert contrast_ratio(palette["fg"], palette["surface"]) >= 7.0
    assert contrast_ratio(palette["on_brand"], palette["brand"]) >= 4.5


def test_studio_light_profile_is_product_local_and_immutable():
    source = {"brand": "#FFE600", "fg": "#FFFFFF"}
    resolved = studio_palette_for("light", source)
    assert source == {"brand": "#FFE600", "fg": "#FFFFFF"}
    assert resolved is not source
    assert STUDIO_LIGHT["brand"] == "#D4AF37"


def test_dark_studio_profile_uses_graphite_and_sovereign_gold():
    palette = studio_palette_for(
        "mora",
        {"brand": "#D4AF37", "fg": "#FFFFFF", "surface": "#1A1A1A"},
    )
    assert palette["bg"] == "#0A0A0A"
    assert palette["surface"] == "#1A1A1A"
    assert palette["brand"] == "#D4AF37"
    assert palette["signal_bottom"] == "#D4AF37"
    assert palette["editor_bg"] == "#0A0A0A"
    assert contrast_ratio(palette["on_brand"], palette["brand"]) >= 4.5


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


def test_reaper_studio_uses_sovereign_dark_theme_on_first_launch(tmp_path, monkeypatch):
    from reaper.ui_theme import _load_theme

    monkeypatch.delenv("APPDATA", raising=False)
    monkeypatch.setenv("XDG_CONFIG_HOME", str(tmp_path))
    assert _load_theme("reaper-studio") == "mora"
