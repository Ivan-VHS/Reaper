from __future__ import annotations

import unittest

from reaper.jora_frameworks import (
    FRAMEWORK_CATALOG_SCHEMA,
    list_frameworks,
    resolve_frameworks,
    validate_framework_catalog,
)


class JoraFinalFrameworkTests(unittest.TestCase):
    def test_public_catalog_is_exactly_six_final_families(self):
        rows = list_frameworks()
        self.assertEqual(FRAMEWORK_CATALOG_SCHEMA, "reaper.jora.framework-catalog.v1")
        self.assertEqual([row["name"] for row in rows], [
            "Kapsul", "ESTROMO", "PZERO", "Odin-Odin", "HWGX", "Zozo",
        ])
        self.assertEqual(len({row["id"] for row in rows}), 6)
        self.assertTrue(validate_framework_catalog())

    def test_every_application_gets_only_the_core_framework_closure(self):
        rows = resolve_frameworks(["text.editor"])
        self.assertEqual([row["slug"] for row in rows], [
            "kapsul", "estromo", "pzero", "zozo",
        ])

    def test_neural_applications_add_odin_odin_and_hardware_media_only_when_needed(self):
        rows = resolve_frameworks([
            "neural.text.generation", "neural.image.generation", "neural.video.generation",
        ])
        slugs = [row["slug"] for row in rows]
        self.assertEqual(slugs, ["kapsul", "estromo", "pzero", "odin-odin", "hwgx", "zozo"])
        odin = next(row for row in rows if row["slug"] == "odin-odin")
        self.assertEqual(odin["selected_for_components"], [
            "neural.text.generation", "neural.image.generation", "neural.video.generation",
        ])

    def test_kontexa_and_content_foundry_map_to_the_right_families(self):
        kontexa = resolve_frameworks(["kontexa.workspace"])
        self.assertIn("odin-odin", [row["slug"] for row in kontexa])
        self.assertNotIn("hwgx", [row["slug"] for row in kontexa])
        foundry = resolve_frameworks(["content.foundry"])
        self.assertIn("odin-odin", [row["slug"] for row in foundry])
        self.assertIn("hwgx", [row["slug"] for row in foundry])

    def test_media_apps_add_hwgx_without_claiming_neural_runtime(self):
        rows = resolve_frameworks(["audio.editor"])
        slugs = [row["slug"] for row in rows]
        self.assertIn("hwgx", slugs)
        self.assertNotIn("odin-odin", slugs)


if __name__ == "__main__":
    unittest.main()
