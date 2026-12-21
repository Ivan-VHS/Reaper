from reaper.desktop import (
    MORE_TOOLBAR_ACTIONS,
    PRIMARY_TOOLBAR_ACTIONS,
    bounded_editor_font_size,
)


def test_editor_font_size_stays_inside_accessible_limits():
    assert bounded_editor_font_size(22, 1) == 23
    assert bounded_editor_font_size(22, -1) == 21
    assert bounded_editor_font_size(48, 1) == 48
    assert bounded_editor_font_size(18, -1) == 18


def test_editor_font_size_handles_large_steps_without_overflow():
    assert bounded_editor_font_size(22, 50) == 48
    assert bounded_editor_font_size(22, -50) == 18


def test_toolbar_groups_are_compact_and_preserve_every_action():
    primary = set(PRIMARY_TOOLBAR_ACTIONS)
    secondary = set(MORE_TOOLBAR_ACTIONS)
    assert len(PRIMARY_TOOLBAR_ACTIONS) == 6
    assert primary.isdisjoint(secondary)
    assert primary | secondary == {
        "new_file", "open_file", "save_file", "check_source", "run_source",
        "debug_source", "open_folder", "open_kaskad_workspace", "inspect_ast",
        "run_node_source", "check_node_source", "run_node_debug",
        "stop_node_source", "toggle_breakpoint", "toggle_ui_theme",
    }
