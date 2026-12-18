from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


CONTRACT_SOURCE = "import \"../backend/game_forge.rpr\" as game\nmake catalog := game[\"game_forge_catalog\"]()\nassert(game[\"game_forge_validate\"](), \"canonical Game Forge registry must validate\")\nassert(size(catalog) == 25, \"registry must contain 25 stable subsystems\")\nmake order_a := game[\"game_forge_dependency_order\"](catalog)\nmake order_b := game[\"game_forge_dependency_order\"](catalog)\nassert(order_a == order_b, \"dependency order must be deterministic\")\nassert(size(order_a) == 25, \"every subsystem must be ordered\")\nassert(game[\"game_forge_find_in\"](catalog, \"game.physics.world\") != nothing, \"physics contract must be discoverable\")\nassert(game[\"game_forge_find_in\"](catalog, \"RPR-GF-024\") != nothing, \"launch contract must be discoverable\")\nassert(game[\"game_forge_find_in\"](catalog, \"RPR-GF-025\") != nothing, \"HopeYouRise combat contract must be discoverable\")\\nassert(game[\"game_forge_profile_valid\"](1, 1, 1, 1, 1), \"minimum profile boundary must pass\")\nassert(game[\"game_forge_profile_valid\"](1000, 1048576, 65536, 65536, 1048576), \"maximum profile boundary must pass\")\nassert(not game[\"game_forge_profile_valid\"](0, 1, 1, 1, 1), \"zero tick rate must fail\")\nassert(not game[\"game_forge_profile_valid\"](1001, 1, 1, 1, 1), \"tick-rate ceiling must be enforced\")\nassert(not game[\"game_forge_profile_valid\"](120, 1048577, 1, 1, 1), \"entity ceiling must be enforced\")\nassert(not game[\"game_forge_profile_valid\"](120, 1, 65537, 1, 1), \"component ceiling must be enforced\")\nassert(not game[\"game_forge_profile_valid\"](120, 1, 1, 65537, 1), \"input capacity ceiling must be enforced\")\nassert(not game[\"game_forge_profile_valid\"](120, 1, 1, 1, 1048577), \"packet ceiling must be enforced\")\nassert(not game[\"game_forge_profile_valid\"](true, 1, 1, 1, 1), \"boolean is not a numeric tick rate\")\nassert(not game[\"game_forge_profile_valid\"](120.5, 1, 1, 1, 1), \"fractional tick rate must fail\")\nassert(game[\"game_forge_tick_budget_valid\"](120, 8333), \"largest whole-microsecond 120 Hz budget must pass\")\nassert(not game[\"game_forge_tick_budget_valid\"](120, 8334), \"budget beyond one tick must fail\")\nassert(not game[\"game_forge_tick_budget_valid\"](0, 1), \"invalid tick rate must fail\")\nassert(not game[\"game_forge_tick_budget_valid\"](120, 0), \"zero work budget must fail\")\nassert(game[\"game_forge_sequence_accept\"](0, 1), \"first increasing sequence must pass\")\nassert(game[\"game_forge_sequence_accept\"](9, 10), \"increasing sequence must pass\")\nassert(not game[\"game_forge_sequence_accept\"](10, 10), \"duplicate sequence must fail\")\nassert(not game[\"game_forge_sequence_accept\"](10, 9), \"decreasing sequence must fail\")\nassert(not game[\"game_forge_sequence_accept\"](-1, 0), \"negative sequence must fail\")\nassert(not game[\"game_forge_sequence_accept\"](1, 1.5), \"fractional sequence must fail\")\nassert(not game[\"game_forge_sequence_accept\"](true, 2), \"boolean sequence must fail\")\nemit \"game-forge:25\"\n"
GRAPH_TEST_SOURCE = "import \"../backend/game_forge.rpr\" as game\nmake alpha := [\"RPR-GF-T01\", \"game.alpha\", \"Alpha\", \"world\", \"reaper\", \"reaper\", \"specified\", \"test\", [], [\"effect.alpha\"], [\"test/evidence\"]]\nmake beta := [\"RPR-GF-T02\", \"game.beta\", \"Beta\", \"world\", \"reaper\", \"reaper\", \"specified\", \"test\", [\"game.alpha\"], [\"effect.beta\"], [\"test/evidence\"]]\nassert(game[\"game_forge_validate_catalog\"]([alpha, beta]), \"valid dependency pair must pass\")\nmake duplicate_id := [\"RPR-GF-T01\", \"game.gamma\", \"Gamma\", \"world\", \"reaper\", \"reaper\", \"specified\", \"test\", [], [\"effect.gamma\"], [\"test/evidence\"]]\nassert(not game[\"game_forge_validate_catalog\"]([alpha, duplicate_id]), \"duplicate IDs must fail\")\nmake duplicate_module := [\"RPR-GF-T03\", \"game.alpha\", \"Gamma\", \"world\", \"reaper\", \"reaper\", \"specified\", \"test\", [], [\"effect.gamma\"], [\"test/evidence\"]]\nassert(not game[\"game_forge_validate_catalog\"]([alpha, duplicate_module]), \"duplicate modules must fail\")\nmake unresolved := [\"RPR-GF-T04\", \"game.unresolved\", \"Unresolved\", \"world\", \"reaper\", \"reaper\", \"specified\", \"test\", [\"game.missing\"], [\"effect.x\"], [\"test/evidence\"]]\nassert(not game[\"game_forge_validate_catalog\"]([unresolved]), \"unresolved dependencies must fail\")\nmake self_edge := [\"RPR-GF-T05\", \"game.self\", \"Self\", \"world\", \"reaper\", \"reaper\", \"specified\", \"test\", [\"game.self\"], [\"effect.x\"], [\"test/evidence\"]]\nassert(not game[\"game_forge_validate_catalog\"]([self_edge]), \"self-dependencies must fail\")\nmake cycle_a := [\"RPR-GF-T06\", \"game.cycle_a\", \"Cycle A\", \"world\", \"reaper\", \"reaper\", \"specified\", \"test\", [\"game.cycle_b\"], [\"effect.a\"], [\"test/evidence\"]]\nmake cycle_b := [\"RPR-GF-T07\", \"game.cycle_b\", \"Cycle B\", \"world\", \"reaper\", \"reaper\", \"specified\", \"test\", [\"game.cycle_a\"], [\"effect.b\"], [\"test/evidence\"]]\nassert(not game[\"game_forge_validate_catalog\"]([cycle_a, cycle_b]), \"dependency cycles must fail\")\nmake duplicate_dependency := [\"RPR-GF-T08\", \"game.duplicate_dependency\", \"Duplicate dependency\", \"world\", \"reaper\", \"reaper\", \"specified\", \"test\", [\"game.alpha\", \"game.alpha\"], [\"effect.x\"], [\"test/evidence\"]]\nassert(not game[\"game_forge_validate_catalog\"]([alpha, duplicate_dependency]), \"duplicate dependencies must fail\")\nmake bad_owner := [\"RPR-GF-T09\", \"game.bad_owner\", \"Bad owner\", \"world\", \"platform-host\", \"platform-host\", \"specified\", \"test\", [], [\"effect.x\"], [\"test/evidence\"]]\nassert(not game[\"game_forge_validate_catalog\"]([bad_owner]), \"Reaper must own the language-facing contract\")\nmake bad_status := [\"RPR-GF-T10\", \"game.bad_status\", \"Bad status\", \"world\", \"reaper\", \"reaper\", \"implemented\", \"test\", [], [\"effect.x\"], [\"test/evidence\"]]\nassert(not game[\"game_forge_validate_catalog\"]([bad_status]), \"unknown maturity states must fail\")\nmake duplicate_effect := [\"RPR-GF-T11\", \"game.duplicate_effect\", \"Duplicate effect\", \"world\", \"reaper\", \"reaper\", \"specified\", \"test\", [], [\"effect.x\", \"effect.x\"], [\"test/evidence\"]]\nassert(not game[\"game_forge_validate_catalog\"]([duplicate_effect]), \"duplicate effect declarations must fail\")\nmake missing_evidence := [\"RPR-GF-T12\", \"game.missing_evidence\", \"Missing evidence\", \"world\", \"reaper\", \"reaper\", \"specified\", \"test\", [], [\"effect.x\"], []]\nassert(not game[\"game_forge_validate_catalog\"]([missing_evidence]), \"evidence list must not be empty\")\nemit \"game-forge-graph:PASS\"\n"


class GameForgeContractTests(unittest.TestCase):
    def _run(self, source: str, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            source,
            "tests/game_forge_contract.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_profile_and_sequence_contract(self) -> None:
        observed = {
            engine: self._run(CONTRACT_SOURCE, engine)
            for engine in ("treewalk", "vm")
        }
        self.assertEqual(observed["treewalk"], ["game-forge:25"])
        self.assertEqual(observed["vm"], observed["treewalk"])

    def test_treewalk_and_vm_reject_invalid_graphs_and_records(self) -> None:
        observed = {
            engine: self._run(GRAPH_TEST_SOURCE, engine)
            for engine in ("treewalk", "vm")
        }
        self.assertEqual(observed["treewalk"], ["game-forge-graph:PASS"])
        self.assertEqual(observed["vm"], observed["treewalk"])


if __name__ == "__main__":
    unittest.main()
