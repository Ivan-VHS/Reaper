from __future__ import annotations
import json
import tempfile
import unittest
from pathlib import Path
from reaper.imageforge import ImageForgeError, ImageRequest, discover_models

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

    def test_rejects_unsupported_pipeline_class(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary) / "bad"
            folder.mkdir()
            (folder / "imageforge.json").write_text(json.dumps({
                "id": "bad", "tasks": ["text2img"], "pipeline": "EvilPipeline"
            }), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "Unsupported pipeline class"):
                discover_models(temporary)

if __name__ == "__main__":
    unittest.main()
