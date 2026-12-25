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
        self.assertIn("const char *reaper_web_app_handler_name(uint32_t handler_id)", source)
        self.assertIn("default: return NULL;", source)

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
