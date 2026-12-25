"""Explicit, local-only-after-download model installer for ImageForge."""
from __future__ import annotations

import json
import os
import shutil
import tempfile
from pathlib import Path
from typing import Any

from .hardware import GIB, inspect_hardware


MODEL_CATALOG: dict[str, dict[str, Any]] = {
    "sdxl-base": {
        "repo_id": "stabilityai/stable-diffusion-xl-base-1.0",
        "name": "Stable Diffusion XL Base 1.0",
        "license": "CreativeML Open RAIL++-M",
        "tasks": ["text2img", "img2img"],
        "pipelines": {
            "text2img": "StableDiffusionXLPipeline",
            "img2img": "StableDiffusionXLImg2ImgPipeline",
        },
        "variant": "fp16",
        "weight_patterns": ["*.fp16.safetensors", "**/*.fp16.safetensors"],
    },
    "animagine-xl-4": {
        "repo_id": "cagliostrolab/animagine-xl-4.0",
        "name": "Animagine XL 4.0",
        "license": "CreativeML Open RAIL++-M",
        "tasks": ["text2img"],
        "pipelines": {"text2img": "StableDiffusionXLPipeline"},
        "variant": None,
        "weight_patterns": ["*.safetensors", "**/*.safetensors"],
    },
}

COMMON_PATTERNS = [
    "model_index.json", "*.json", "**/*.json",
    "*.txt", "**/*.txt", "*.model", "**/*.model",
    "*.vocab", "**/*.vocab", "*.merges", "**/*.merges",
    "*.tiktoken", "**/*.tiktoken", "LICENSE*", "**/LICENSE*",
    "README.md", "**/README.md",
]

PRESETS = {
    "anime": ("animagine-xl-4",),
    "cinematic": ("sdxl-base",),
    "full": ("sdxl-base", "animagine-xl-4"),
    "recommended": ("sdxl-base", "animagine-xl-4"),
}


class ModelInstallError(RuntimeError):
    """A user-correctable model installation error."""


def _validate_resources(models_dir: Path, model_ids: tuple[str, ...]) -> None:
    report = inspect_hardware(models_dir)
    if not report.torch_available:
        raise ModelInstallError(
            "PyTorch is missing. Install the wheel matching your OS/GPU from "
            "https://pytorch.org/get-started/locally/, then rerun 'reaper-imageforge doctor'."
        )
    if report.accelerator in {"CUDA", "ROCm"}:
        if (report.vram_total_bytes or 0) < 8 * GIB or report.ram_bytes < 24 * GIB:
            raise ModelInstallError(
                "The selected SDXL models need at least 8 GiB GPU memory and 24 GiB system RAM as a practical minimum. "
                "The installer stopped before downloading any weights."
            )
        if report.vram_free_bytes is not None and report.vram_free_bytes < 5 * GIB:
            raise ModelInstallError(
                "Less than 5 GiB GPU memory is currently free. Close GPU-heavy applications and rerun the install "
                "preflight; no weights were downloaded."
            )
    elif report.accelerator == "Apple MPS":
        if report.ram_bytes < 32 * GIB:
            raise ModelInstallError(
                "For this SDXL bundle on Apple MPS, at least 32 GiB unified memory is recommended. "
                "The installer stopped before downloading any weights."
            )
    else:
        raise ModelInstallError(
            "No supported CUDA, ROCm or Apple MPS accelerator was detected. CPU-only SDXL installation is disabled "
            "by default because inference can be impractically slow and memory intensive."
        )

    free = report.disk_free_bytes
    required = (8 * GIB * len(model_ids)) + (2 * GIB)
    if free < required:
        raise ModelInstallError(
            f"Not enough free space in {models_dir}: about {required / GIB:.0f} GiB is required, "
            f"but only {free / GIB:.1f} GiB is available."
        )


