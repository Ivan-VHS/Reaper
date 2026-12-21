from reaper.ui_materials import (
    BUTTON_HEIGHT,
    PANEL_INSET,
    gradient_colors,
    mix_color,
)


def test_gradient_has_inclusive_endpoints_and_stable_interpolation():
    assert gradient_colors("#000000", "#FFFFFF", 3) == (
        "#000000", "#808080", "#FFFFFF",
    )
    assert gradient_colors("#FF0000", "#0000FF", 2) == (
        "#FF0000", "#0000FF",
    )


def test_gradient_rejects_invalid_step_counts():
    for value in (True, 0, 1, 257, 2.5, "4"):
        try:
            gradient_colors("#000000", "#FFFFFF", value)
        except ValueError:
            pass
        else:
            raise AssertionError(f"invalid gradient step count accepted: {value!r}")


def test_color_blending_is_bounded_and_validated():
    assert mix_color("#000000", "#FFFFFF", 0.25) == "#404040"
    assert mix_color("#112233", "#112233", 0.7) == "#112233"
    for first, second, amount in (
        ("black", "#FFFFFF", 0.5),
        ("#000000", "white", 0.5),
        ("#000000", "#FFFFFF", -0.1),
        ("#000000", "#FFFFFF", 1.1),
        ("#000000", "#FFFFFF", True),
    ):
        try:
            mix_color(first, second, amount)
        except ValueError:
            pass
        else:
            raise AssertionError("invalid color blend accepted")


def test_hardware_control_geometry_meets_minimum_target_policy():
    assert BUTTON_HEIGHT >= 44
    assert PANEL_INSET >= 7
