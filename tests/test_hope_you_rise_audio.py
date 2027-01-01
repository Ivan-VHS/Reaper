from __future__ import annotations

import unittest

from reaper.runtime import Interpreter

SOURCE = r'''
import "../applications/hope_you_rise/audio_policy.rpr" as audio
make valid := [audio["HYR_AUDIO_SCHEMA"], 12, 4, "sfx_play", "fighter.hit.light", "sfx", 80, 950, -125]
make invalid_bus := [audio["HYR_AUDIO_SCHEMA"], 13, 4, "sfx_play", "fighter.hit.light", "unknown", 80, 950, 0]
make invalid_gain := [audio["HYR_AUDIO_SCHEMA"], 14, 4, "sfx_play", "fighter.hit.light", "sfx", 80, 5000, 0]
assert(audio["hyr_audio_contract_valid"](), "the application must bind to the VentuSample provider contract")
assert(audio["hyr_audio_event_valid"](valid), "a bounded gameplay cue must validate")
assert(not audio["hyr_audio_event_valid"](invalid_bus), "unknown buses must fail closed")
assert(not audio["hyr_audio_event_valid"](invalid_gain), "out-of-range gain must fail closed")
assert(audio["hyr_audio_sequence_accept"](11, 12), "strictly increasing event sequence must pass")
assert(not audio["hyr_audio_sequence_accept"](12, 12), "replayed event sequence must fail")
assert(not audio["hyr_audio_sequence_accept"](12, 11), "decreasing event sequence must fail")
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

    def test_treewalk_and_vm_match_provider_contract(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        self.assertEqual(treewalk, ["HOPE_YOU_RISE_AUDIO_V1:PASS"])
        self.assertEqual(vm, treewalk)


if __name__ == "__main__":
    unittest.main()
