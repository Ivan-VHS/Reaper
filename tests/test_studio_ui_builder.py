"""Tests for the native Reaper Studio component-tree document model."""
from __future__ import annotations

from pathlib import Path
import tempfile
import unittest

from reaper.studio_ui_builder import (
    COMPONENT_TYPES,
    UI_DOCUMENT_FORMAT,
    add_ui_component,
    default_ui_document,
    load_ui_document,
    move_ui_component,
    remove_ui_component,
    save_ui_document,
    validate_ui_document,
)


class UIDocumentTests(unittest.TestCase):
    def test_default_document_is_valid_and_contains_native_components(self) -> None:
        document = validate_ui_document(default_ui_document())
        self.assertEqual(document["format"], UI_DOCUMENT_FORMAT)
        self.assertEqual(len(document["widgets"]), 7)
        self.assertTrue(set(item["type"] for item in document["widgets"]).issubset(COMPONENT_TYPES))

    def test_add_move_and_remove_preserve_component_identity(self) -> None:
        document = default_ui_document()
        created = add_ui_component(document, "input.text")
        self.assertIn(created["id"], [item["id"] for item in document["widgets"]])
        original_first = document["widgets"][0]["id"]
        original_index = next(i for i, item in enumerate(document["widgets"]) if item["id"] == created["id"])
        self.assertTrue(move_ui_component(document, created["id"], -1))
        moved_index = next(i for i, item in enumerate(document["widgets"]) if item["id"] == created["id"])
        self.assertEqual(moved_index, original_index - 1)
        self.assertEqual(document["widgets"][0]["id"], original_first)
        self.assertTrue(remove_ui_component(document, created["id"]))
        self.assertEqual(document["widgets"][0]["id"], original_first)
        self.assertFalse(remove_ui_component(document, "missing"))

    def test_rejects_duplicate_ids_and_unknown_component_types(self) -> None:
        document = default_ui_document()
        document["widgets"][1]["id"] = document["widgets"][0]["id"]
        with self.assertRaisesRegex(ValueError, "duplicate widget id"):
            validate_ui_document(document)
        document = default_ui_document()
        document["widgets"][0]["type"] = "webview"
        with self.assertRaisesRegex(ValueError, "unsupported native component"):
            validate_ui_document(document)

    def test_rejects_invalid_slider_range_and_out_of_bounds_component_count(self) -> None:
        document = default_ui_document()
        slider = next(item for item in document["widgets"] if item["type"] == "slider.number")
        slider["min"], slider["max"] = 12, -24
        with self.assertRaisesRegex(ValueError, "minimum must be below"):
            validate_ui_document(document)
        document = default_ui_document()
        document["widgets"] = document["widgets"] * 40
        with self.assertRaisesRegex(ValueError, "at most"):
            validate_ui_document(document)

    def test_rejects_unreasonable_touch_target_dimensions(self) -> None:
        document = default_ui_document()
        document["widgets"][0]["min_width"] = 513
        with self.assertRaisesRegex(ValueError, "min_width"):
            validate_ui_document(document)

    def test_save_and_load_round_trip(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "studio.reaper-ui.json"
            document = default_ui_document()
            save_ui_document(path, document)
            loaded = load_ui_document(path)
            self.assertEqual(loaded, document)

    def test_load_rejects_symlink(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "real.json"
            save_ui_document(source, default_ui_document())
            alias = root / "alias.json"
            try:
                alias.symlink_to(source)
            except (OSError, NotImplementedError):
                self.skipTest("symlinks are not available on this platform")
            with self.assertRaisesRegex(ValueError, "non-symlink"):
                load_ui_document(alias)


if __name__ == "__main__":
    unittest.main()
