from __future__ import annotations

import pytest

from reaper.windowing import Rect, place_popup


def test_popup_uses_requested_position_when_space_is_available():
    assert place_popup((100, 100), (560, 390), Rect(0, 0, 1920, 1080)) == Rect(
        112, 112, 560, 390
    )


def test_popup_flips_left_and_above_near_bottom_right_corner():
    assert place_popup((1900, 1050), (560, 390), Rect(0, 0, 1920, 1080)) == Rect(
        1328, 648, 560, 390
    )


def test_popup_handles_negative_monitor_origins():
    assert place_popup((-1800, 100), (560, 390), Rect(-1920, 0, 1920, 1080)) == Rect(
        -1788, 112, 560, 390
    )


def test_popup_can_be_centered_and_clamped():
    assert place_popup(
        (960, 70), (560, 390), Rect(0, 0, 1920, 1080),
        center_horizontally=True,
    ) == Rect(680, 82, 560, 390)


def test_popup_shrinks_to_a_smaller_work_area():
    assert place_popup((5, 5), (560, 390), Rect(0, 0, 320, 200)) == Rect(
        0, 17, 320, 200
    )


def test_popup_rejects_invalid_sizes_and_work_areas():
    with pytest.raises(ValueError):
        place_popup((0, 0), (0, 20), Rect(0, 0, 100, 100))
    with pytest.raises(ValueError):
        place_popup((0, 0), (20, 20), Rect(0, 0, 0, 100))


def test_popup_rejects_non_integer_coordinates_and_negative_gap():
    with pytest.raises(TypeError):
        place_popup((1.5, 2), (20, 20), Rect(0, 0, 100, 100))
    with pytest.raises(ValueError):
        place_popup((0, 0), (20, 20), Rect(0, 0, 100, 100), gap=-1)
