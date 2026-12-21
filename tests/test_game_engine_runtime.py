from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


SOURCE = "import \"../stdlib/game_engine.rpr\" as game\n\nmake create := [\"dak.game-engine-command.v1\", 41, 1, 0, \"entity.create\", nothing, []]\nmake transform := [\"dak.game-engine-command.v1\", 41, 2, 1, \"transform.set\", [3, 2], [65536, 131072, 0, 65536, 65536]]\nmake velocity := [\"dak.game-engine-command.v1\", 41, 3, 1, \"velocity.set\", [3, 2], [65536, -65536]]\nmake sprite := [\"dak.game-engine-command.v1\", 41, 4, 1, \"sprite.set\", [3, 2], [9001, 4294967295, 0]]\nmake audio := [\"dak.game-engine-command.v1\", 41, 5, 2, \"audio.emit\", [3, 2], [9002, 800, -100, true]]\n\nassert(game[\"game_engine_command_valid\"](create, 41), \"entity creation is valid\")\nassert(game[\"game_engine_command_valid\"](transform, 41), \"transform is valid\")\nassert(game[\"game_engine_command_valid\"](velocity, 41), \"velocity is valid\")\nassert(game[\"game_engine_command_valid\"](sprite, 41), \"sprite intent is valid\")\nassert(game[\"game_engine_command_valid\"](audio, 41), \"audio intent is valid\")\nassert(game[\"game_engine_command_batch_valid\"]([create, transform, velocity, sprite, audio], 41, 0, 0), \"ordered batch is valid\")\n\nassert(not game[\"game_engine_command_valid\"](transform, 42), \"cross-world command is rejected\")\nassert(not game[\"game_engine_command_valid\"](transform, 0), \"invalid expected world generation is rejected\")\nassert(not game[\"game_engine_command_valid\"]([\"dak.game-engine-command.v1\", 0, 1, 0, \"entity.create\", nothing, []], 41), \"zero world generation is rejected\")\nassert(not game[\"game_engine_command_valid\"]([\"dak.game-engine-command.v1\", 41, 0, 0, \"entity.create\", nothing, []], 41), \"zero sequence is rejected\")\nassert(not game[\"game_engine_command_valid\"]([\"dak.game-engine-command.v1\", 41, 1, 0, \"unknown.op\", nothing, []], 41), \"unknown operation is rejected\")\nassert(not game[\"game_engine_command_valid\"]([\"dak.game-engine-command.v1\", 41, 1, 0, \"transform.set\", [3, 2], [65536.5, 0, 0, 65536, 65536]], 41), \"fractional fixed point is rejected\")\nassert(not game[\"game_engine_command_valid\"]([\"dak.game-engine-command.v1\", 41, 1, 0, \"transform.set\", [3, 2], [2147483648, 0, 0, 65536, 65536]], 41), \"Q16.16 overflow is rejected\")\nassert(not game[\"game_engine_command_valid\"]([\"dak.game-engine-command.v1\", 41, 1, 0, \"sprite.set\", [3, 2], [0, 0, 0]], 41), \"zero asset identity is rejected\")\nassert(not game[\"game_engine_command_valid\"]([\"dak.game-engine-command.v1\", 41, 1, 0, \"audio.emit\", [3, 2], [1, 1001, 0, true]], 41), \"audio volume is bounded\")\nassert(not game[\"game_engine_command_valid\"]([\"dak.game-engine-command.v1\", 41, 1, 0, \"audio.emit\", [3, 2], [1, 100, 1001, false]], 41), \"audio pan is bounded\")\n\nassert(not game[\"game_engine_command_batch_valid\"]([create, transform], 41, 2, 0), \"replayed sequence is rejected\")\nassert(not game[\"game_engine_command_batch_valid\"]([transform, create], 41, 0, 0), \"decreasing sequence is rejected\")\nassert(not game[\"game_engine_command_batch_valid\"]([create, [\"dak.game-engine-command.v1\", 41, 2, 0, \"entity.destroy\", [3, 2], []]], 41, 0, 1), \"tick regression is rejected\")\nassert(game[\"game_engine_world_generation_advance\"](41, 42), \"world generation advances\")\nassert(not game[\"game_engine_world_generation_advance\"](41, 41), \"world generation cannot be reused\")\nassert(game[\"game_engine_profile_valid\"](60, 4, 8, 250000000), \"bounded profile is valid\")\nassert(not game[\"game_engine_profile_valid\"](0, 4, 8, 250000000), \"zero tick rate is invalid\")\nassert(not game[\"game_engine_profile_valid\"](60, 17, 32, 250000000), \"substep limit is enforced\")\nassert(not game[\"game_engine_profile_valid\"](60, 4, 3, 250000000), \"backlog cannot be lower than max substeps\")\nassert(game[\"game_engine_advance_admissible\"](60, 16666667, 250000000, 0, 8), \"ordinary frame advance is admissible\")\nassert(not game[\"game_engine_advance_admissible\"](60, 250000001, 250000000, 0, 8), \"oversized frame delta is rejected\")\nemit \"REAPER_GAME_ENGINE_POLICY_V1:PASS\"\n"


class GameEngineRuntimePolicyTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE,
            "tests/game_engine_runtime_policy.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_game_engine_policy_contract(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        self.assertEqual(treewalk, ["REAPER_GAME_ENGINE_POLICY_V1:PASS"])
        self.assertEqual(vm, treewalk)


if __name__ == "__main__":
    unittest.main()
