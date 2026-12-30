from __future__ import annotations

import unittest

from tools.lower_web_plan import LoweringError, lower_plan


def sample_plan() -> list[object]:
    return [
        "reaper.web.render-plan.v1",
        "lowering.fixture",
        [
            ["set_global_style", [["surface", "canvas"], ["ink", "text.primary"]]],
            ["create_node", "root", "screen"],
            ["create_node", "heading", "heading"],
            ["set_property", "heading", "text", "Привет, Reaper"],
            ["append_child", "root", "heading"],
            ["create_node", "action", "button"],
            ["set_property", "action", "label", "Build"],
            ["set_style", "action", "surface", "action.primary"],
            ["bind_event", "action", "click", "build_requested"],
            ["append_child", "root", "action"],
        ],
        [],
        [],
        [],
    ]


class WebPlanLoweringTests(unittest.TestCase):
    def test_emits_typed_c17_document_and_application_metadata(self) -> None:
        source = lower_plan(sample_plan())
        self.assertIn('#include "reaper/web_render_plan.h"', source)
        self.assertIn("REAPER_WEB_ROLE_SCREEN", source)
        self.assertIn("REAPER_WEB_ROLE_HEADING", source)
        self.assertIn("REAPER_WEB_PROPERTY_LABEL", source)
        self.assertIn("REAPER_WEB_TOKEN_SURFACE_CANVAS", source)
        self.assertIn("REAPER_WEB_TOKEN_SURFACE_ACTION_PRIMARY", source)
        self.assertIn("reaper_web_app_plan_build", source)
        self.assertIn("reaper_web_app_handler_name", source)
        self.assertIn("build_requested", source)
        self.assertIn("\\320\\237", source)  # UTF-8 is escaped as fixed-width octal.

    def test_lowers_extended_typography_flex_and_grid_styles(self) -> None:
        plan = sample_plan()
        plan[2].extend([
            ["set_style", "action", "font_family", "ui_sans"],
            ["set_style", "action", "text_align", "center"],
            ["set_style", "action", "flex_wrap", "wrap"],
            ["set_style", "action", "line_height", 1.25],
            ["set_style", "action", "grid_column_gap", 16],
            ["set_style", "action", "aspect_ratio", 1.5],
        ])
        source = lower_plan(plan)
        self.assertIn("REAPER_WEB_STYLE_FONT_FAMILY", source)
        self.assertIn("REAPER_WEB_TOKEN_FONT_FAMILY_UI_SANS", source)
        self.assertIn("REAPER_WEB_TOKEN_TEXT_ALIGN_CENTER", source)
        self.assertIn("REAPER_WEB_TOKEN_FLEX_WRAP_WRAP", source)
        self.assertIn("REAPER_WEB_STYLE_LINE_HEIGHT", source)
        self.assertIn("REAPER_WEB_STYLE_GRID_COLUMN_GAP", source)
        self.assertIn("REAPER_WEB_STYLE_ASPECT_RATIO", source)

    def test_rejects_invalid_order_and_nonpositive_aspect_ratio(self) -> None:
        for key, value in (("order", 1001), ("aspect_ratio", 0), ("line_height", 5)):
            plan = sample_plan()
            plan[2].append(["set_style", "action", key, value])
            with self.assertRaises(LoweringError):
                lower_plan(plan)

    def test_emits_empty_handler_symbol_table_for_static_screens(self) -> None:
        plan = [
            "reaper.web.render-plan.v1",
            "static.screen",
            [
                ["set_global_style", []],
                ["create_node", "root", "screen"],
            ],
            [],
            [],
            [],
        ]
        source = lower_plan(plan)
        self.assertIn("uint32_t reaper_web_app_handler_name_ptr(uint32_t handler_id)", source)
        self.assertIn("default: return 0u;", source)

    def test_lowers_signal_binding_and_route_metadata(self) -> None:
        plan = sample_plan()
        plan[3] = [["signal", "query", "initial", [], []]]
        plan[4] = [["reaper.web.binding.v1", "query", "action", "value"]]
        plan[5] = [["reaper.web.route.v1", "/", "root"]]
        plan[2].extend([
            ["bind_signal", "query", "action", "value"],
            ["register_route", "/", "root"],
        ])
        source = lower_plan(plan)
        self.assertIn("reaper_web_app_signal_count(void) { return 1u; }", source)
        self.assertIn("reaper_web_app_binding_count(void) { return 1u; }", source)
        self.assertIn("reaper_web_app_route_count(void) { return 1u; }", source)

    def test_rejects_binding_or_route_drift(self) -> None:
        plan = sample_plan()
        plan[2].append(["bind_signal", "query", "action", "value"])
        with self.assertRaises(LoweringError):
            lower_plan(plan)
        plan = sample_plan()
        plan[2].append(["register_route", "/", "root"])
        with self.assertRaises(LoweringError):
            lower_plan(plan)

    def test_rejects_unlowerable_style_instead_of_guessing(self) -> None:
        plan = sample_plan()
        plan[2].append(["create_node", "bad", "button"])
        plan[2].append(["set_style", "bad", "surface", "url(unsafe)"])
        plan[2].append(["append_child", "root", "bad"])
        with self.assertRaises(LoweringError):
            lower_plan(plan)

    def test_rejects_missing_parent_and_unbound_nodes(self) -> None:
        plan = sample_plan()
        plan[2].append(["create_node", "orphan", "button"])
        with self.assertRaises(LoweringError):
            lower_plan(plan)

    def test_rejects_duplicate_or_malformed_render_instructions(self) -> None:
        plan = sample_plan()
        plan[2].append(["create_node", "root", "button"])
        with self.assertRaises(LoweringError):
            lower_plan(plan)


if __name__ == "__main__":
    unittest.main()
