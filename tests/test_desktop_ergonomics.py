from reaper.desktop import bounded_editor_font_size


def test_editor_font_size_stays_inside_accessible_limits():
    assert bounded_editor_font_size(22, 1) == 23
    assert bounded_editor_font_size(22, -1) == 21
    assert bounded_editor_font_size(48, 1) == 48
    assert bounded_editor_font_size(18, -1) == 18


def test_editor_font_size_handles_large_steps_without_overflow():
    assert bounded_editor_font_size(22, 50) == 48
    assert bounded_editor_font_size(22, -50) == 18


def test_studio_window_geometry_keeps_an_exact_16_9_frame():
    from reaper.desktop import fit_workspace_16_9

    assert fit_workspace_16_9(3840, 2160) == (2560, 1440, 640, 360)
    assert fit_workspace_16_9(1920, 1080) == (1568, 882, 176, 99)
    assert fit_workspace_16_9(1366, 768) == (1104, 621, 131, 73)


def test_studio_window_geometry_rejects_invalid_display_dimensions():
    from reaper.desktop import fit_workspace_16_9

    for dimensions in ((0, 1080), (1920, 0), (-1, 720), (True, 720), (1280, 720.0)):
        try:
            fit_workspace_16_9(*dimensions)
        except ValueError:
            pass
        else:
            raise AssertionError(f"invalid display dimensions should be rejected: {dimensions!r}")
