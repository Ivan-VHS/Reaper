from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


SOURCE = """import "../stdlib/game_sandbox_policy.rpr" as sandbox

make profile := ["reaper.game-script-sandbox/v1", 901,
    ["world.read", "world.command", "assets.request", "audio.emit"],
    1048576, 1000000, 65536, 256, 64]
make denied := ["reaper.game-script-sandbox/v1", 902,
    ["world.read", "filesystem.read"], 1048576, 1000000, 65536, 256, 64]
make duplicate := ["reaper.game-script-sandbox/v1", 903,
    ["world.read", "world.read"], 1048576, 1000000, 65536, 256, 64]

assert(sandbox["game_script_manifest_valid"](profile), "bounded profile is valid")
assert(not sandbox["game_script_manifest_valid"](denied), "unknown filesystem capability is denied")
assert(not sandbox["game_script_manifest_valid"](duplicate), "duplicate capability is denied")
assert(sandbox["game_script_has_capability"](profile, "world.command"), "declared world command capability is found")
assert(not sandbox["game_script_has_capability"](profile, "device.control"), "device control is not a script capability")
assert(sandbox["game_script_invocation_admissible"](profile, "audio.emit", 4096, 5000, 12, 4), "within-quota audio call is admitted")
assert(not sandbox["game_script_invocation_admissible"](profile, "net.send", 4096, 5000, 12, 4), "undeclared net capability is denied")
assert(not sandbox["game_script_invocation_admissible"](profile, "world.read", 2097152, 5000, 12, 4), "memory quota is enforced")
assert(not sandbox["game_script_invocation_admissible"](profile, "world.read", 4096, 1000001, 12, 4), "instruction quota is enforced")
assert(not sandbox["game_script_invocation_admissible"](profile, "world.read", 4096, 5000, 257, 4), "command quota is enforced")
assert(not sandbox["game_script_invocation_admissible"](profile, "world.read", 4096, 5000, 12, 65), "host call quota is enforced")
assert(not sandbox["game_script_profile_valid"](65536, 100, 131072, 10, 10), "stack cannot exceed memory")
emit "REAPER_GAME_SCRIPT_SANDBOX_POLICY_V1:PASS"
"""


class GameScriptSandboxPolicyTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE,
            "tests/game_script_sandbox_policy.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_capability_and_quota_policy(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        self.assertEqual(treewalk, ["REAPER_GAME_SCRIPT_SANDBOX_POLICY_V1:PASS"])
        self.assertEqual(vm, treewalk)


if __name__ == "__main__":
    unittest.main()
