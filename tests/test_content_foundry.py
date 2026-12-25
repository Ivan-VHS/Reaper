from __future__ import annotations

import base64
import unittest

from reaper.apps import ApplicationInputError, run_app


class ContentFoundryTests(unittest.TestCase):
    def run_task(self, task: str, **payload):
        return run_app("content_foundry", {"task": task, **payload})["result"]

    def test_catalog_and_tool_inventory_are_offline_and_read_only(self):
        catalog = self.run_task("catalog")
        self.assertEqual(catalog["schema"], "reaper.content-foundry.catalog.v1")
        self.assertIn("neural", [item["id"] for item in catalog["tasks"]])
        inventory = self.run_task("toolchain")
        self.assertFalse(inventory["network_used"])
        self.assertFalse(inventory["executables_invoked"])
        self.assertGreaterEqual(len(inventory["tools"]), 20)

    def test_font_task_builds_local_css_and_unicode_coverage(self):
        result = self.run_task(
            "font",
            families=["Inter", "Noto Sans", "JetBrains Mono"],
            font_files=[{"family": "Inter", "file": "assets/fonts/inter.woff2", "weight": "400"}],
            coverage_text="AБЯ",
        )
        self.assertIn("@font-face", result["css"])
        self.assertIn("font-display: swap", result["css"])
        self.assertEqual(result["coverage"]["unique_codepoints"], 3)
        self.assertFalse(result["binary_font_created"])

    def test_font_manifest_rejects_path_traversal(self):
        with self.assertRaisesRegex(ApplicationInputError, "safe relative asset path"):
            self.run_task("font", font_files=[{
                "family": "Bad", "file": "../outside.ttf",
            }])

    def test_svg_is_escaped_and_rejects_raw_script_shapes(self):
        result = self.run_task("svg", width=64, height=64, shapes=[
            {"type": "rect", "x": 2, "y": 2, "width": 60, "height": 60, "fill": "#112233"},
            {"type": "text", "x": 8, "y": 32, "text": "<script>alert(1)</script>", "fill": "#ffffff"},
        ])
        self.assertIn("&lt;script&gt;", result["svg"])
        self.assertNotIn("<script>", result["svg"])
        with self.assertRaisesRegex(ApplicationInputError, "must be rect"):
            self.run_task("svg", shapes=[{"type": "script"}])

    def test_raster_task_emits_valid_png_bytes(self):
        result = self.run_task("raster", width=32, height=16, pattern="checker", seed=7)
        png = base64.b64decode(result["base64"], validate=True)
        self.assertEqual(png[:8], b"\x89PNG\r\n\x1a\n")
        self.assertEqual(result["mime_type"], "image/png")
        self.assertEqual((result["width"], result["height"]), (32, 16))

    def test_audio_generation_is_rejected_outside_ventusample(self):
        with self.assertRaisesRegex(ApplicationInputError, "VentuSample"):
            self.run_task("audio", preset="confirm", sample_rate=16000)

    def test_audio_intent_routes_to_ventusample_without_local_renderer(self):
        result = self.run_task("route", intent="generate an audio SFX WAV")
        self.assertEqual(result["category"], "audio")
        self.assertEqual(result["owner_repository"], "Ivan-VHS/VentuSample")
        self.assertFalse(result["local_dispatch_available"])
        self.assertFalse(result["automatic_external_execution"])
        self.assertNotIn("preferred_builtin", result)

    def test_video_task_returns_argv_without_executing_or_using_shell(self):
        result = self.run_task("video", input="clip.mov", output="render.mp4", width=1280, height=720)
        self.assertFalse(result["shell"])
        self.assertFalse(result["executed"])
        self.assertFalse(result["network_used"])
        self.assertTrue(result["requires_user_approval"])
        self.assertIn("-i", result["argv"])
        with self.assertRaisesRegex(ApplicationInputError, "must not begin"):
            self.run_task("video", input="clip.mov", output="-bad.mp4")

    def test_text_generators_are_deterministic_and_export_open_formats(self):
        first = self.run_task("text", operation="records", count=8, seed=17)
        second = self.run_task("text", operation="records", count=8, seed=17)
        self.assertEqual(first, second)
        self.assertTrue(first["records"][0]["email"].endswith("@example.test"))
        csv_result = self.run_task("text", operation="csv", rows=[{"name": "A", "count": 2}])
        self.assertIn("name,count", csv_result["text"])
        markdown = self.run_task("text", operation="markdown", title="Brief", sections=[
            {"heading": "Scope", "body": "Offline-first"},
        ])
        self.assertIn("# Brief", markdown["text"])

    def test_dictionary_substitution_is_local_and_route_selects_builtin(self):
        translated = self.run_task("text", operation="dictionary", text="hello world", dictionary={"hello": "привет"})
        self.assertEqual(translated["text"], "привет world")
        route = self.run_task("route", intent="make a video animation from clips")
        self.assertEqual(route["category"], "video")
        self.assertEqual(route["preferred_builtin"], "video")
        self.assertFalse(route["automatic_external_execution"])

    def test_invalid_option_types_fail_with_application_input_errors(self):
        with self.assertRaisesRegex(ApplicationInputError, "pattern"):
            self.run_task("raster", pattern=[])
        with self.assertRaisesRegex(ApplicationInputError, "generic"):
            self.run_task("font", generic=[])

    def test_route_prefers_an_explicit_neural_image_intent(self):
        route = self.run_task("route", intent="generate an image with stable diffusion")
        self.assertEqual(route["category"], "neural-image")
        self.assertEqual(route["preferred_builtin"], "neural")

    def test_neural_task_routes_all_six_generation_modalities_without_execution(self):
        for capability in ("text", "image", "audio", "video", "code", "multimodal"):
            with self.subTest(capability=capability):
                result = self.run_task(
                    "neural", capability=capability, model="local-model", prompt="Create a bounded sample"
                )
                self.assertEqual(result["framework"], "jora.framework.odin-odin.v1")
                self.assertEqual(result["policy_gate"], "jora.framework.pzero.v1")
                self.assertEqual(result["orchestrator"], "jora.framework.estromo.v1")
                self.assertFalse(result["executed"])
                self.assertFalse(result["network_used"])
                self.assertFalse(result["model_artifact_verified"])
                self.assertEqual(result["provider_adapter_status"], "discovery_only")

    def test_neural_capability_rejects_unknown_modalities_and_remote_model_paths(self):
        with self.assertRaisesRegex(ApplicationInputError, "capability"):
            self.run_task("neural", capability="telepathy", model="x", prompt="x")
        with self.assertRaisesRegex(ApplicationInputError, "not a URL"):
            self.run_task(
                "neural", capability="code", model="x", prompt="x",
                model_path="https://example.invalid/model.gguf",
            )

    def test_route_recognizes_neural_video_generation(self):
        route = self.run_task("route", intent="generate a video with a local video model")
        self.assertEqual(route["category"], "neural-video")
        self.assertEqual(route["preferred_builtin"], "neural")

    def test_neural_task_only_discovers_and_prepares_local_route(self):
        result = self.run_task("neural", capability="text", model="local-model", prompt="Draft a project summary")
        self.assertFalse(result["executed"])
        self.assertFalse(result["network_used"])
        self.assertIn("kind", result)


if __name__ == "__main__":
    unittest.main()
