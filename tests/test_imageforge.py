from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.imageforge import ImageForge, ImageForgeError, ImageRequest, discover_models
from reaper.imageforge.service import ImageForgeConflict, ImageForgeService


class ImageRequestTests(unittest.TestCase):
    def test_valid_text_to_image_request(self):
        request = ImageRequest.from_payload({"model": "local-sdxl", "prompt": "A cinematic mountain landscape"})
        self.assertEqual(request.task, "text2img")
        self.assertEqual(request.steps, 30)

    def test_rejects_unknown_fields(self):
        with self.assertRaisesRegex(ImageForgeError, "Unknown request fields"):
            ImageRequest.from_payload({"model": "x", "prompt": "y", "remote_url": "https://example.invalid"})

    def test_rejects_non_aligned_dimensions(self):
        with self.assertRaisesRegex(ImageForgeError, "multiples of 8"):
            ImageRequest.from_payload({"model": "x", "prompt": "y", "width": 513})

    def test_inpaint_requires_mask(self):
        with self.assertRaisesRegex(ImageForgeError, "requires an input image"):
            ImageRequest.from_payload({"model": "x", "prompt": "y", "task": "inpaint"})

    def test_rejects_oversized_image(self):
        with self.assertRaisesRegex(ImageForgeError, "16-megapixel"):
            ImageRequest.from_payload({"model": "x", "prompt": "y", "width": 4096, "height": 4096})

    def test_batch_size_is_bounded(self):
        with self.assertRaisesRegex(ImageForgeError, "num_images"):
            ImageRequest.from_payload({"model": "x", "prompt": "y", "num_images": 9})

    def test_aggregate_batch_pixel_budget_is_bounded(self):
        with self.assertRaisesRegex(ImageForgeError, "aggregate generation budget"):
            ImageRequest.from_payload({"model": "x", "prompt": "y", "width": 4096, "height": 2048, "num_images": 8})

    def test_dimension_type_is_checked(self):
        with self.assertRaisesRegex(ImageForgeError, "width must be an integer"):
            ImageRequest.from_payload({"model": "x", "prompt": "y", "width": "1024"})

    def test_non_finite_guidance_is_rejected(self):
        with self.assertRaisesRegex(ImageForgeError, "finite number"):
            ImageRequest.from_payload({"model": "x", "prompt": "y", "guidance_scale": float("nan")})

    def test_guidance_scale_maps_to_true_cfg_scale(self):
        class ModernPipeline:
            def __call__(self, prompt, true_cfg_scale=1.0):
                return None

        adapted = ImageForge._adapt_pipeline_kwargs(
            ModernPipeline(),
            {"prompt": "a portrait", "guidance_scale": 5.5, "negative_prompt": "blur"},
        )
        self.assertEqual(adapted["true_cfg_scale"], 5.5)
        self.assertNotIn("guidance_scale", adapted)
        self.assertNotIn("negative_prompt", adapted)

    def test_image_alias_is_mapped_without_losing_source_image(self):
        class EditPipeline:
            def __call__(self, prompt, input_image):
                return None

        adapted = ImageForge._adapt_pipeline_kwargs(
            EditPipeline(),
            {"prompt": "edit the image", "image": "source.png"},
            required_fields=("prompt", "image"),
        )
        self.assertEqual(adapted["input_image"], "source.png")
        self.assertNotIn("image", adapted)

    def test_missing_required_pipeline_input_is_rejected(self):
        class TextOnlyPipeline:
            def __call__(self, prompt):
                return None

        with self.assertRaisesRegex(ImageForgeError, "required generation inputs.*image"):
            ImageForge._adapt_pipeline_kwargs(
                TextOnlyPipeline(),
                {"prompt": "edit", "image": "source.png"},
                required_fields=("prompt", "image"),
            )

    def test_text_to_image_requires_requested_dimensions(self):
        class PipelineWithoutSize:
            def __call__(self, prompt, num_inference_steps, guidance_scale):
                return None

        with self.assertRaisesRegex(ImageForgeError, "width, height"):
            ImageForge._adapt_pipeline_kwargs(
                PipelineWithoutSize(),
                {"prompt": "landscape", "num_inference_steps": 30,
                 "guidance_scale": 7.0, "width": 1536, "height": 1024},
                required_fields=("prompt", "num_inference_steps", "guidance_scale", "width", "height"),
            )

    def test_inference_steps_alias_is_mapped(self):
        class StepsPipeline:
            def __call__(self, prompt, steps, true_cfg_scale):
                return None

        adapted = ImageForge._adapt_pipeline_kwargs(
            StepsPipeline(),
            {"prompt": "portrait", "num_inference_steps": 28, "guidance_scale": 6.0},
            required_fields=("prompt", "num_inference_steps", "guidance_scale"),
        )
        self.assertEqual(adapted["steps"], 28)
        self.assertEqual(adapted["true_cfg_scale"], 6.0)


