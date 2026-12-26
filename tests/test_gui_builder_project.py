from __future__ import annotations

import copy
import json
import tempfile
import unittest
from pathlib import Path

from reaper.gui_builder_project import (
    COMPONENT_NAMES,
    GuiBuilderProjectError,
    ProjectHistory,
    generate_app_source,
    load_project,
    new_project,
    save_project,
    resolve_project_layout,
    validate_project,
)


def add_panel(project: dict, node_id: int = 2, parent_id: int = 1) -> dict:
    node = {
        "id": node_id,
        "parent_id": parent_id,
        "component": "panel",
        "layout": "absolute",
        "frame": {"x": 20, "y": 24, "width": 300, "height": 220},
        "min_width": 80,
        "min_height": 60,
        "max_width": 1000000,
        "max_height": 1000000,
        "gap": 8,
        "grid_columns": 0,
        "dock_edge": "none",
        "visible": True,
        "enabled": True,
        "text": "Workspace",
        "on_click": "",
        "event_message": "",
    }
    project["nodes"].append(node)
    return node


def add_button(project: dict, node_id: int = 3, parent_id: int = 2) -> dict:
    node = {
        "id": node_id,
        "parent_id": parent_id,
        "component": "button",
        "layout": "absolute",
        "frame": {"x": 18, "y": 28, "width": 140, "height": 40},
        "min_width": 80,
        "min_height": 28,
        "max_width": 1000000,
        "max_height": 1000000,
        "gap": 0,
        "grid_columns": 0,
        "dock_edge": "none",
        "visible": True,
        "enabled": True,
        "text": 'Launch "RGUI"',
        "on_click": "show-message",
        "event_message": "Привет, RGUI!",
    }
    project["nodes"].append(node)
    return node


