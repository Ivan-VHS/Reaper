from __future__ import annotations
import unittest
from reaper.retro import CHIP8_HEIGHT, CHIP8_MAX_ROM_SIZE, CHIP8_PIXELS, CHIP8_WIDTH, SYSTEMS, RetroError, RetroLibrary
from reaper.retro_studio import KEY_MAP

class RetroHostTests(unittest.TestCase):
    def test_display_limits(self):
        self.assertEqual((CHIP8_WIDTH,CHIP8_HEIGHT,CHIP8_PIXELS),(64,32,2048))
        self.assertEqual(CHIP8_MAX_ROM_SIZE,3584)
    def test_platform_states_are_explicit(self):
        ids=[x["id"] for x in SYSTEMS]
        self.assertEqual(len(ids),len(set(ids)))
        self.assertEqual([x["id"] for x in SYSTEMS if x["state"]=="ready"],["chip8"])
        self.assertTrue(all(x["state"] in {"ready","planned","external"} for x in SYSTEMS))
    def test_keypad_mapping_is_one_to_one(self):
        self.assertEqual(len(KEY_MAP),16)
        self.assertEqual(set(KEY_MAP.values()),set(range(16)))
    def test_missing_library_fails_closed(self):
        with self.assertRaises(RetroError):
            RetroLibrary("/definitely/not/a/reaper-retro-library.so")

if __name__=="__main__":
    unittest.main()
