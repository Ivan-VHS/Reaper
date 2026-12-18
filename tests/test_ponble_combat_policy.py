from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


SOURCE = """import "../stdlib/ponble_combat.rpr" as ponble

make valid_plan := ["P", "K", "G", "F", "D", "R"]
make too_long_plan := ["P", "P", "P", "P", "P", "P", "P", "P", "P", "P", "P"]
make comeback_route := ["P", "K", "G", "D", "R"]

assert(ponble["ponble_plan_valid"](valid_plan), "all six declared actions are accepted")
assert(ponble["ponble_plan_valid"]([]), "an empty plan remains a valid neutral plan")
assert(not ponble["ponble_plan_valid"](["P", "X"]), "unknown input is rejected")
assert(not ponble["ponble_plan_valid"](too_long_plan), "more than ten raw inputs are rejected")

assert(ponble["ponble_action_cost"]("D") == 22, "Dodge costs 22 stamina")
assert(ponble["ponble_action_cost"]("R") == 20, "Parry costs 20 stamina")
assert(ponble["ponble_action_cost"]("F") == 14, "Fake-Out costs 14 stamina")
assert(ponble["ponble_action_admissible"]("D", 22), "Dodge is admitted at exact cost")
assert(not ponble["ponble_action_admissible"]("D", 21), "Dodge is denied below cost")
assert(not ponble["ponble_action_admissible"]("X", 100), "unknown actions are denied")

assert(ponble["ponble_guard_recover"](90) == 100, "Guard recovery is capped at 100")
assert(ponble["ponble_neutral_recover"](90) == 94, "neutral recovery restores four")
assert(ponble["ponble_parry_counter_damage"](400, false) == 80, "Parry counter uses one fifth of incoming damage")
assert(ponble["ponble_parry_counter_damage"](100, false) == 55, "Parry counter has a floor of 55")
assert(ponble["ponble_parry_counter_damage"](100, true) == 71, "Ren receives the 30 percent counter bonus")

assert(ponble["ponble_perfect_guard_allowed"]("G", 580, false), "Perfect Guard opens at 580 ms")
assert(ponble["ponble_perfect_guard_allowed"]("R", 780, false), "Perfect Guard includes the final cell boundary")
assert(not ponble["ponble_perfect_guard_allowed"]("G", 579, false), "Perfect Guard rejects early timing")
assert(not ponble["ponble_perfect_guard_allowed"]("G", 781, false), "Perfect Guard rejects late timing")
assert(not ponble["ponble_perfect_guard_allowed"]("P", 650, false), "attacks cannot prime Perfect Guard")
assert(not ponble["ponble_perfect_guard_allowed"]("R", 650, true), "unblockable attacks bypass Perfect Guard")
assert(ponble["ponble_perfect_guard_counter"](false) == 120, "standard Perfect Guard counter is 120")
assert(ponble["ponble_perfect_guard_counter"](true) == 156, "Ren Perfect Guard counter is 156")

assert(ponble["ponble_damage_after_heat"](100, 2, false) == 70, "standard heat penalty is 15 percent per point")
assert(ponble["ponble_damage_after_heat"](100, 2, true) == 80, "Akira heat penalty is 10 percent per point")
assert(ponble["ponble_damage_after_heat"](100, 10, false) == 0, "heat damage never becomes negative")
assert(ponble["ponble_overdrive_damage"](200, 100) == 250, "full Momentum amplifies the next hit by 25 percent")
assert(ponble["ponble_overdrive_damage"](200, 99) == 200, "Overdrive requires full Momentum")

assert(ponble["ponble_finisher_allowed"](149, 1000, 7, "PKPK"), "finisher is valid below 15 percent in cell seven")
assert(ponble["ponble_finisher_allowed"](149, 1000, 8, "PKPK"), "finisher is valid in cell eight")
assert(not ponble["ponble_finisher_allowed"](150, 1000, 8, "PKPK"), "15 percent is not below the threshold")
assert(not ponble["ponble_finisher_allowed"](149, 1000, 6, "PKPK"), "finisher is limited to the last two cells")
assert(not ponble["ponble_finisher_allowed"](149, 1000, 8, "PPKK"), "finisher requires the PKPK route")

assert(ponble["ponble_desperation_ready"](349, 1000, comeback_route), "Desperation requires below 35 percent and five inputs")
assert(not ponble["ponble_desperation_ready"](350, 1000, comeback_route), "35 percent is not below the threshold")
assert(not ponble["ponble_desperation_ready"](349, 1000, ["P", "K"]), "Desperation requires five inputs")

emit "PONBLE_COMBAT_POLICY_V1:PASS"
"""


class PonbleCombatPolicyTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE,
            "tests/ponble_combat_policy.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_ponble_combat_policy(self) -> None:
        expected = ["PONBLE_COMBAT_POLICY_V1:PASS"]
        self.assertEqual(self._run("treewalk"), expected)
        self.assertEqual(self._run("vm"), expected)


if __name__ == "__main__":
    unittest.main()
