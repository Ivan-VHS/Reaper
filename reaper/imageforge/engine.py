"""Offline AI image generation backed by local Diffusers weights."""
from __future__ import annotations
import gc
import inspect
import json
import math
import os
import time
import uuid
from dataclasses import asdict, dataclass
from datetime import datetime, timezone
from pathlib import Path
from typing import Any
from .models import ModelSpec, discover_models

class ImageForgeError(RuntimeError):
    """A user-correctable ImageForge error."""

@dataclass(frozen=True)
class ImageRequest:
    model: str
    prompt: str
    task: str = "text2img"
    negative_prompt: str = ""
    width: int = 1024
    height: int = 1024
    steps: int = 30
    guidance_scale: float = 7.0
    seed: int = -1
    image: str | None = None
    mask: str | None = None
    control_image: str | None = None
    strength: float = 0.65
    scheduler: str = "default"
    lora: str | None = None
    controlnet_scale: float = 1.0
    num_images: int = 1

    @classmethod
    def from_payload(cls, payload: dict[str, Any]) -> "ImageRequest":
        if not isinstance(payload, dict):
            raise ImageForgeError("Request body must be a JSON object")
        unknown = set(payload) - set(cls.__dataclass_fields__)
        if unknown:
            raise ImageForgeError(f"Unknown request fields: {', '.join(sorted(unknown))}")
        try:
            request = cls(**payload)
        except TypeError as exc:
            raise ImageForgeError(str(exc)) from exc
        request.validate()
        return request

    def validate(self) -> None:
        string_fields = ("model", "prompt", "task", "negative_prompt", "scheduler")
        for field_name in string_fields:
            if not isinstance(getattr(self, field_name), str):
                raise ImageForgeError(f"{field_name} must be a string")
        for field_name in ("image", "mask", "control_image", "lora"):
            value = getattr(self, field_name)
            if value is not None and not isinstance(value, str):
                raise ImageForgeError(f"{field_name} must be a local file path or null")
        for field_name in ("width", "height", "steps", "seed", "num_images"):
            if type(getattr(self, field_name)) is not int:
                raise ImageForgeError(f"{field_name} must be an integer")
        for field_name in ("guidance_scale", "strength", "controlnet_scale"):
            value = getattr(self, field_name)
            if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value):
                raise ImageForgeError(f"{field_name} must be a finite number")
        if not isinstance(self.model, str) or not self.model.strip():
            raise ImageForgeError("A local model id is required")
        if not isinstance(self.prompt, str) or not self.prompt.strip():
            raise ImageForgeError("Prompt must not be empty")
        if self.task not in {"text2img", "img2img", "inpaint", "outpaint", "upscale", "controlnet"}:
            raise ImageForgeError(f"Unsupported task: {self.task}")
        if not (64 <= self.width <= 4096 and 64 <= self.height <= 4096):
            raise ImageForgeError("Width and height must be between 64 and 4096 pixels")
        if self.width % 8 or self.height % 8:
            raise ImageForgeError("Width and height must be multiples of 8")
        if self.width * self.height > 16_000_000:
            raise ImageForgeError("Image exceeds the 16-megapixel generation safety limit")
        if self.width * self.height * self.num_images > 64_000_000:
            raise ImageForgeError("Batch exceeds the 64-megapixel aggregate generation budget")
        if not (1 <= self.steps <= 150):
            raise ImageForgeError("Steps must be between 1 and 150")
        if not (0.0 <= self.guidance_scale <= 30.0):
            raise ImageForgeError("guidance_scale must be between 0 and 30")
        if not (0.0 < self.strength <= 1.0):
            raise ImageForgeError("strength must be greater than 0 and at most 1")
        if not (0.0 <= self.controlnet_scale <= 2.0):
            raise ImageForgeError("controlnet_scale must be between 0 and 2")
        if not (1 <= self.num_images <= 8):
            raise ImageForgeError("num_images must be between 1 and 8")
        if self.scheduler not in {"default", "dpmpp", "euler", "ddim", "unipc"}:
            raise ImageForgeError("scheduler must be default, dpmpp, euler, ddim or unipc")
        if self.seed < -1 or self.seed > (2**64 - 1):
            raise ImageForgeError("seed must be -1 (random) or an unsigned 64-bit integer")
        if self.task in {"img2img", "inpaint", "outpaint", "upscale"} and not self.image:
            raise ImageForgeError(f"task {self.task} requires an input image")
        if self.task == "inpaint" and not self.mask:
            raise ImageForgeError("inpaint requires a mask image (white = regenerate, black = preserve)")
        if self.task == "controlnet" and not self.control_image:
            raise ImageForgeError("controlnet requires a control_image")
        for label, value in (("image", self.image), ("mask", self.mask), ("control_image", self.control_image)):
            if value and not Path(value).expanduser().is_file():
                raise ImageForgeError(f"{label} file does not exist: {value}")

