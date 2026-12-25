from reaper.ui_theme import (
    ECO_VISUALS_MAX_MS,
    FOCUS_RING_WIDTH_PX,
    MATERIAL_BLUR_DEFAULT_PX,
    MINIMUM_INTERACTIVE_TARGET_PX,
    MOTION_CONTEXT_MS,
    MOTION_FEEDBACK_MS,
    MOTION_PANEL_MS,
    VISUAL_SPACING_SCALE_PX,
    spacing_px,
)


def test_visual_geometry_matches_ecosystem_contract():
    assert VISUAL_SPACING_SCALE_PX == (4, 8, 12, 16, 24, 32, 48)
    assert [spacing_px(index) for index in range(7)] == list(VISUAL_SPACING_SCALE_PX)
    assert spacing_px(999) == 48
    assert MINIMUM_INTERACTIVE_TARGET_PX == 44
    assert FOCUS_RING_WIDTH_PX == 2
    assert MATERIAL_BLUR_DEFAULT_PX == 18


def test_motion_ranges_match_ecosystem_contract():
    assert MOTION_FEEDBACK_MS == (80, 140)
    assert MOTION_PANEL_MS == (160, 240)
    assert MOTION_CONTEXT_MS == (260, 380)
    assert ECO_VISUALS_MAX_MS == 80


def test_spacing_index_rejects_invalid_values():
    for value in (-1, True, 1.5, "2"):
        try:
            spacing_px(value)
        except ValueError:
            pass
        else:
            raise AssertionError(f"spacing index should reject {value!r}")
