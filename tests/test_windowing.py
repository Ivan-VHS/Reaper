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
        0, 0, 320, 200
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

class FakePopup:
    def __init__(self, grabbed=None):
        self._grabbed = grabbed
        self.released = False
        self.destroyed = False

    def grab_current(self):
        return self._grabbed

    def grab_release(self):
        self.released = True

    def winfo_toplevel(self):
        return self

    def winfo_exists(self):
        return True

    def destroy(self):
        self.destroyed = True


class FakeRestore:
    def __init__(self):
        self.focused = False

    def winfo_exists(self):
        return True

    def after_idle(self, callback):
        callback()

    def focus_set(self):
        self.focused = True


def test_release_popup_releases_its_own_grab_and_restores_focus():
    from reaper.windowing import release_popup

    popup = FakePopup()
    popup._grabbed = popup
    editor = FakeRestore()

    release_popup(popup, editor)

    assert popup.released
    assert popup.destroyed
    assert editor.focused


def test_release_popup_does_not_release_another_windows_grab():
    from reaper.windowing import release_popup

    other_window = FakePopup()
    popup = FakePopup(grabbed=other_window)

    release_popup(popup)

    assert not popup.released
    assert popup.destroyed
