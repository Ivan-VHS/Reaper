from reaper.desktop import bounded_editor_font_size


def test_editor_font_size_stays_inside_accessible_limits():
    assert bounded_editor_font_size(22, 1) == 23
    assert bounded_editor_font_size(22, -1) == 21
    assert bounded_editor_font_size(48, 1) == 48
    assert bounded_editor_font_size(18, -1) == 18


def test_editor_font_size_handles_large_steps_without_overflow():
    assert bounded_editor_font_size(22, 50) == 48
    assert bounded_editor_font_size(22, -50) == 18
