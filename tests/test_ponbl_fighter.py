from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


SOURCE = """import "../stdlib/ponbl_fighter.rpr" as fighter

make left_strike := ["ponbl.fighter-action.v1", 41, 1, 100, [0, 7], "strike", 110, 1001]
make right_parry := ["ponbl.fighter-action.v1", 41, 1, 100, [1, 9], "parry", 108, 1002]
make pair := [left_strike, right_parry]

assert(fighter["ponbl_fighter_action_valid"](left_strike, 41, 1, 100), "left action is valid")
assert(fighter["ponbl_fighter_action_valid"](right_parry, 41, 1, 100), "right action is valid")
assert(fighter["ponbl_fighter_pair_valid"](pair, 41, 1, 100), "both simultaneous actions are admitted")
assert(fighter["ponbl_fighter_presentation_order"](pair, 41, 1, 100) == [1, 0], "earlier impact is presented first")

make tie_pair := [right_parry, ["ponbl.fighter-action.v1", 41, 1, 100, [0, 7], "strike", 108, 1003]]
assert(fighter["ponbl_fighter_pair_valid"](tie_pair, 41, 1, 100), "equal-impact pair is valid")
assert(fighter["ponbl_fighter_presentation_order"](tie_pair, 41, 1, 100) == [1, 0], "equal-impact presentation uses stable fighter slot, not submission order")

assert(not fighter["ponbl_fighter_pair_valid"]([left_strike], 41, 1, 100), "partial pair is rejected")
assert(not fighter["ponbl_fighter_pair_valid"]([left_strike, ["ponbl.fighter-action.v1", 41, 1, 100, [0, 8], "guard", 110, 1002]], 41, 1, 100), "same fighter cannot submit both sides")
assert(not fighter["ponbl_fighter_pair_valid"]([left_strike, ["ponbl.fighter-action.v1", 42, 1, 100, [1, 9], "parry", 108, 1002]], 41, 1, 100), "cross-match action is rejected")
assert(not fighter["ponbl_fighter_pair_valid"]([left_strike, ["ponbl.fighter-action.v1", 41, 2, 100, [1, 9], "parry", 108, 1002]], 41, 1, 100), "cross-round action is rejected")
assert(not fighter["ponbl_fighter_pair_valid"]([left_strike, ["ponbl.fighter-action.v1", 41, 1, 101, [1, 9], "parry", 108, 1002]], 41, 1, 100), "cross-tick action is rejected")
assert(not fighter["ponbl_fighter_pair_valid"]([left_strike, ["ponbl.fighter-action.v1", 41, 1, 100, [1, 9], "unknown", 108, 1002]], 41, 1, 100), "unknown action is rejected")
assert(not fighter["ponbl_fighter_pair_valid"]([left_strike, ["ponbl.fighter-action.v1", 41, 1, 100, [1, 9], "parry", 99, 1002]], 41, 1, 100), "impact cannot precede the decision tick")
assert(not fighter["ponbl_fighter_pair_valid"]([left_strike, ["ponbl.fighter-action.v1", 41, 1, 100, [1, 9], "parry", 108, 1001]], 41, 1, 100), "action IDs are unique within the pair")
assert(fighter["ponbl_fighter_presentation_order"]([left_strike], 41, 1, 100) == [], "invalid pair has no presentation order")

make telegraph := ["ponbl.fighter-cue.v1", 41, 1, 100, [0, 7], 1001, "telegraph", "vfx", 700, 1]
make collision := ["ponbl.fighter-cue.v1", 41, 1, 100, [1, 9], 1002, "collision", "lighting", 900, 2]
make cues := [telegraph, collision]
assert(fighter["ponbl_fighter_cue_valid"](telegraph, 41, 1, 100), "telegraph cue is valid")
assert(fighter["ponbl_fighter_cue_batch_valid"](cues, 41, 1, 100), "ordered cue batch is valid")
assert(fighter["ponbl_fighter_cues_match_pair"](cues, pair, 41, 1, 100), "cues reference actions in the admitted pair")
assert(fighter["ponbl_fighter_cue_batch_valid"]([], 41, 1, 100), "empty cue batch is valid")
assert(fighter["ponbl_fighter_cues_match_pair"]([], pair, 41, 1, 100), "empty cue batch remains linked to the pair")
assert(not fighter["ponbl_fighter_cues_match_pair"]([["ponbl.fighter-cue.v1", 41, 1, 100, [0, 7], 9999, "telegraph", "vfx", 700, 3]], pair, 41, 1, 100), "orphan action cue is rejected")
assert(not fighter["ponbl_fighter_cue_valid"](["ponbl.fighter-cue.v1", 41, 1, 100, [0, 7], 1001, "telegraph", "vfx", 1001, 1], 41, 1, 100), "cue intensity is bounded")
assert(not fighter["ponbl_fighter_cue_valid"](["ponbl.fighter-cue.v1", 41, 1, 100, [0, 7], 1001, "telegraph", "unknown", 700, 1], 41, 1, 100), "unknown visual channel is rejected")
assert(not fighter["ponbl_fighter_cue_valid"](["ponbl.fighter-cue.v1", 41, 1, 100, [0, 7], 1001, "unknown", "vfx", 700, 1], 41, 1, 100), "unknown visual stage is rejected")
assert(not fighter["ponbl_fighter_cue_batch_valid"]([collision, telegraph], 41, 1, 100), "out-of-order cue IDs are rejected")
assert(not fighter["ponbl_fighter_cue_batch_valid"]([telegraph, ["ponbl.fighter-cue.v1", 42, 1, 100, [1, 9], 1002, "collision", "lighting", 900, 2]], 41, 1, 100), "cross-match cue is rejected")
emit "PONBL_FIGHTER_POLICY_V1:PASS"
"""


class PonblFighterPolicyTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE,
            "tests/ponbl_fighter_policy.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_ponbl_fighter_contract(self) -> None:
        expected = ["PONBL_FIGHTER_POLICY_V1:PASS"]
        self.assertEqual(self._run("treewalk"), expected)
        self.assertEqual(self._run("vm"), expected)


if __name__ == "__main__":
    unittest.main()
