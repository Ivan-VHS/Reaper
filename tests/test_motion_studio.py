from __future__ import annotations

import unittest

from reaper.apps.motion_studio import run
from reaper.apps.application_input import ApplicationInputError


def project() -> dict:
    return {
        "schema": "dind.motion-project.v1",
        "timeline": {"fps": 24, "frame_start": 1, "frame_end": 144},
        "render": {
            "width": 7680,
            "height": 4320,
            "engine": "CYCLES",
            "samples": 128,
            "output_codec": "hevc-main10",
        },
    }


class MotionStudioTests(unittest.TestCase):
    def test_catalog_is_dind_owned_and_has_no_effects(self) -> None:
        result = run({"task": "catalog"})
        self.assertEqual(result["owner"], "DIND")
        self.assertEqual(result["side_effects"], "none")

    def test_8k_profile_validates_without_launching_renderer(self) -> None:
        result = run({"task": "validate", "project": project()})
        self.assertTrue(result["ok"])
        self.assertFalse(result["render_executed"])

    def test_plan_has_one_owner_for_each_pipeline_stage(self) -> None:
        result = run({"task": "plan", "project": project()})
        self.assertEqual(result["status"], "ready-for-duck-capability-check")
        self.assertEqual(result["frame_count"], 144)
        self.assertEqual(
            [item["owner"] for item in result["steps"]],
            ["Reaper", "Duck", "Blender", "DIND", "FFmpeg", "FFprobe"],
        )
        self.assertFalse(result["execution_performed"])

    def test_invalid_profile_blocks_plan(self) -> None:
        bad = project()
        bad["render"]["width"] = 0
        result = run({"task": "plan", "project": bad})
        self.assertEqual(result["status"], "blocked")
        self.assertEqual(result["issues"][0]["code"], "RPR-MOT-DIMENSION")

    def test_unknown_task_is_rejected(self) -> None:
        with self.assertRaises(ApplicationInputError):
            run({"task": "render", "project": project()})


if __name__ == "__main__":
    unittest.main()
