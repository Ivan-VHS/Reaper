from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


SOURCE = """import "../games/hope_you_rise/fighter_core.rpr" as fight
import "../games/hope_you_rise/presentation.rpr" as art

make jab := ["quick_slash", 4, 3, 12, 90, 14, 9, 8, 0, 42, 6, 28, 6, 12, "mid", ["normal", "special"]]
make super := ["rune_burst", 10, 5, 28, 260, 36, 18, 18, 300, 90, 12, 96, 15, 24, "overhead", ["super"]]

assert(fight["hy_fighter_move_valid"](jab), "valid authored move must pass")
assert(not fight["hy_fighter_move_valid"](["broken", 0, 3, 12, 90, 14, 9, 8, 0, 42, 6, 28, 0, 0, "mid", []]), "zero startup must fail")
assert(fight["hy_fighter_attack_phase"](4, jab) == "startup", "startup boundary must be exact")
assert(fight["hy_fighter_attack_phase"](5, jab) == "active", "active window must follow startup")
assert(fight["hy_fighter_attack_phase"](7, jab) == "active", "last active frame must remain active")
assert(fight["hy_fighter_attack_phase"](8, jab) == "recovery", "recovery must follow active frames")
assert(fight["hy_fighter_attack_phase"](20, jab) == "done", "move must finish after recovery")

assert(fight["hy_fighter_cancel_allowed"](6, jab, "special", true), "hit-confirmed active cancel must pass")
assert(not fight["hy_fighter_cancel_allowed"](6, jab, "special", false), "unconfirmed active cancel must fail")
assert(fight["hy_fighter_cancel_allowed"](10, jab, "special", false), "authored recovery cancel must pass")
assert(not fight["hy_fighter_cancel_allowed"](10, jab, "super", false), "undeclared cancel route must fail")

assert(fight["hy_fighter_guard_covers"]("low", "crouching"), "crouch guard must cover low")
assert(not fight["hy_fighter_guard_covers"]("low", "standing"), "standing guard must not cover low")
assert(fight["hy_fighter_guard_covers"]("overhead", "standing"), "standing guard must cover overhead")
assert(not fight["hy_fighter_guard_covers"]("throw", "standing"), "throws must bypass ordinary guard")

assert(fight["hy_fighter_combo_scale_percent"](0) == 100, "first hit keeps full damage")
assert(fight["hy_fighter_combo_scale_percent"](1) == 80, "second hit scales to 80 percent")
assert(fight["hy_fighter_combo_scale_percent"](3) == 50, "fourth hit scales to 50 percent")
assert(fight["hy_fighter_combo_scale_percent"](9) == 30, "long combos reach a stable floor")

make hitbox := [0, 0, 34, 40]
make hurtbox := [-10, 0, 10, 60]
assert(fight["hy_fighter_rect_valid"](hitbox), "valid local hitbox must pass")
assert(fight["hy_fighter_rect_overlaps"]([0, 0, 10, 10], [9, 9, 20, 20]), "overlapping AABBs must contact")
assert(not fight["hy_fighter_rect_overlaps"]([0, 0, 10, 10], [10, 0, 20, 10]), "touching edges must not contact")
assert(fight["hy_fighter_rect_to_world"](100, 100, -1, hitbox) == [66, 100, 100, 140], "left-facing hitbox must mirror around its origin")
assert(fight["hy_fighter_contact_confirmed"](5, jab, 100, 100, 1, hitbox, 130, 100, -1, hurtbox), "active overlapping hitbox must confirm")
assert(not fight["hy_fighter_contact_confirmed"](4, jab, 100, 100, 1, hitbox, 130, 100, -1, hurtbox), "startup frame must not confirm a hit")

make clean_hit := fight["hy_fighter_resolve_attack"](jab, 500, 500, "none", 0, true)
assert(clean_hit[0] == "hit" and clean_hit[1] == 410 and clean_hit[2] == 90, "unblocked hit must apply full damage")
assert(clean_hit[3] == 14 and clean_hit[4] == 0 and clean_hit[5] == 42, "hit must return hitstun and meter gain")
make scaled_hit := fight["hy_fighter_resolve_attack"](jab, 500, 500, "none", 3, true)
assert(scaled_hit[2] == 45, "combo scaling must be integer deterministic")
make blocked_hit := fight["hy_fighter_resolve_attack"](jab, 500, 500, "standing", 0, true)
assert(blocked_hit[0] == "block" and blocked_hit[1] == 492 and blocked_hit[4] == 9, "guard must apply chip and blockstun")
assert(blocked_hit[5] == 21, "blocked attack grants reduced meter")
make missed_hit := fight["hy_fighter_resolve_attack"](jab, 500, 500, "none", 0, false)
assert(missed_hit[0] == "miss" and missed_hit[1] == 500, "unconfirmed contact must not alter health")

assert(fight["hy_fighter_move_affordable"](super, 300), "meter cost must be affordable at exact boundary")
assert(not fight["hy_fighter_move_affordable"](super, 299), "insufficient meter must reject the move")
assert(fight["hy_fighter_pay_move"](super, 300) == [true, 0], "special move meter cost must be paid atomically")
assert(fight["hy_fighter_pay_move"](super, 299) == [false, 299], "failed meter payment must not alter the balance")
assert(fight["hy_fighter_meter_after_event"](980, 1000, 80) == 1000, "meter must clamp to its maximum")
assert(fight["hy_fighter_meter_after_event"](10, 1000, -50) == 0, "meter must clamp to zero")

assert(fight["hy_fighter_input_buffer_fresh"](100, 106, 8), "input inside buffer window must be accepted")
assert(not fight["hy_fighter_input_buffer_fresh"](97, 106, 8), "expired input must be rejected")
assert(not fight["hy_fighter_input_buffer_fresh"](107, 106, 8), "future input must be rejected")

assert(fight["hy_fighter_stage_clamp"](-20, 0, 640, 16) == 16, "fighter must remain inside left stage edge")
assert(fight["hy_fighter_stage_clamp"](700, 0, 640, 16) == 624, "fighter must remain inside right stage edge")
assert(fight["hy_fighter_round_outcome"](0, 400, 1200) == "second_wins", "knockout must end the round")
assert(fight["hy_fighter_round_outcome"](300, 200, 0) == "first_wins", "timer expiry must use remaining health")
assert(fight["hy_fighter_round_outcome"](200, 200, 0) == "draw", "equal health at timeout must draw")

assert(art["hy_pixel_scale_valid"](1280, 720), "720p must use exact 2x pixel scaling")
assert(art["hy_pixel_scale_valid"](1920, 1080), "1080p must use exact 3x pixel scaling")
assert(not art["hy_pixel_scale_valid"](1366, 768), "non-integer presentation scale must be rejected")
assert(size(art["hy_stage_layers"]()) == 5, "arena must preserve five ordered depth layers")
assert(size(art["hy_fighter_hud_layout"]()) == 5, "HUD must remain limited to five fight-critical panels")
assert(art["hy_hud_layout_valid"](), "all HUD panels must fit the logical widescreen canvas")
assert(art["hy_presentation_valid"](1920, 1080), "canonical widescreen presentation profile must validate")
emit "HOPE_YOU_RISE_FIGHTER_V1:PASS"
"""


class HopeYouRiseFighterTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE,
            "tests/hope_you_rise_fighter.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_fighter_contract(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        self.assertEqual(treewalk, ["HOPE_YOU_RISE_FIGHTER_V1:PASS"])
        self.assertEqual(vm, treewalk)


if __name__ == "__main__":
    unittest.main()