@dataclass(frozen=True)
class ImageResult:
    generation_id: str
    image_path: str
    image_paths: tuple[str, ...]
    metadata_path: str
    model: str
    task: str
    seed: int
    width: int
    height: int
    elapsed_seconds: float

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)

class ImageForge:
    """Local, cached Diffusers inference runtime. No model downloads are performed."""
    def __init__(self, models_dir: str | Path = "models/image", output_dir: str | Path = "output/image",
                 device: str = "auto", low_vram: bool = False):
        self.models_dir = Path(models_dir).expanduser().resolve()
        self.output_dir = Path(output_dir).expanduser().resolve()
        self.device, self.low_vram = device, low_vram
        self._pipelines: dict[tuple[str, str], tuple[Any, Any]] = {}
        self._default_schedulers: dict[tuple[str, str], tuple[Any, Any] | None] = {}
        self._models: dict[str, ModelSpec] = {}
        self.refresh_models()

    def refresh_models(self) -> list[ModelSpec]:
        self._models = {item.model_id: item for item in discover_models(self.models_dir)}
        return list(self._models.values())

    def list_models(self) -> list[dict[str, Any]]:
        return [item.to_dict() for item in self.refresh_models()]

    @staticmethod
    def _dependencies() -> tuple[Any, Any]:
        try:
            import torch
            import diffusers
        except ImportError as exc:
            raise ImageForgeError("Inference dependencies are missing. Install with: pip install -e '.[imageforge]'") from exc
        return torch, diffusers

    def _device_dtype(self, torch: Any) -> tuple[str, Any]:
        device = self.device
        if device == "auto":
            if torch.cuda.is_available():
                device = "cuda"
            elif getattr(torch.backends, "mps", None) and torch.backends.mps.is_available():
                device = "mps"
            else:
                device = "cpu"
        if device not in {"cuda", "mps", "cpu"}:
            raise ImageForgeError(f"Unsupported inference device: {device}")
        dtype = torch.float16 if device in {"cuda", "mps"} else torch.float32
        if device == "cuda" and getattr(torch.cuda, "is_bf16_supported", lambda: False)():
            dtype = torch.bfloat16
        return device, dtype

    def _release_cached_pipelines(self, torch: Any) -> None:
        self._pipelines.clear()
        self._default_schedulers.clear()
        gc.collect()
        try:
            if torch.cuda.is_available():
                torch.cuda.empty_cache()
            else:
                mps = getattr(getattr(torch, "backends", None), "mps", None)
                if mps is not None and mps.is_available():
                    empty_cache = getattr(getattr(torch, "mps", None), "empty_cache", None)
                    if callable(empty_cache):
                        empty_cache()
        except (AttributeError, RuntimeError):
            # Cache cleanup is best-effort; the actual pipeline load will report OOM.
            pass

    @staticmethod
    def _pipeline_class(task: str) -> str:
        return {"text2img": "AutoPipelineForText2Image", "img2img": "AutoPipelineForImage2Image",
                "inpaint": "AutoPipelineForInpainting", "outpaint": "AutoPipelineForInpainting",
                "upscale": "StableDiffusionUpscalePipeline", "controlnet": "StableDiffusionControlNetPipeline"}[task]

    def _load_pipeline(self, spec: ModelSpec, task: str) -> tuple[Any, Any, str]:
        torch, diffusers = self._dependencies()
        device, dtype = self._device_dtype(torch)
        key = (spec.model_id, task)
        if key in self._pipelines:
            pipeline, torch_ref = self._pipelines[key]
            return pipeline, torch_ref, device
        # Keep only one loaded pipeline: a model switch must release old weights
        # before allocating the next model on a constrained workstation.
        if self._pipelines:
            self._release_cached_pipelines(torch)
        pipeline_name = spec.pipeline_for(task) or self._pipeline_class(task)
        pipeline_type = getattr(diffusers, pipeline_name, None)
        if pipeline_type is None or not callable(getattr(pipeline_type, "from_pretrained", None)):
            raise ImageForgeError(f"Installed Diffusers does not export a compatible pipeline class: {pipeline_name}")
        kwargs: dict[str, Any] = {
            "torch_dtype": dtype,
            "local_files_only": True,
            "use_safetensors": True,
        }
        if spec.variant:
            kwargs["variant"] = spec.variant
        if task == "controlnet":
            if not spec.controlnet_path:
                raise ImageForgeError(f"Model {spec.model_id} has no local ControlNet configured")
            controlnet_type = getattr(diffusers, "ControlNetModel", None)
            if controlnet_type is None:
                raise ImageForgeError("Installed Diffusers does not provide ControlNetModel")
            kwargs["controlnet"] = controlnet_type.from_pretrained(str(spec.controlnet_path), torch_dtype=dtype, local_files_only=True)
        try:
            pipeline = pipeline_type.from_pretrained(str(spec.path), **kwargs)
            if self.low_vram and device == "cuda" and hasattr(pipeline, "enable_model_cpu_offload"):
                pipeline.enable_model_cpu_offload()
            else:
                pipeline = pipeline.to(device)
            if hasattr(pipeline, "set_progress_bar_config"):
                pipeline.set_progress_bar_config(disable=True)
        except Exception as exc:
            raise ImageForgeError(f"Could not load local model {spec.model_id}: {exc}") from exc
        self._pipelines[key] = (pipeline, torch)
        scheduler = getattr(pipeline, "scheduler", None)
        if scheduler is not None and hasattr(scheduler, "config"):
            self._default_schedulers[key] = (scheduler.__class__, scheduler.config)
        else:
            self._default_schedulers[key] = None
        return pipeline, torch, device

    @staticmethod
    def _apply_scheduler(pipeline: Any, name: str, diffusers: Any,
                         default_scheduler: tuple[Any, Any] | None = None) -> None:
        if name == "default":
            if default_scheduler is not None:
                scheduler_type, config = default_scheduler
                pipeline.scheduler = scheduler_type.from_config(config)
            return
        if default_scheduler is None:
            raise ImageForgeError("The selected model pipeline does not expose a configurable scheduler")
        class_name = {"dpmpp": "DPMSolverMultistepScheduler", "euler": "EulerDiscreteScheduler",
                      "ddim": "DDIMScheduler", "unipc": "UniPCMultistepScheduler"}[name]
        scheduler_type = getattr(diffusers, class_name, None)
        if scheduler_type is None:
            raise ImageForgeError(f"Scheduler {name} is unavailable in installed Diffusers")
        config = default_scheduler[1] if default_scheduler is not None else pipeline.scheduler.config
        pipeline.scheduler = scheduler_type.from_config(config)

    @staticmethod
    def _adapt_pipeline_kwargs(
        pipeline: Any,
        kwargs: dict[str, Any],
        required_fields: tuple[str, ...] = (),
    ) -> dict[str, Any]:
        """Adapt known Diffusers parameter aliases without dropping required inputs."""
        try:
            parameters = inspect.signature(pipeline.__call__).parameters
        except (TypeError, ValueError) as exc:
            raise ImageForgeError(f"Cannot inspect the selected model pipeline signature: {exc}") from exc
        keyword_parameters = {
            name: item
            for name, item in parameters.items()
            if item.kind in {
                inspect.Parameter.POSITIONAL_OR_KEYWORD,
                inspect.Parameter.KEYWORD_ONLY,
            }
        }

        aliases = {
            "guidance_scale": ("true_cfg_scale",),
            "num_inference_steps": ("steps",),
            "num_images_per_prompt": ("num_images",),
            "image": ("input_image", "control_image"),
            "mask_image": ("mask",),
            "controlnet_conditioning_scale": ("conditioning_scale",),
        }
        adapted: dict[str, Any] = {}
        resolved_fields: set[str] = set()
        accepts_extra = any(item.kind == inspect.Parameter.VAR_KEYWORD for item in parameters.values())

        for name, value in kwargs.items():
            if name in keyword_parameters:
                adapted[name] = value
                resolved_fields.add(name)
                continue
            replacement = next((alias for alias in aliases.get(name, ()) if alias in keyword_parameters), None)
            if replacement is not None:
                adapted[replacement] = value
                resolved_fields.add(name)
                continue
            if accepts_extra:
                adapted[name] = value
                resolved_fields.add(name)

        missing = sorted(set(required_fields) - resolved_fields)
        if missing:
            raise ImageForgeError(
                "Selected pipeline cannot accept required generation inputs: "
                + ", ".join(missing)
                + ". Configure a compatible pipeline class in imageforge.json."
            )
        return adapted

    @staticmethod
    def _open_image(path: str, size: tuple[int, int] | None = None, mode: str = "RGB") -> Any:
        try:
            from PIL import Image, ImageOps
        except ImportError as exc:
            raise ImageForgeError("Pillow is missing. Install it with: pip install Pillow") from exc
        try:
            image = ImageOps.exif_transpose(Image.open(Path(path).expanduser())).convert(mode)
        except Exception as exc:
            raise ImageForgeError(f"Cannot read image {path}: {exc}") from exc
        if size:
            resampling = getattr(Image, "Resampling", Image)
            method = resampling.NEAREST if mode == "L" else resampling.LANCZOS
            image = ImageOps.fit(image, size, method=method, centering=(0.5, 0.5))
        return image

    def _prepare_outpaint(self, path: str, width: int, height: int) -> tuple[Any, Any]:
        try:
            from PIL import Image, ImageDraw
        except ImportError as exc:
            raise ImageForgeError("Pillow is missing. Install it with: pip install Pillow") from exc
        source = self._open_image(path)
        source.thumbnail((width, height), getattr(Image, "Resampling", Image).LANCZOS)
        x, y = (width - source.width) // 2, (height - source.height) // 2
        canvas = Image.new("RGB", (width, height), (127, 127, 127))
        canvas.paste(source, (x, y))
        mask = Image.new("L", (width, height), 255)
        ImageDraw.Draw(mask).rectangle((x, y, x + source.width - 1, y + source.height - 1), fill=0)
        return canvas, mask

    def generate(self, request: ImageRequest | dict[str, Any]) -> ImageResult:
        if isinstance(request, dict):
            request = ImageRequest.from_payload(request)
        request.validate()
        spec = self._models.get(request.model)
        if spec is None:
            self.refresh_models()
            spec = self._models.get(request.model)
        if spec is None:
            raise ImageForgeError(f"Unknown local model '{request.model}'. Run 'reaper-imageforge models'.")
        if not spec.supports(request.task):
            raise ImageForgeError(f"Model {spec.model_id} does not declare support for {request.task}")
        pipeline, torch, device = self._load_pipeline(spec, request.task)
        _, diffusers = self._dependencies()
        self._apply_scheduler(
            pipeline, request.scheduler, diffusers,
            self._default_schedulers.get((spec.model_id, request.task)),
        )
        seed = request.seed if request.seed >= 0 else int.from_bytes(os.urandom(4), "big")
        generator = torch.Generator(device=device if device == "cuda" else "cpu").manual_seed(seed)
        kwargs: dict[str, Any] = {
            "prompt": request.prompt, "negative_prompt": request.negative_prompt or None,
            "num_inference_steps": request.steps, "guidance_scale": request.guidance_scale,
            "width": request.width, "height": request.height,
            "generator": generator, "num_images_per_prompt": request.num_images,
        }
        if request.task == "img2img":
            kwargs.update(image=self._open_image(request.image, (request.width, request.height)), strength=request.strength)
        elif request.task == "inpaint":
            kwargs.update(image=self._open_image(request.image, (request.width, request.height)),
                          mask_image=self._open_image(request.mask, (request.width, request.height), "L"),
                          strength=request.strength)
        elif request.task == "outpaint":
            image, mask = self._prepare_outpaint(request.image, request.width, request.height)
            kwargs.update(image=image, mask_image=mask, strength=request.strength)
        elif request.task == "controlnet":
            kwargs.update(image=self._open_image(request.control_image, (request.width, request.height)),
                          controlnet_conditioning_scale=request.controlnet_scale)
        elif request.task == "upscale":
            kwargs = {"prompt": request.prompt, "image": self._open_image(request.image),
                      "num_inference_steps": request.steps, "generator": generator,
                      "num_images_per_prompt": request.num_images}
        if hasattr(pipeline, "unload_lora_weights"):
            pipeline.unload_lora_weights()
        if request.lora:
            lora_path = Path(request.lora).expanduser().resolve()
            if not lora_path.is_file():
                raise ImageForgeError(f"LoRA weights do not exist: {lora_path}")
            if not callable(getattr(pipeline, "load_lora_weights", None)):
                raise ImageForgeError("This pipeline does not support LoRA adapters")
            if not callable(getattr(pipeline, "unload_lora_weights", None)):
                raise ImageForgeError(
                    "This pipeline cannot unload LoRA adapters; refusing to retain cross-job adapter state"
                )
            pipeline.load_lora_weights(str(lora_path.parent), weight_name=lora_path.name)
        started = time.monotonic()
        try:
            required_fields = ["prompt", "num_inference_steps"]
            if request.task != "upscale":
                required_fields.append("guidance_scale")
            if request.task == "text2img":
                required_fields.extend(("width", "height"))
            if request.task in {"img2img", "inpaint", "outpaint", "upscale", "controlnet"}:
                required_fields.append("image")
            if request.task in {"img2img", "inpaint", "outpaint"}:
                required_fields.append("strength")
            if request.task in {"inpaint", "outpaint"}:
                required_fields.append("mask_image")
            if request.task == "controlnet":
                required_fields.append("controlnet_conditioning_scale")
            if request.num_images > 1:
                required_fields.append("num_images_per_prompt")
            kwargs = self._adapt_pipeline_kwargs(pipeline, kwargs, tuple(required_fields))
            with torch.inference_mode():
                result = pipeline(**kwargs)
            images = getattr(result, "images", None)
            if not images or len(images) < request.num_images:
                raise ImageForgeError("The selected pipeline returned fewer images than requested")
            image_batch = images[:request.num_images]
        except ImageForgeError:
            raise
        except Exception as exc:
            raise ImageForgeError(f"Image generation failed: {exc}") from exc
        elapsed = time.monotonic() - started
        self.output_dir.mkdir(parents=True, exist_ok=True)
        generation_id = uuid.uuid4().hex
        stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ")
        image_paths: list[str] = []
        for index, image in enumerate(image_batch, start=1):
            suffix = f"_{index:02d}" if request.num_images > 1 else ""
            target = self.output_dir / f"{stamp}_{generation_id[:8]}{suffix}.png"
            image.save(target, format="PNG")
            image_paths.append(str(target))
        metadata_path = self.output_dir / f"{stamp}_{generation_id[:8]}.json"
        width, height = image_batch[0].size
        metadata = {
            "generation_id": generation_id, "created_at": datetime.now(timezone.utc).isoformat(),
            "model": spec.model_id, "task": request.task, "prompt": request.prompt,
            "negative_prompt": request.negative_prompt, "seed": seed, "width": width, "height": height,
            "steps": request.steps, "num_images": request.num_images, "guidance_scale": request.guidance_scale,
            "scheduler": request.scheduler, "device": device, "elapsed_seconds": round(elapsed, 3),
            "strength": request.strength, "controlnet_scale": request.controlnet_scale,
            "lora": request.lora, "source_image": request.image,
            "mask_image": request.mask, "control_image": request.control_image,
        }
        metadata_path.write_text(json.dumps(metadata, ensure_ascii=False, indent=2), encoding="utf-8")
        return ImageResult(generation_id, image_paths[0], tuple(image_paths), str(metadata_path),
                           spec.model_id, request.task, seed, width, height, round(elapsed, 3))
