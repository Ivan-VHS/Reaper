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
        cls.sdl_header = (HYR / "include" / "hyr" / "hyr_sdl.h").read_text(encoding="utf-8")
        cls.sdl_source = (HYR / "src" / "sdl_host.c").read_text(encoding="utf-8")
        cls.cmake = (HYR / "CMakeLists.txt").read_text(encoding="utf-8")
        cls.root_cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")

    def test_manifest_has_one_explicit_user_space_owner(self) -> None:
        self.assertEqual(self.manifest["id"], "hope-you-rise")
        self.assertEqual(self.manifest["name"], "HopeYouRise")
        self.assertEqual(self.manifest["policy_owner"], "reaper")
        self.assertEqual(self.manifest["host_owner"], "Duck")
        self.assertEqual(self.manifest["runtime_boundary"], "unprivileged-user-space")
        self.assertFalse(self.manifest["kernel_loading"])
        self.assertFalse(self.manifest["automatic_execution"])

    def test_declared_paths_and_cross_repository_components_are_valid(self) -> None:
        for component in self.manifest["components"]:
            with self.subTest(component=component["id"]):
                if component["id"] == "audio-runtime":
                    self.assertEqual(component["owner"], "VentuSample")
                    self.assertNotIn("path", component)
                    self.assertEqual(component["repository"], "Ivan-VHS/VentuSample")
                    self.assertEqual(component["api_schema"], "ventusample.game-audio/v1")
                else:
                    self.assertTrue((APP / component["path"]).resolve().exists())

        for relative_path in self.contract["source_files"]:
            with self.subTest(source=relative_path):
                self.assertTrue((APP / relative_path).resolve().is_file())

        for section in ("native_implementation", "presentation_implementation"):
            for key in ("header", "source", "test"):
                path = self.contract[section][key]
                with self.subTest(section=section, path=path):
                    self.assertTrue((ROOT / path).is_file())

        provider = self.contract["native_audio_provider"]
        self.assertEqual(provider["repository"], "Ivan-VHS/VentuSample")
        self.assertEqual(provider["api_schema"], "ventusample.game-audio/v1")
        self.assertEqual(provider["header"], "include/ventusample/game_audio.h")
        self.assertEqual(provider["source"], "src/game_audio.c")
        self.assertEqual(provider["test"], "tests/test_game_audio.c")
        self.assertNotIn("native_audio_implementation", self.contract)

    def test_gameplay_audio_policy_binds_to_the_single_provider(self) -> None:
        self.assertIn('HYR_AUDIO_PROVIDER_SCHEMA := "ventusample.game-audio/v1"', self.audio_policy)
        self.assertIn("hyr_audio_contract_valid", self.audio_policy)
        self.assertRegex(self.audio_policy, r"HYR_AUDIO_MAX_VOICES\s*:=\s*64")
        self.assertRegex(self.audio_policy, r"HYR_AUDIO_MAX_COMMANDS\s*:=\s*256")
        self.assertRegex(self.audio_policy, r"HYR_AUDIO_MAX_BLOCK_FRAMES\s*:=\s*2048")

        provider = self.manifest["audio"]
        self.assertEqual(provider["repository"], "Ivan-VHS/VentuSample")
        self.assertEqual(provider["api_schema"], "ventusample.game-audio/v1")
        self.assertEqual(provider["maximum_voices"], 64)
        self.assertEqual(provider["buses"], 8)
        self.assertEqual(provider["command_capacity"], 256)
        self.assertEqual(provider["max_frames"], 2048)
        self.assertEqual(provider["device_owner"], "Duck")

    def test_hyr_and_sdl_host_do_not_own_audio_code_or_devices(self) -> None:
        for content in (self.sdl_header, self.sdl_source):
            with self.subTest(content="SDL host"):
                self.assertNotIn("HyrAudio", content)
                self.assertNotIn("SDL_Audio", content)
                self.assertNotIn("hyr_sdl_audio", content)
                self.assertNotIn("audio_device", content)
                self.assertNotIn("SDL_INIT_AUDIO", content)

        for stale_path in (
            HYR / "src" / "audio.c",
            HYR / "include" / "hyr" / "audio.h",
            HYR / "include" / "hyr" / "hyr_audio.h",
            HYR / "tests" / "test_audio.c",
            HYR / "backend" / "audio.rpr",
        ):
            with self.subTest(stale_path=stale_path):
                self.assertFalse(stale_path.exists())

    def test_standalone_build_contains_the_complete_non_audio_engine(self) -> None:
        targets = re.findall(
            r"^\s*add_(?:library|executable)\s*\\(\s*([^\s)]+)",
            self.cmake,
            re.MULTILINE,
        )
        self.assertTrue(targets)
        self.assertEqual(len(targets), len(set(targets)))

        for source in (
            "src/hyr.c", "src/render.c", "src/render_plus.c",
            "src/animation.c", "src/collision.c", "src/physics.c",
            "src/rollback.c", "src/scene.c", "src/techniques.c",
            "src/texture_import.c",
        ):
            with self.subTest(source=source):
                self.assertIn(source, self.cmake)

        self.assertNotIn("hyr_audio", self.cmake)
        self.assertNotIn("src/audio.c", self.cmake)
        self.assertNotIn("tests/test_audio.c", self.cmake)

        for test_target in (
            "hyr-tests", "hyr-render-plus-tests", "hyr-services-tests",
            "hyr-systems-tests", "hyr-texture-tests", "hyr-techniques-tests",
        ):
            with self.subTest(test_target=test_target):
                self.assertIn(test_target, self.cmake)

    def test_product_target_composes_existing_runtime_modules(self) -> None:
        self.assertIn("add_library(hope_you_rise_runtime INTERFACE)", self.root_cmake)
        self.assertIn("add_library(HopeYouRise::Runtime ALIAS hope_you_rise_runtime)", self.root_cmake)
        for dependency in (
            "hyr",
            "reaper_hope_you_rise_combat",
            "reaper_hope_you_rise_presentation",
            "reaper_hope_you_rise_architecture",
        ):
            with self.subTest(dependency=dependency):
                self.assertRegex(
                    self.root_cmake,
                    rf"(?s)HopeYouRise::Runtime ALIAS hope_you_rise_runtime.*?{dependency}",
                )
        self.assertEqual(self.contract["native_product_target"], "HopeYouRise::Runtime")

    def test_release_contract_does_not_claim_unqualified_backends(self) -> None:
        pending = self.contract["pending"]
        self.assertTrue(any("qualified cross-platform GPU backend" in item for item in pending))
        self.assertTrue(any("Duck PCM device transport" in item for item in pending))
        self.assertTrue(any("playable standalone game executable" in item for item in pending))
        self.assertEqual(self.contract["maturity"], "foundation")


if __name__ == "__main__":
    unittest.main()
