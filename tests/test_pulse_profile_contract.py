from __future__ import annotations

import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class PulseProfileContractTests(unittest.TestCase):
    def test_profile_keeps_parser_and_executor_unimplemented(self) -> None:
        profile = json.loads((ROOT / "language" / "pulse.v1.json").read_text(encoding="utf-8"))
        self.assertEqual(profile["schema"], "reaper.pulse-language-profile.v1")
        self.assertEqual(profile["status"], "specified")
        self.assertEqual(profile["parser"], "not_implemented")
        self.assertEqual(profile["executor"], "not_implemented")
        self.assertFalse(profile["grammar"]["new_tokens_adopted"])
        self.assertEqual(profile["grammar"]["semantic_core_v1_pipeline_operator"], "::")

    def test_realtime_profile_is_fail_closed(self) -> None:
        profile = json.loads((ROOT / "language" / "pulse.v1.json").read_text(encoding="utf-8"))
        rt = profile["audio_rt"]
        self.assertEqual(set(rt["allow_effects"]), {
            "audio.buffer.read", "audio.buffer.write", "dsp.kernel",
            "atomic.state", "bounded.queue",
        })
        self.assertIn("allocate", rt["deny_effects"])
        self.assertIn("network", rt["deny_effects"])
        self.assertEqual(rt["reclaim_context"], "control")

    def test_plan_schema_has_bounded_operation_and_context_sets(self) -> None:
        schema = json.loads((ROOT / "schemas" / "pulse-execution-plan.v1.schema.json").read_text(encoding="utf-8"))
        self.assertEqual(schema["properties"]["schema"]["const"], "vhs.pulse-execution-plan.v1")
        self.assertFalse(schema["additionalProperties"])
        self.assertEqual(schema["properties"]["operations"]["maxItems"], 256)
        self.assertEqual(schema["properties"]["capabilities"]["maxItems"], 128)
        self.assertEqual(len(schema["allOf"]), 3)
        rt_ops = schema["allOf"][0]["then"]["properties"]["operations"]["items"]["properties"]["kind"]["enum"]
        self.assertIn("rt.process_buffer", rt_ops)
        self.assertNotIn("device.read", rt_ops)
        physical_denied = schema["allOf"][2]["then"]["properties"]["effects"]["not"]["contains"]["enum"]
        self.assertIn("device.read", physical_denied)
        operation_effects = schema["properties"]["operations"]["items"]["properties"]["effects"]["items"]
        self.assertEqual(operation_effects, schema["properties"]["effects"]["items"])


if __name__ == "__main__":
    unittest.main()
