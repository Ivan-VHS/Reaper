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
    assert palette["brand"] == "#175FE8"
    assert palette["signal_bottom"] == "#175FE8"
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


def test_white_cobalt_profile_meets_text_and_control_contrast():
    pairs = (
        (STUDIO_LIGHT["fg"], STUDIO_LIGHT["bg"]),
        (STUDIO_LIGHT["secondary"], STUDIO_LIGHT["surface"]),
        (STUDIO_LIGHT["muted"], STUDIO_LIGHT["surface"]),
        (STUDIO_LIGHT["on_brand"], STUDIO_LIGHT["brand"]),
        (STUDIO_LIGHT["on_brand_secondary"], STUDIO_LIGHT["brand_secondary"]),
        (STUDIO_LIGHT["success"], STUDIO_LIGHT["bg"]),
        (STUDIO_LIGHT["warning"], STUDIO_LIGHT["bg"]),
        (STUDIO_LIGHT["error"], STUDIO_LIGHT["bg"]),
        (STUDIO_LIGHT["info"], STUDIO_LIGHT["bg"]),
    )
    assert all(contrast_ratio(foreground, background) >= 4.5
               for foreground, background in pairs)


def test_viewport_profiles_cover_mobile_tablet_desktop_and_uhd():
    assert studio_layout_for_viewport(390, 844) == "compact"
    assert studio_layout_for_viewport(768, 1024) == "compact"
    assert studio_layout_for_viewport(1366, 768) == "balanced"
    assert studio_layout_for_viewport(1920, 1080) == "wide"
    assert studio_layout_for_viewport(3840, 2160) == "ultra"
    assert studio_layout_for_viewport(7680, 4320) == "ultra"


def test_window_geometry_is_bounded_centered_and_keeps_desktop_16_9():
    width, height, left, top = studio_window_geometry(
        7680, 4320, preferred_width=2560, preferred_height=1440,
        aspect_ratio=16 / 9,
    )
    assert (width, height) == (2560, 1440)
    assert (left, top) == (2560, 1440)

    width, height, left, top = studio_window_geometry(
        1920, 1080, preferred_width=1920, preferred_height=1080,
        aspect_ratio=16 / 9,
    )
    assert (width, height) == (1600, 900)
    assert left >= 0 and top >= 0

    assert width <= 1920 - left
    assert height <= 1080 - top


def test_window_geometry_reflows_portrait_and_short_viewports():
    width, height, left, top = studio_window_geometry(
        768, 1024, preferred_width=1600, preferred_height=900,
        aspect_ratio=16 / 9,
    )
    assert width <= 768
    assert height <= 1024
    assert (left, top) == ((768 - width) // 2, (1024 - height) // 2)
    assert width / height != 16 / 9

    width, height, _left, _top = studio_window_geometry(
        1024, 600, preferred_width=1600, preferred_height=900,
        aspect_ratio=16 / 9,
    )
    assert width <= 1024
    assert height <= 600
    assert round(width / height, 5) == round(16 / 9, 5)


def test_geometry_rejects_invalid_dimensions_and_coverage():
    for kwargs in (
        {"screen_width": 0, "screen_height": 800},
        {"screen_width": 800, "screen_height": 0},
        {"screen_width": True, "screen_height": 800},
        {"screen_width": 800, "screen_height": 800, "width_coverage": 1.2},
        {"screen_width": 800, "screen_height": 800, "aspect_ratio": 0},
    ):
        try:
            studio_window_geometry(**kwargs)
        except ValueError:
            pass
        else:
            raise AssertionError(f"invalid geometry accepted: {kwargs!r}")


def test_platform_font_stacks_and_logical_scale_are_bounded():
    assert studio_platform_fonts("win32")["mono"] == "Cascadia Code"
    assert studio_platform_fonts("darwin")["mono"] == "Menlo"
    assert studio_platform_fonts("linux")["mono"] == "DejaVu Sans Mono"
    assert studio_logical_scale(96) == 1.0
    assert studio_logical_scale(192) == 1.75
    assert studio_logical_scale(48) == 0.85
    for value in (0, -1, True, "144"):
        try:
            studio_logical_scale(value)
        except ValueError:
            pass
        else:
            raise AssertionError(f"invalid DPI accepted: {value!r}")
