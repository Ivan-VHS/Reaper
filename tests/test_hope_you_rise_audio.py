from __future__ import annotations
import unittest
from reaper.runtime import Interpreter

SOURCE = r'''
import "../applications/hope_you_rise/audio_policy.rpr" as audio
make music := ["music", 1.0, 18000.0, 25.0, 0.08, 0.85, 2.0, 0.0, 0.0, 0.0, 0.0, 0.75]
make sfx := ["sfx", 1.0, 15000.0, 80.0, 0.18, 0.8, 3.0, 45.0, 0.25, 0.2, 0.25, 0.72]
make voice := ["voice", 1.0, 12000.0, 100.0, 0.0, 0.9, 1.0, 0.0, 0.0, 0.0, 0.0, 0.75]
make ambience := ["ambience", 0.8, 9000.0, 30.0, 0.05, 0.9, 1.5, 40.0, 0.2, 0.15, 0.3, 0.82]
make ui := ["ui", 0.9, 16000.0, 120.0, 0.02, 0.85, 2.0, 0.0, 0.0, 0.0, 0.0, 0.75]
make buses := [music, sfx, voice, ambience, ui]
make scene := [audio["HYR_AUDIO_SCHEMA"], 5, 60, 64, 256, 1.0, buses]
assert(audio["hyr_audio_scene_valid"](scene), "complete low-latency scene must validate")
assert(audio["hyr_audio_profile_rate"](1) == 22050, "arcade profile rate must be stable")
assert(audio["hyr_audio_profile_channels"](6) == 6, "modern console profile must preserve 5.1")
assert(not audio["hyr_audio_profile_valid"](99), "unknown platform profile must fail")
make asset := [42, 3]
make entity := [7, 1]
make play := [audio["HYR_AUDIO_COMMAND_SCHEMA"], 1, "play", 1, asset, 1.0, -0.25, 1.0, 120, 0]
make stop := [audio["HYR_AUDIO_COMMAND_SCHEMA"], 2, "stop", 9]
make stop_all := [audio["HYR_AUDIO_COMMAND_SCHEMA"], 3, "stop_all"]
assert(audio["hyr_audio_command_valid"](play, 5), "play command must validate")
assert(audio["hyr_audio_command_valid"](stop, 5), "stop command must validate")
assert(audio["hyr_audio_command_valid"](stop_all, 5), "stop-all command must validate")
assert(not audio["hyr_audio_command_valid"]([audio["HYR_AUDIO_COMMAND_SCHEMA"], 4, "play", 1, asset, 9.0, 0.0, 1.0, 120, 0], 5), "out-of-range gain must fail")
assert(not audio["hyr_audio_command_valid"]([audio["HYR_AUDIO_COMMAND_SCHEMA"], 4, "play", 1, asset, 1.0, 0.0, 0.1, 120, 0], 5), "out-of-range pitch must fail")
assert(audio["hyr_audio_command_batch_valid"]([play, stop, stop_all], 5, 0, 16), "monotonic command batch must pass")
assert(not audio["hyr_audio_command_batch_valid"]([stop, play], 5, 0, 16), "replayed or decreasing command sequence must fail")
make event := [audio["HYR_AUDIO_EVENT_SCHEMA"], 12, 4, entity, asset, 800, -250, 0, 1]
assert(audio["hyr_audio_event_valid"](event), "validated combat audio cue must pass")
assert(not audio["hyr_audio_event_valid"]([audio["HYR_AUDIO_EVENT_SCHEMA"], 12, 4, entity, asset, 1200, -250, 0, 1]), "out-of-range cue volume must fail")
assert(audio["hyr_audio_dispatch_allowed"](play, ["audio.stream.submit"], 5), "host capability must authorize request admission")
assert(not audio["hyr_audio_dispatch_allowed"](play, [], 5), "policy must not manufacture host capability")
make invalid_wet := ["sfx", 1.0, 15000.0, 80.0, 0.18, 0.8, 3.0, 45.0, 0.25, 0.8, 0.4, 0.72]
assert(not audio["hyr_audio_bus_valid"](invalid_wet, 5), "combined wet mix above unity must fail")
emit "HOPE_YOU_RISE_AUDIO_V1:PASS"
'''

class HopeYouRiseAudioPolicyTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE, "tests/hope_you_rise_audio.rpr", engine=engine
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_audio_contract(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        self.assertEqual(treewalk, ["HOPE_YOU_RISE_AUDIO_V1:PASS"])
        self.assertEqual(vm, treewalk)

if __name__ == "__main__":
    unittest.main()