class ModelDiscoveryTests(unittest.TestCase):
    def test_discovers_manifest_and_default_diffusers_model(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            first = root / "cinematic-xl"
            first.mkdir()
            (first / "imageforge.json").write_text(json.dumps({
                "id": "cinema-xl", "name": "Cinema XL", "tasks": ["text2img", "img2img"]
            }), encoding="utf-8")
            second = root / "portrait"
            second.mkdir()
            (second / "model_index.json").write_text("{}", encoding="utf-8")
            (root / "not-a-model").mkdir()
            models = discover_models(root)
            self.assertEqual([item.model_id for item in models], ["cinema-xl", "portrait"])
            self.assertTrue(models[0].supports("img2img"))
            self.assertEqual(models[1].pipeline_for("text2img"), "DiffusionPipeline")
            self.assertFalse(models[1].supports("img2img"), "editing must be explicitly declared in the model manifest")

    def test_discovers_fp16_model_variant(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary) / "sdxl-base"
            folder.mkdir()
            (folder / "imageforge.json").write_text(json.dumps({
                "id": "sdxl-base",
                "tasks": ["text2img"],
                "variant": "fp16",
                "pipelines": {"text2img": "StableDiffusionXLPipeline"}
            }), encoding="utf-8")
            model = discover_models(temporary)[0]
            self.assertEqual(model.variant, "fp16")
            self.assertEqual(model.to_dict()["variant"], "fp16")

    def test_rejects_invalid_model_variant(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary) / "bad"
            folder.mkdir()
            (folder / "imageforge.json").write_text(json.dumps({
                "id": "bad", "tasks": ["text2img"], "variant": "../outside"
            }), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "Invalid Diffusers weight variant"):
                discover_models(temporary)

    def test_discovers_task_specific_model_pipelines(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary) / "qwen-image"
            folder.mkdir()
            (folder / "imageforge.json").write_text(json.dumps({
                "id": "qwen-image",
                "tasks": ["text2img", "img2img", "inpaint"],
                "pipelines": {
                    "text2img": "QwenImagePipeline",
                    "img2img": "QwenImageImg2ImgPipeline",
                    "inpaint": "QwenImageInpaintPipeline"
                }
            }), encoding="utf-8")
            model = discover_models(temporary)[0]
            self.assertEqual(model.pipeline_for("text2img"), "QwenImagePipeline")
            self.assertEqual(model.pipeline_for("img2img"), "QwenImageImg2ImgPipeline")
            self.assertEqual(model.pipeline_for("inpaint"), "QwenImageInpaintPipeline")

    def test_rejects_import_paths_and_dynamic_code_names(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary) / "bad"
            folder.mkdir()
            (folder / "imageforge.json").write_text(json.dumps({
                "id": "bad", "tasks": ["text2img"], "pipeline": "evil.module.Pipeline"
            }), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "Invalid Diffusers pipeline"):
                discover_models(temporary)

    def test_rejects_duplicate_model_ids(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            for folder_name in ("first", "second"):
                folder = root / folder_name
                folder.mkdir()
                (folder / "imageforge.json").write_text(json.dumps({
                    "id": "duplicate-id", "tasks": ["text2img"]
                }), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "Duplicate local model id"):
                discover_models(root)

    def test_rejects_unknown_pipeline_tasks(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary) / "bad"
            folder.mkdir()
            (folder / "imageforge.json").write_text(json.dumps({
                "id": "bad", "tasks": ["text2img"], "pipelines": {"video": "VideoPipeline"}
            }), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "Unknown pipeline task"):
                discover_models(temporary)


class _BlockingEngine:
    def __init__(self):
        import threading
        self.started = threading.Event()
        self.release = threading.Event()

    def generate(self, _request):
        self.started.set()
        if not self.release.wait(timeout=5):
            raise RuntimeError("test generation release timed out")

        class Result:
            def to_dict(self):
                return {"image_path": "test.png"}

        return Result()


class _FastEngine:
    def generate(self, _request):
        class Result:
            def to_dict(self):
                return {"image_path": "test.png"}
        return Result()


class ImageForgeServiceTests(unittest.TestCase):
    @staticmethod
    def _payload():
        return {"model": "test-model", "prompt": "a test image"}

    def test_pending_queue_is_bounded(self):
        import queue

        engine = _BlockingEngine()
        service = ImageForgeService(engine, max_pending_jobs=1, max_history=8)
        try:
            service.submit(self._payload())
            self.assertTrue(engine.started.wait(timeout=2), "worker did not start first job")
            service.submit(self._payload())
            with self.assertRaises(queue.Full):
                service.submit(self._payload())
        finally:
            engine.release.set()
            service.close(wait=True)

    def test_idempotent_submit_returns_the_original_job(self):
        engine = _BlockingEngine()
        service = ImageForgeService(engine, max_pending_jobs=1, max_history=8)
        try:
            first = service.submit(self._payload(), idempotency_key="potreby:fighter-1:request-1")
            self.assertTrue(engine.started.wait(timeout=2), "worker did not start first job")
            repeated = service.submit(self._payload(), idempotency_key="potreby:fighter-1:request-1")
            self.assertEqual(repeated["id"], first["id"])
            self.assertEqual(repeated["status"], "running")
        finally:
            engine.release.set()
            service.close(wait=True)

    def test_reusing_idempotency_key_with_different_payload_conflicts(self):
        engine = _BlockingEngine()
        service = ImageForgeService(engine, max_pending_jobs=1, max_history=8)
        try:
            service.submit(self._payload(), idempotency_key="dind:film-1:shot-1")
            self.assertTrue(engine.started.wait(timeout=2), "worker did not start first job")
            different = {"model": "test-model", "prompt": "a different image"}
            with self.assertRaisesRegex(ImageForgeConflict, "different request body"):
                service.submit(different, idempotency_key="dind:film-1:shot-1")
        finally:
            engine.release.set()
            service.close(wait=True)

    def test_idempotency_key_format_is_bounded(self):
        engine = _BlockingEngine()
        engine.release.set()
        service = ImageForgeService(engine, max_pending_jobs=1, max_history=8)
        try:
            with self.assertRaisesRegex(ImageForgeError, "Idempotency-Key"):
                service.submit(self._payload(), idempotency_key="bad key with spaces")
        finally:
            service.close(wait=True)

    def test_service_rejects_submissions_after_close(self):
        engine = _BlockingEngine()
        engine.release.set()
        service = ImageForgeService(engine, max_pending_jobs=1, max_history=8)
        service.close(wait=True)
        with self.assertRaisesRegex(ImageForgeError, "shutting down"):
            service.submit(self._payload())

    def test_history_prunes_oldest_completed_jobs(self):
        import time

        service = ImageForgeService(_FastEngine(), max_pending_jobs=1, max_history=2)
        try:
            first = service.submit(self._payload())
            deadline = time.monotonic() + 2
            while time.monotonic() < deadline:
                record = service.get_job(first["id"])
                if record and record["status"] == "completed":
                    break
                time.sleep(0.01)
            self.assertEqual(service.get_job(first["id"])["status"], "completed")

            second = service.submit(self._payload())
            deadline = time.monotonic() + 2
            while time.monotonic() < deadline:
                record = service.get_job(second["id"])
                if record and record["status"] == "completed":
                    break
                time.sleep(0.01)
            self.assertEqual(service.get_job(second["id"])["status"], "completed")

            third = service.submit(self._payload())
            self.assertIsNone(service.get_job(first["id"]))
            self.assertIsNotNone(service.get_job(second["id"]))
            self.assertIsNotNone(service.get_job(third["id"]))
        finally:
            service.close(wait=True)


if __name__ == "__main__":
    unittest.main()