def install_models(
    models_dir: str | Path,
    preset: str = "recommended",
    replace: bool = False,
) -> list[dict[str, Any]]:
    """Download vetted Diffusers/Safetensors repos into a local registry.

    Model files are never committed to Git. A staged download is validated before
    being atomically moved into the local model store.
    """
    if preset not in PRESETS:
        raise ModelInstallError(f"Unknown preset {preset!r}; choose one of: {', '.join(PRESETS)}")
    model_ids = PRESETS[preset]
    requested_root = Path(models_dir).expanduser()
    if requested_root.is_symlink():
        raise ModelInstallError(f"Model store must not be a symlink: {requested_root}")
    root = requested_root.resolve()
    root.mkdir(parents=True, exist_ok=True)
    if not root.is_dir():
        raise ModelInstallError(f"Model store must be a real directory: {root}")

    _validate_resources(root, model_ids)
    try:
        from huggingface_hub import HfApi, snapshot_download
    except ImportError as exc:
        raise ModelInstallError(
            "huggingface_hub is missing. Reinstall ImageForge with: pip install -e '.[imageforge]'"
        ) from exc

    api = HfApi()
    installed: list[dict[str, Any]] = []
    for model_id in model_ids:
        definition = MODEL_CATALOG[model_id]
        target = root / model_id
        if target.is_symlink():
            raise ModelInstallError(f"Refusing to write through a model symlink: {target}")
        if target.exists() and not replace:
            try:
                existing = json.loads((target / "imageforge.json").read_text(encoding="utf-8"))
            except (OSError, json.JSONDecodeError):
                existing = {}
            if existing.get("source") == definition["repo_id"] and (target / "model_index.json").is_file():
                installed.append({"id": model_id, "status": "already-installed", "path": str(target)})
                continue
            raise ModelInstallError(
                f"{target} already exists and is not the same validated model. Use --replace to replace it."
            )

        info = api.model_info(definition["repo_id"])
        if not getattr(info, "sha", None):
            raise ModelInstallError(f"Hugging Face did not return an immutable revision for {definition['repo_id']}")
        revision = str(info.sha)

        staging = Path(tempfile.mkdtemp(prefix=f".{model_id}.install-", dir=root))
        backup = root / f".{model_id}.backup"
        try:
            patterns = list(COMMON_PATTERNS) + list(definition["weight_patterns"])
            snapshot_download(
                repo_id=definition["repo_id"],
                repo_type="model",
                revision=revision,
                local_dir=str(staging),
                allow_patterns=patterns,
            )
            if not (staging / "model_index.json").is_file():
                raise ModelInstallError(
                    f"{definition['repo_id']} did not provide model_index.json; it is not a supported Diffusers directory."
                )
            weights = list(staging.rglob("*.safetensors"))
            if not weights:
                raise ModelInstallError(f"No Safetensors weights were downloaded for {definition['repo_id']}")
            if model_id == "sdxl-base" and not any(path.name.endswith(".fp16.safetensors") for path in weights):
                raise ModelInstallError("The SDXL Base repository did not expose the expected FP16 Safetensors variant.")

            manifest = {
                "id": model_id,
                "name": definition["name"],
                "description": "Downloaded by the Reaper ImageForge model installer.",
                "family": "diffusers",
                "license": definition["license"],
                "source": definition["repo_id"],
                "revision": revision,
                "tasks": definition["tasks"],
                "pipelines": definition["pipelines"],
            }
            if definition["variant"]:
                manifest["variant"] = definition["variant"]
            manifest_path = staging / "imageforge.json"
            temporary_manifest = staging / "imageforge.json.tmp"
            temporary_manifest.write_text(
                json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
                encoding="utf-8",
            )
            os.replace(temporary_manifest, manifest_path)

            if target.exists():
                if backup.exists():
                    raise ModelInstallError(f"Backup path already exists; refusing to overwrite it: {backup}")
                os.replace(target, backup)
            try:
                os.replace(staging, target)
            except OSError:
                if backup.exists() and not target.exists():
                    os.replace(backup, target)
                raise
            if backup.exists():
                shutil.rmtree(backup)
            installed.append({
                "id": model_id,
                "status": "installed",
                "source": definition["repo_id"],
                "revision": revision,
                "license": definition["license"],
                "path": str(target),
                "weight_files": len(weights),
            })
        finally:
            if staging.exists():
                shutil.rmtree(staging, ignore_errors=True)

    return installed
