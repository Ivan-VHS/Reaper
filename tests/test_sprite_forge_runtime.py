from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


SOURCE = """
import "../stdlib/game_sprite_forge.rpr" as sprites

make reference := ["reference.hero", 64, 64, 256, "rgba8"]
make source_a := ["imported.enemy", 512, 256, 2048, "rgba8"]
make source_b := ["imported.item", 48, 64, 192, "rgba8"]
make options := [128, 128, "contain", "bilinear", 850]
make request := ["reaper.sprite-forge.v1", [reference], [source_a, source_b], options]

assert(sprites["sprite_forge_image_valid"](reference), "RGBA8 reference descriptor is valid")
assert(sprites["sprite_forge_request_valid"](request), "one-tap batch request is valid")
assert(sprites["sprite_forge_options_valid"]([1, 1, "cover", "nearest", 0]), "minimum canvas is valid")
assert(not sprites["sprite_forge_options_valid"]([0, 1, "contain", "nearest", 500]), "zero width is rejected")
assert(not sprites["sprite_forge_options_valid"]([128, 128, "stretch", "nearest", 500]), "unknown fit mode is rejected")
assert(not sprites["sprite_forge_options_valid"]([128, 128, "contain", "cubic", 500]), "unknown filter is rejected")
assert(not sprites["sprite_forge_options_valid"]([128, 128, "contain", "nearest", 1001]), "style strength is bounded")
assert(not sprites["sprite_forge_image_valid"](["broken", 64, 64, 128, "rgba8"]), "short stride is rejected")
assert(not sprites["sprite_forge_image_valid"](["broken", 64, 64, 256, "png"]), "un-decoded format is rejected")
assert(not sprites["sprite_forge_images_valid"]([], 1, 32), "empty reference set is rejected")
assert(not sprites["sprite_forge_images_valid"]([reference], 1, 0), "invalid bounds are rejected")
assert(not sprites["sprite_forge_request_valid"](["wrong.schema", [reference], [source_a], options]), "schema mismatch is rejected")
assert(not sprites["sprite_forge_request_valid"](["reaper.sprite-forge.v1", [], [source_a], options]), "request requires a reference image")

make command := sprites["sprite_forge_engine_command"](41, 8, 3, [5, 2], 9001, 4294967295, 4)
assert(sprites["sprite_forge_engine_command_valid"](command, 41), "forged asset can be assigned using sprite.set")
assert(not sprites["sprite_forge_engine_command_valid"](command, 42), "cross-world sprite command is rejected")
assert(size(sprites["sprite_forge_engine_command"](41, 8, 3, [5, 2], 0, 4294967295, 4)) == 0, "zero asset id is rejected")
emit "REAPER_SPRITE_FORGE_POLICY_V1:PASS"
"""


class SpriteForgePolicyTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE,
            "tests/sprite_forge_policy.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_sprite_forge_policy(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        self.assertEqual(treewalk, ["REAPER_SPRITE_FORGE_POLICY_V1:PASS"])
        self.assertEqual(vm, treewalk)


if __name__ == "__main__":
    unittest.main()
