from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


SOURCE = """import "../frameworks/hope_you_rise/engine.rpr" as hyr

make scene_2d := [0, 0, 65536, 0, 0, 0, 65536, 65536, 65536]
make scene_25d := [0, 0, 589824, 0, 0, 0, 65536, 65536, 65536]
make scene_3d := [0, 0, 65536, 65536, 0, 0, 65536, 65536, 65536]

assert(hyr["hyr_mode_valid"]("2d"), "2D mode is available")
assert(hyr["hyr_mode_valid"]("2.5d"), "2.5D mode is available")
assert(hyr["hyr_mode_valid"]("3d"), "3D mode is available")
assert(not hyr["hyr_mode_valid"]("4d"), "unknown mode is rejected")

assert(hyr["hyr_transform_valid"]("2d", scene_2d), "2D transform is valid")
assert(hyr["hyr_transform_valid"]("2.5d", scene_25d), "2.5D depth is retained")
assert(hyr["hyr_transform_valid"]("3d", scene_3d), "3D transform is valid")
assert(not hyr["hyr_transform_valid"]("2d", [0, 0, 0, 1, 0, 0, 65536, 65536, 65536]), "2D rejects out-of-plane rotation")
assert(not hyr["hyr_transform_valid"]("3d", [0, 0, 0, 0, 0, 0, 0, 65536, 65536]), "zero scale is rejected")
assert(not hyr["hyr_transform_valid"]("3d", [0, 0, 0, 0, 0, 0, 65536, 65536, 2147483648]), "Q16.16 overflow is rejected")

assert(hyr["hyr_velocity_valid"]("2d", [65536, -32768, 0]), "2D velocity is valid")
assert(hyr["hyr_velocity_valid"]("2.5d", [65536, -32768, 0]), "2.5D velocity is planar")
assert(hyr["hyr_velocity_valid"]("3d", [65536, -32768, 16384]), "3D velocity has depth")
assert(not hyr["hyr_velocity_valid"]("2d", [0, 0, 1]), "2D rejects depth velocity")

assert(hyr["hyr_profile_valid"]("2d", 60, 4, 64, 4, 50000000), "60 Hz profile is valid")
assert(hyr["hyr_profile_valid"]("3d", 1000, 1048576, 1048576, 16, 250000000), "profile ceilings are inclusive")
assert(not hyr["hyr_profile_valid"]("3d", 1001, 4, 64, 4, 50000000), "tick rate ceiling is enforced")
assert(not hyr["hyr_profile_valid"]("2d", 60, 0, 64, 4, 50000000), "empty entity capacity is rejected")
assert(not hyr["hyr_profile_valid"]("2d", 60, 4, 1, 4, 50000000), "event queue must allow atomic operations")
assert(not hyr["hyr_profile_valid"]("2d", 60, 4, 64, 17, 50000000), "substep ceiling is enforced")

assert(hyr["hyr_entity_handle_valid"]([0, 1], 4), "first generation handle is valid")
assert(hyr["hyr_entity_handle_valid"]([3, 4294967295], 4), "maximum slot and generation are bounded")
assert(not hyr["hyr_entity_handle_valid"]([4, 1], 4), "out-of-range slot is rejected")
assert(not hyr["hyr_entity_handle_valid"]([0, 0], 4), "zero generation is rejected")

assert(hyr["hyr_tick_advance_valid"](60, 16666666, 0, 1), "sub-tick frame is admissible")
assert(hyr["hyr_tick_advance_valid"](60, 16666667, 0, 1), "single fixed tick is admissible")
assert(not hyr["hyr_tick_advance_valid"](60, 50000000, 0, 2), "over-budget catch-up is rejected")
assert(not hyr["hyr_tick_advance_valid"](60, 250000001, 0, 16), "oversized frame delta is rejected")
assert(not hyr["hyr_tick_advance_valid"](60, 1000, 1000000000, 1), "invalid accumulator is rejected")

assert(hyr["hyr_sequence_accept"](0, 1), "first event sequence is accepted")
assert(hyr["hyr_sequence_accept"](41, 42), "sequence advances monotonically")
assert(not hyr["hyr_sequence_accept"](42, 42), "replayed sequence is rejected")
assert(not hyr["hyr_sequence_accept"](42, 41), "decreasing sequence is rejected")
assert(not hyr["hyr_sequence_accept"](0, 9007199254740992), "sequence overflow is rejected")

emit "HOPE_YOU_RISE_DOMAIN_V1:PASS"
"""


class HopeYouRiseDomainTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE,
            "tests/hope_you_rise_domain.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_domain_contract(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        self.assertEqual(treewalk, ["HOPE_YOU_RISE_DOMAIN_V1:PASS"])
        self.assertEqual(vm, treewalk)


if __name__ == "__main__":
    unittest.main()