class GuiBuilderProjectTests(unittest.TestCase):
    def test_component_catalogue_matches_native_builder_size(self) -> None:
        self.assertEqual(len(COMPONENT_NAMES), 122)
        self.assertIn("button", COMPONENT_NAMES)
        self.assertIn("desktop_shell", COMPONENT_NAMES)
        self.assertIn("security_dashboard", COMPONENT_NAMES)

    def test_new_document_is_valid_and_versioned(self) -> None:
        project = new_project("New Window", 900, 620)
        self.assertEqual(project["schema"], "reaper.gui-builder.v1")
        self.assertEqual(project["root_id"], 1)
        self.assertEqual(project["nodes"][0]["component"], "application_window")
        self.assertEqual(project["viewport"], {"width": 900, "height": 620})
        self.assertEqual(validate_project(project), project)

    def test_save_and_load_round_trip(self) -> None:
        project = new_project("Inspector fixture")
        add_panel(project)
        add_button(project)
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "fixture.rgui.json"
            save_project(project, path)
            loaded = load_project(path)
        self.assertEqual(loaded, project)

    def test_duplicate_json_properties_are_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "duplicate.rgui.json"
            path.write_text('{"schema":"reaper.gui-builder.v1","schema":"other"}', encoding="utf-8")
            with self.assertRaisesRegex(GuiBuilderProjectError, "duplicate JSON property"):
                load_project(path)

    def test_unknown_component_and_duplicate_id_are_rejected(self) -> None:
        project = new_project()
        bad = copy.deepcopy(project)
        bad["nodes"][0]["component"] = "mystery_widget"
        with self.assertRaisesRegex(GuiBuilderProjectError, "component catalogue"):
            validate_project(bad)

        add_panel(project)
        duplicate = copy.deepcopy(project["nodes"][1])
        project["nodes"].append(duplicate)
        with self.assertRaisesRegex(GuiBuilderProjectError, "duplicate component id"):
            validate_project(project)

    def test_parent_cycles_and_non_container_parents_are_rejected(self) -> None:
        project = new_project()
        add_panel(project, 2, 1)
        add_panel(project, 3, 2)
        project["nodes"][1]["parent_id"] = 3
        with self.assertRaisesRegex(GuiBuilderProjectError, "cycle"):
            validate_project(project)

        project = new_project()
        add_button(project, 2, 1)
        add_button(project, 3, 2)
        with self.assertRaisesRegex(GuiBuilderProjectError, "non-container parent"):
            validate_project(project)

    def test_references_and_root_invariants_are_checked(self) -> None:
        project = new_project()
        add_panel(project)
        project["nodes"][1]["parent_id"] = 99
        with self.assertRaisesRegex(GuiBuilderProjectError, "missing parent"):
            validate_project(project)

        project = new_project()
        project["nodes"][0]["parent_id"] = 8
        with self.assertRaisesRegex(GuiBuilderProjectError, "root container"):
            validate_project(project)

    def test_size_bounds_and_layout_modes_are_checked(self) -> None:
        project = new_project()
        add_panel(project)
        project["nodes"][1]["min_width"] = 500
        project["nodes"][1]["max_width"] = 100
        with self.assertRaisesRegex(GuiBuilderProjectError, "inverted"):
            validate_project(project)

        project = new_project()
        project["nodes"][0]["layout"] = "magic"
        with self.assertRaisesRegex(GuiBuilderProjectError, "layout"):
            validate_project(project)

    def test_event_bindings_are_allowlisted_and_component_scoped(self) -> None:
        project = new_project()
        add_panel(project)
        button = add_button(project)
        self.assertEqual(validate_project(project), project)

        bad = copy.deepcopy(project)
        bad["nodes"][2]["on_click"] = "run-shell-command"
        with self.assertRaisesRegex(GuiBuilderProjectError, "allowed action"):
            validate_project(bad)

        bad = copy.deepcopy(project)
        bad["nodes"][1]["on_click"] = "show-message"
        with self.assertRaisesRegex(GuiBuilderProjectError, "does not support click"):
            validate_project(bad)

        bad = copy.deepcopy(project)
        bad["nodes"][2]["event_message"] = "x" * 513
        with self.assertRaisesRegex(GuiBuilderProjectError, "event_message"):
            validate_project(bad)

    def test_absolute_layout_resolves_nested_coordinates(self) -> None:
        project = new_project()
        add_panel(project)
        add_button(project)
        frames = resolve_project_layout(project)
        self.assertEqual(frames[2], (20.0, 24.0, 300.0, 220.0))
        self.assertEqual(frames[3], (38.0, 52.0, 140.0, 40.0))

    def test_horizontal_and_vertical_flex_layouts(self) -> None:
        project = new_project("Flex", 800, 400)
        project["nodes"][0]["layout"] = "horizontal"
        project["nodes"][0]["gap"] = 10
        first = add_button(project, 2, 1)
        second = add_button(project, 3, 1)
        second["frame"]["width"] = 0
        frames = resolve_project_layout(project)
        self.assertEqual(frames[2][0], 0.0)
        self.assertEqual(frames[2][2], 140.0)
        self.assertEqual(frames[3][0], 150.0)
        self.assertEqual(frames[3][2], 650.0)

        project = new_project("Vertical", 400, 500)
        project["nodes"][0]["layout"] = "vertical"
        project["nodes"][0]["gap"] = 8
        first = add_button(project, 2, 1)
        second = add_button(project, 3, 1)
        second["frame"]["height"] = 0
        frames = resolve_project_layout(project)
        self.assertEqual(frames[2][3], 40.0)
        self.assertEqual(frames[3][1], 48.0)
        self.assertEqual(frames[3][3], 452.0)

    def test_grid_and_flow_layouts(self) -> None:
        project = new_project("Grid", 500, 360)
        project["nodes"][0]["layout"] = "grid"
        project["nodes"][0]["grid_columns"] = 2
        project["nodes"][0]["gap"] = 10
        for node_id in range(2, 6):
            button = add_button(project, node_id, 1)
            button["frame"]["width"] = 0
            button["frame"]["height"] = 0
        frames = resolve_project_layout(project)
        self.assertEqual(frames[2], (0.0, 0.0, 245.0, 175.0))
        self.assertEqual(frames[3][0], 255.0)
        self.assertEqual(frames[4][1], 185.0)

        project = new_project("Flow", 520, 260)
        project["nodes"][0]["layout"] = "flow"
        project["nodes"][0]["gap"] = 10
        for node_id in range(2, 6):
            button = add_button(project, node_id, 1)
            button["frame"]["width"] = 0
            button["frame"]["height"] = 0
        frames = resolve_project_layout(project)
        self.assertGreater(frames[3][0], frames[2][0])
        self.assertGreater(frames[5][1], frames[2][1])

    def test_dock_layout_and_size_constraints(self) -> None:
        project = new_project("Dock", 500, 300)
        project["nodes"][0]["layout"] = "dock"
        project["nodes"][0]["gap"] = 10
        left = add_button(project, 2, 1)
        left["dock_edge"] = "left"
        left["frame"]["width"] = 100
        fill = add_panel(project, 3, 1)
        fill["dock_edge"] = "fill"
        frames = resolve_project_layout(project)
        self.assertEqual(frames[2], (0.0, 0.0, 100.0, 300.0))
        self.assertEqual(frames[3], (110.0, 0.0, 390.0, 300.0))

        fill["min_width"] = 500
        with self.assertRaisesRegex(GuiBuilderProjectError, "dock width"):
            resolve_project_layout(project)

    def test_theme_tokens_are_validated(self) -> None:
        project = new_project()
        project["theme"]["accent"] = "#12GG56"
        with self.assertRaisesRegex(GuiBuilderProjectError, "theme.accent"):
            validate_project(project)

    def test_new_project_uses_white_cobalt_studio_theme(self) -> None:
        project = new_project()
        self.assertEqual(project["theme"], {
            "canvas": "#F2F5FA",
            "surface": "#FFFFFF",
            "text": "#17243A",
            "muted": "#5F6F85",
            "accent": "#175FE8",
            "border": "#7C94B4",
            "button_text": "#FFFFFF",
        })

    def test_undo_redo_and_branching_history(self) -> None:
        project = new_project()
        history = ProjectHistory(project, limit=2)
        first = history.snapshot()
        history.record()
        changed = copy.deepcopy(first)
        changed["metadata"]["title"] = "Changed"
        history.replace(changed, record=False)
        self.assertTrue(history.can_undo)
        self.assertEqual(history.undo()["metadata"]["title"], "Untitled Reaper Application")
        self.assertTrue(history.can_redo)
        self.assertEqual(history.redo()["metadata"]["title"], "Changed")

        history.record()
        changed_again = history.snapshot()
        changed_again["metadata"]["title"] = "Third state"
        history.replace(changed_again, record=False)
        history.record()
        final = history.snapshot()
        final["metadata"]["title"] = "Fourth state"
        history.replace(final, record=False)
        self.assertTrue(history.can_undo)
        self.assertLessEqual(len(history._undo), 2)

        history.undo()
        history.record()
        replacement = history.snapshot()
        replacement["metadata"]["title"] = "New branch"
        history.replace(replacement, record=False)
        self.assertFalse(history.can_redo)

    def test_native_c_generator_is_deterministic_and_escapes_user_text(self) -> None:
        project = new_project('RGUI "Demo"')
        add_panel(project)
        add_button(project)
        first = generate_app_source(project)
        second = generate_app_source(project)
        self.assertEqual(first, second)
        self.assertIn("int WINAPI WinMain", first)
        self.assertIn("rgui_win32_run(&document, &options)", first)
        self.assertIn("RGUI_COMPONENT_BUTTON", first)
        self.assertIn("node.flags = 3u", first)
        self.assertIn('RGUI_DOCK_NONE', first)
        self.assertIn(r'Launch \"RGUI\"', first)
        self.assertIn(r"\320\237", first)
        self.assertNotIn("system(", first)
        self.assertNotIn("node.visible", first)
        self.assertNotIn("node.enabled", first)

    def test_schema_is_parseable_and_carries_theme_and_events(self) -> None:
        root = Path(__file__).resolve().parents[1]
        schema = json.loads((root / "schemas" / "reaper.gui-builder.v1.schema.json").read_text(encoding="utf-8"))
        self.assertIn("theme", schema["properties"])
        node_properties = schema["$defs"]["node"]["properties"]
        self.assertIn("on_click", node_properties)
        self.assertIn("event_message", node_properties)
        self.assertIn("text", node_properties)


if __name__ == "__main__":
    unittest.main()
