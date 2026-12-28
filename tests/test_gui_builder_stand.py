from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper.gui_builder_project import snap_coordinate, validate_project
from reaper.gui_builder_rpr import (
    GuiBuilderRprError,
    load_rpr_project,
    parse_rpr_declarations,
    project_from_rpr_source,
    project_to_payload,
    save_rpr_project,
    serialize_rpr_project,
)

PRESETS = Path(__file__).resolve().parents[1] / "reaper" / "gui_builder_presets.rpr"


class ReaperGuiBuilderPresetTests(unittest.TestCase):
    def test_three_starter_presets_parse_and_validate(self) -> None:
        expected = {
            "studio": ("RPR UI Builder // Stand v4", 1440, 900),
            "deck": ("VentuSample // 93 BPM", 1024, 640),
            "fighters": ("Potreby // 60Hz Queue", 1024, 640),
        }
        for declaration, (title, width, height) in expected.items():
            with self.subTest(declaration=declaration):
                project = load_rpr_project(PRESETS, declaration)
                validate_project(project)
                self.assertEqual(project["metadata"]["title"], title)
                self.assertEqual(project["viewport"], {"width": width, "height": height})
                self.assertGreaterEqual(len(project["nodes"]), 4)
                self.assertEqual(project["schema"], "reaper.gui-builder.v1")

    def test_exported_source_round_trips_without_losing_project_fields(self) -> None:
        for declaration in ("studio", "deck", "fighters"):
            with self.subTest(declaration=declaration):
                original = load_rpr_project(PRESETS, declaration)
                exported = serialize_rpr_project(original, "round_trip")
                restored = project_from_rpr_source(exported, "round_trip")
                self.assertEqual(restored, original)

    def test_export_round_trips_negative_geometry_and_supported_string_escapes(self) -> None:
        project = load_rpr_project(PRESETS, "deck")
        button = next(node for node in project["nodes"] if node["text"] == "CHOP A")
        button["frame"]["x"] = -24
        button["frame"]["y"] = -8
        button["text"] = 'Say "hello" \\\\ safely\\nnext\\tline'
        button["on_click"] = "show-message"
        button["event_message"] = "first line\\r\\nsecond line"

        exported = serialize_rpr_project(project, "escaped_round_trip")
        restored = project_from_rpr_source(exported, "escaped_round_trip")
        self.assertEqual(restored, project)

    def test_export_rejects_strings_outside_native_utf8_contract(self) -> None:
        project = load_rpr_project(PRESETS, "studio")
        label = next(node for node in project["nodes"] if node["component"] == "label")
        label["text"] = "я" * 64
        with self.assertRaisesRegex(GuiBuilderRprError, "127-byte native UTF-8"):
            serialize_rpr_project(project, "too_wide")

        label["text"] = "invalid\\bcontrol"
        with self.assertRaisesRegex(GuiBuilderRprError, "unsupported control characters"):
            serialize_rpr_project(project, "invalid_control")

    def test_atomic_rpr_save_can_be_imported_again(self) -> None:
        project = load_rpr_project(PRESETS, "studio")
        with tempfile.TemporaryDirectory() as directory:
            destination = Path(directory) / "layout.rpr"
            saved = save_rpr_project(project, destination, "studio_layout")
            self.assertEqual(saved, destination)
            self.assertTrue(destination.is_file())
            self.assertEqual(
                load_rpr_project(destination, "studio_layout"),
                project,
            )

    def test_payload_export_is_non_mutating(self) -> None:
        project = load_rpr_project(PRESETS, "deck")
        before = {
            "document_id": project["document_id"],
            "nodes": [dict(node) for node in project["nodes"]],
        }
        payload = project_to_payload(project)
        self.assertEqual(payload[0], "reaper.gui-builder.source.v1")
        self.assertEqual(project["document_id"], before["document_id"])
        self.assertEqual(project["nodes"], before["nodes"])

    def test_source_import_rejects_executable_values(self) -> None:
        with self.assertRaisesRegex(GuiBuilderRprError, "not allowed"):
            parse_rpr_declarations("make payload := [danger()]")

    def test_export_rejects_non_identifier_declaration_names(self) -> None:
        project = load_rpr_project(PRESETS, "studio")
        with self.assertRaisesRegex(GuiBuilderRprError, "ASCII Reaper identifier"):
            serialize_rpr_project(project, "not-a-name")


class ReaperGuiBuilderGridTests(unittest.TestCase):
    def test_snap_rounds_positive_and_negative_coordinates_symmetrically(self) -> None:
        self.assertEqual(snap_coordinate(3.9, 8), 0.0)
        self.assertEqual(snap_coordinate(4, 8), 8.0)
        self.assertEqual(snap_coordinate(12, 8), 16.0)
        self.assertEqual(snap_coordinate(-3.9, 8), 0.0)
        self.assertEqual(snap_coordinate(-4, 8), -8.0)
        self.assertEqual(snap_coordinate(-12, 8), -16.0)

    def test_snap_rejects_invalid_values_and_steps(self) -> None:
        for value in (True, float("inf"), float("nan"), "12"):
            with self.subTest(value=value):
                with self.assertRaises(ValueError):
                    snap_coordinate(value, 8)
        for step in (0, 257, True, 1.5):
            with self.subTest(step=step):
                with self.assertRaises(ValueError):
                    snap_coordinate(12, step)


if __name__ == "__main__":
    unittest.main()
