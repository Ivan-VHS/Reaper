from reaper.desktop import bounded_editor_font_size


def test_editor_font_size_stays_inside_accessible_limits():
    assert bounded_editor_font_size(14, 1) == 15
    assert bounded_editor_font_size(14, -1) == 13
    assert bounded_editor_font_size(22, 1) == 22
    assert bounded_editor_font_size(10, -1) == 10


def test_editor_font_size_handles_large_steps_without_overflow():
    assert bounded_editor_font_size(14, 50) == 22
    assert bounded_editor_font_size(14, -50) == 10
