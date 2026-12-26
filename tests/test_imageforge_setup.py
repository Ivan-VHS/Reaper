import unittest
from unittest.mock import patch

from reaper.imageforge.hardware import GIB, HardwareReport, recommend_setup
from reaper.imageforge.installer import (
    MODEL_CATALOG,
    PRESETS,
    ModelInstallError,
    _validate_resources,
)


def make_report(**changes):
    values = {
        "system": "test",
        "machine": "x86_64",
        "cpu": "test-cpu",
        "cpu_cores": 16,
        "ram_bytes": 32 * GIB,
        "accelerator": "CUDA",
        "gpu_name": "Test GPU",
        "vram_total_bytes": 16 * GIB,
        "vram_free_bytes": 14 * GIB,
        "torch_available": True,
        "torch_version": "2.x",
        "disk_free_bytes": 40 * GIB,
    }
    values.update(changes)
    return HardwareReport(**values)


class ImageForgeHardwareTests(unittest.TestCase):
    def test_full_profile_recommends_full_bundle(self):
        result = recommend_setup(make_report())
        self.assertTrue(result["can_install"])
        self.assertEqual(result["recommended_preset"], "full")
        self.assertFalse(result["low_vram"])

    def test_eight_gib_gpu_recommends_cpu_offload(self):
        report = make_report(
            vram_total_bytes=8 * GIB,
            vram_free_bytes=7 * GIB,
        )
        result = recommend_setup(report)
        self.assertTrue(result["can_install"])
        self.assertTrue(result["low_vram"])

    def test_cpu_only_is_not_recommended(self):
        result = recommend_setup(make_report(
            accelerator="CPU",
            gpu_name=None,
            vram_total_bytes=None,
            vram_free_bytes=None,
        ))
        self.assertFalse(result["can_install"])
        self.assertEqual(result["recommended_preset"], "none")

    def test_missing_pytorch_blocks_install_recommendation(self):
        result = recommend_setup(make_report(torch_available=False, torch_version=None))
        self.assertFalse(result["can_install"])
        self.assertIn("PyTorch", result["reason"])

    def test_low_disk_blocks_install_recommendation(self):
        result = recommend_setup(make_report(disk_free_bytes=5 * GIB))
        self.assertFalse(result["can_install"])
        self.assertIn("free", result["reason"])

    def test_installer_rejects_cpu_only_before_download(self):
        with patch("reaper.imageforge.installer.inspect_hardware", return_value=make_report(
            accelerator="CPU", gpu_name=None, vram_total_bytes=None, vram_free_bytes=None
        )):
            with self.assertRaisesRegex(ModelInstallError, "CPU-only SDXL installation is disabled"):
                _validate_resources("/models", ("sdxl-base",))

    def test_installer_rejects_busy_gpu_before_download(self):
        with patch("reaper.imageforge.installer.inspect_hardware", return_value=make_report(
            vram_free_bytes=4 * GIB
        )):
            with self.assertRaisesRegex(ModelInstallError, "Less than 5 GiB GPU memory is currently free"):
                _validate_resources("/models", ("sdxl-base",))

    def test_catalog_uses_diffusers_safetensors_models(self):
        self.assertEqual(MODEL_CATALOG["sdxl-base"]["variant"], "fp16")
        self.assertIn("StableDiffusionXLPipeline", MODEL_CATALOG["sdxl-base"]["pipelines"].values())
        self.assertEqual(MODEL_CATALOG["sdxl-base"]["tasks"], ["text2img", "img2img"])
        self.assertNotIn("inpaint", MODEL_CATALOG["sdxl-base"]["tasks"])
        self.assertEqual(MODEL_CATALOG["animagine-xl-4"]["tasks"], ["text2img"])
        self.assertEqual(PRESETS["full"], ("sdxl-base", "animagine-xl-4"))


if __name__ == "__main__":
    unittest.main()
