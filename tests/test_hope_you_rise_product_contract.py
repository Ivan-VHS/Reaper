from __future__ import annotations

import json
import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "applications" / "hope_you_rise"
HYR = ROOT / "hyr"


class HopeYouRiseProductContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.manifest = json.loads((APP / "manifest.v1.json").read_text(encoding="utf-8"))
        cls.contract = json.loads((APP / "application.contract.json").read_text(encoding="utf-8"))
        cls.audio_policy = (APP / "audio_policy.rpr").read_text(encoding="utf-8")
        cls.audio_header = (HYR / "include" / "hyr" / "audio.h").read_text(encoding="utf-8")
        cls.audio_source = (HYR / "src" / "audio.c").read_text(encoding="utf-8")
        cls.sdl_header = (HYR / "include" / "hyr" / "hyr_sdl.h").read_text(encoding="utf-8")
        cls.sdl_source = (HYR / "src" / "sdl_host.c").read_text(encoding="utf-8")
        cls.cmake = (HYR / "CMakeLists.txt").read_text(encoding="utf-8")

    def test_manifest_has_one_explicit_user_space_owner(self) -> None:
        self.assertEqual(self.manifest["id"], "hope-you-rise")
        self.assertEqual(self.manifest["name"], "HopeYouRise")
        self.assertEqual(self.manifest["policy_owner"], "reaper")
        self.assertEqual(self.manifest["host_owner"], "Duck")
        self.assertEqual(self.manifest["runtime_boundary"], "unprivileged-user-space")
        self.assertFalse(self.manifest["kernel_loading"])
        self.assertFalse(self.manifest["automatic_execution"])

    def test_all_declared_product_paths_exist(self) -> None:
        for component in self.manifest["components"]:
            with self.subTest(component=component["id"]):
                self.assertTrue((APP / component["path"]).resolve().exists())

        for relative_path in self.contract["source_files"]:
            with self.subTest(source=relative_path):
                self.assertTrue((APP / relative_path).resolve().is_file())

        for section in ("native_implementation", "presentation_implementation"):
            for key in ("header", "source", "test"):
                path = self.contract[section][key]
                with self.subTest(section=section, path=path):
                    self.assertTrue((ROOT / path).is_file())

        audio = self.contract["native_audio_implementation"]
        for key in ("header", "source", "test"):
            with self.subTest(section="native_audio_implementation", key=key):
                self.assertTrue((APP / audio[key]).resolve().is_file())

    def test_audio_policy_matches_the_native_abi(self) -> None:
        self.assertRegex(self.audio_policy, r"HYR_AUDIO_MAX_VOICES\s*:=\s*64")
        self.assertRegex(self.audio_policy, r"HYR_AUDIO_MAX_COMMANDS\s*:=\s*256")
        self.assertEqual(self.manifest["audio"]["library"], "hyr_audio")
        self.assertEqual(self.manifest["audio"]["maximum_voices"], 64)
        self.assertEqual(self.manifest["audio"]["buses"], 8)
        self.assertEqual(self.manifest["audio"]["output_format"], "interleaved-f32-stereo")

        audio = self.contract["native_audio_implementation"]
        self.assertEqual(audio["maximum_voices"], 64)
        self.assertEqual(audio["buses"], 8)
        self.assertEqual(audio["output_format"], "interleaved-f32-stereo")
        for symbol in (
            "hyr_audio_init", "hyr_audio_play", "hyr_audio_stop",
            "hyr_audio_voice_set", "hyr_audio_bus_set",
            "hyr_audio_profile_set", "hyr_audio_render_f32",
            "hyr_audio_stats_snapshot",
        ):
            with self.subTest(symbol=symbol):
                self.assertIn(symbol, self.audio_header)
                self.assertIn(symbol, self.audio_source)

    def test_sdl_host_uses_only_the_canonical_float32_engine(self) -> None:
        self.assertIn('#include "hyr/audio.h"', self.sdl_header)
        self.assertIn("HyrAudioEngine *audio_engine", self.sdl_header)
        self.assertIn("HyrAudioEngine *engine", self.sdl_header)
        self.assertIn("AUDIO_F32SYS", self.sdl_source)
        self.assertIn("hyr_audio_render_f32", self.sdl_source)
        for stale_symbol in ("HyrAudioMixer", "hyr_audio_mix_i16", "audio_mixer"):
            with self.subTest(stale_symbol=stale_symbol):
                self.assertNotIn(stale_symbol, self.sdl_header)
                self.assertNotIn(stale_symbol, self.sdl_source)

        shim = (HYR / "include" / "hyr" / "hyr_audio.h").read_text(encoding="utf-8")
        self.assertIn('#include "hyr/audio.h"', shim)
        self.assertNotIn("HyrAudioMixer", shim)
        self.assertNotIn("hyr_audio_mixer_init", shim)

    def test_standalone_build_has_unique_targets_and_full_regression_set(self) -> None:
        targets = re.findall(
            r"^\s*add_(?:library|executable)\s*\(\s*([^\s)]+)",
            self.cmake,
            re.MULTILINE,
        )
        self.assertTrue(targets)
        self.assertEqual(len(targets), len(set(targets)))

        for source in (
            "src/hyr.c", "src/render.c", "src/render_plus.c",
            "src/animation.c", "src/collision.c", "src/physics.c",
            "src/rollback.c", "src/scene.c", "src/techniques.c",
            "src/texture_import.c", "src/audio.c",
        ):
            with self.subTest(source=source):
                self.assertIn(source, self.cmake)

        for test_target in (
            "hyr-tests", "hyr-audio-tests", "hyr-render-plus-tests",
            "hyr-services-tests", "hyr-systems-tests",
            "hyr-texture-tests", "hyr-techniques-tests",
        ):
            with self.subTest(test_target=test_target):
                self.assertIn(test_target, self.cmake)

    def test_release_contract_does_not_claim_unqualified_backends(self) -> None:
        pending = self.contract["pending"]
        self.assertTrue(any("qualified cross-platform GPU backend" in item for item in pending))
        self.assertTrue(any("Duck PCM device provider" in item for item in pending))
        self.assertEqual(self.contract["maturity"], "foundation")


if __name__ == "__main__":
    unittest.main()
