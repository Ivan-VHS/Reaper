from __future__ import annotations

import unittest

from reaper import Interpreter
from reaper.ui_builder import (
    UIBuilderError,
    UIComponent,
    UIDesign,
    default_design,
    load_design_from_source,
    serialize_ui_declaration,
    upsert_ui_source,
    validate_design,
)


class ReaperUIBuilderModelTests(unittest.TestCase):
    def test_default_design_round_trips_through_reaper_source(self) -> None:
        design = default_design()
        source = serialize_ui_declaration(design)
        loaded = load_design_from_source(source)
        self.assertEqual(loaded, design)
        self.assertIn("make ui :=", source)
        self.assertIn("reaper.studio-ui.v1", source)

    def test_nested_components_and_unicode_round_trip(self) -> None:
        design = UIDesign(
            "Студийный профиль",
            UIComponent(
                "column", "screen",
                {"gap": 10, "padding": 18, "tone": "surface"},
                (
                    UIComponent("text", "heading", {"text": "Налаштування профілю", "size": "title"}),
                    UIComponent(
                        "card", "audio_card",
                        {"gap": 6, "padding": 12, "tone": "raised"},
                        (
                            UIComponent("input", "profile_name", {
                                "text": "Studio Master",
                                "placeholder": "Назва профілю",
                            }),
                            UIComponent("checkbox", "limiter", {
                                "text": "Peak limiter",
                                "checked": True,
                            }),
                            UIComponent("slider", "gain", {
                                "text": "Gain",
                                "minimum": -24,
                                "maximum": 12,
                                "value": -3.5,
                            }),
                        ),
                    ),
                    UIComponent("button", "save", {
                        "text": "Зберегти профіль",
                        "variant": "primary",
                    }),
                ),
            ),
        )
        loaded = load_design_from_source(serialize_ui_declaration(design))
        self.assertEqual(loaded, design)

    def test_ui_declaration_executes_in_reference_runtime(self) -> None:
        source = serialize_ui_declaration(default_design())
        source += '\nemit ui.schema\nemit ui.version\nemit ui.root.type\n'
        output: list[str] = []
        Interpreter(output=output.append).run(source, "<ui-builder-test>")
        self.assertEqual(output, ["reaper.studio-ui.v1", "1", "column"])

    def test_upsert_preserves_other_source_and_replaces_only_ui_declaration(self) -> None:
        first = default_design()
        source = (
            '// keep this comment\n'
            'make title := "Existing program"\n'
            + serialize_ui_declaration(first)
            + '\nemit title\n'
        )
        changed = UIDesign(
            "Updated screen",
            UIComponent(
                "column", "root",
                {"gap": 8, "padding": 12, "tone": "surface"},
                (UIComponent("text", "headline", {"text": "Updated"}),),
            ),
        )
        updated = upsert_ui_source(source, changed, "main.rpr")
        self.assertTrue(updated.startswith('// keep this comment\nmake title := "Existing program"'))
        self.assertTrue(updated.endswith('\nemit title\n'))
        self.assertEqual(updated.count("make ui :="), 1)
        self.assertEqual(load_design_from_source(updated, "main.rpr"), changed)
        self.assertIn('make title := "Existing program"', updated)

    def test_upsert_appends_ui_declaration_without_rewriting_program(self) -> None:
        source = 'make answer := 42\nemit answer\n'
        updated = upsert_ui_source(source, default_design(), "main.rpr")
        self.assertTrue(updated.startswith(source))
        self.assertEqual(load_design_from_source(updated), default_design())

    def test_duplicate_ui_declarations_are_rejected(self) -> None:
        declaration = serialize_ui_declaration(default_design())
        with self.assertRaisesRegex(UIBuilderError, "more than one"):
            load_design_from_source(declaration + "\n" + declaration)
        with self.assertRaisesRegex(UIBuilderError, "more than one"):
            upsert_ui_source(declaration + "\n" + declaration, default_design())

    def test_duplicate_component_ids_and_invalid_properties_are_rejected(self) -> None:
        duplicate = UIDesign(
            "Duplicate IDs",
            UIComponent("column", "root", {}, (
                UIComponent("text", "same", {"text": "One"}),
                UIComponent("button", "same", {"text": "Two"}),
            )),
        )
        with self.assertRaisesRegex(UIBuilderError, "duplicate component id"):
            validate_design(duplicate)

        invalid = UIDesign(
            "Invalid slider",
            UIComponent("column", "root", {}, (
                UIComponent("slider", "gain", {
                    "minimum": 10, "maximum": 0, "value": 5,
                }),
            )),
        )
        with self.assertRaisesRegex(UIBuilderError, "minimum <"):
            validate_design(invalid)

    def test_leaf_components_cannot_have_children(self) -> None:
        design = UIDesign(
            "Invalid tree",
            UIComponent("column", "root", {}, (
                UIComponent("button", "save", {"text": "Save"}, (
                    UIComponent("text", "child", {"text": "Not allowed"}),
                )),
            )),
        )
        with self.assertRaisesRegex(UIBuilderError, "leaf component"):
            validate_design(design)

    def test_source_errors_are_reported_as_builder_errors(self) -> None:
        with self.assertRaisesRegex(UIBuilderError, "could not be parsed"):
            load_design_from_source("make ui := { broken: ")
        with self.assertRaisesRegex(UIBuilderError, "could not be parsed"):
            upsert_ui_source("make value := }", default_design())


if __name__ == "__main__":
    unittest.main()
