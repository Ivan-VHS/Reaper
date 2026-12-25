"""Discover local Diffusers models for Reaper ImageForge."""
from __future__ import annotations
import json
from dataclasses import dataclass
from pathlib import Path
from typing import Any

SUPPORTED_TASKS = frozenset({"text2img", "img2img", "inpaint", "outpaint", "upscale", "controlnet"})
ALLOWED_PIPELINES = frozenset({"AutoPipelineForText2Image", "AutoPipelineForImage2Image", "AutoPipelineForInpainting", "StableDiffusionUpscalePipeline", "StableDiffusionControlNetPipeline", "StableDiffusionXLControlNetPipeline"})

@dataclass(frozen=True)
class ModelSpec:
    model_id: str
    name: str
    path: Path
    tasks: tuple[str, ...]
    pipeline: str | None = None
    controlnet_path: Path | None = None
    description: str = ""
    family: str = "diffusers"

    def supports(self, task: str) -> bool:
        return task in self.tasks

    def to_dict(self) -> dict[str, Any]:
        return {"id": self.model_id, "name": self.name, "path": str(self.path),
                "tasks": list(self.tasks), "pipeline": self.pipeline,
                "controlnet": str(self.controlnet_path) if self.controlnet_path else None,
                "description": self.description, "family": self.family}

def _read_manifest(folder: Path) -> dict[str, Any] | None:
    manifest = folder / "imageforge.json"
    if manifest.is_file():
        try:
            data = json.loads(manifest.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as exc:
            raise ValueError(f"Invalid model manifest {manifest}: {exc}") from exc
        if not isinstance(data, dict):
            raise ValueError(f"Model manifest must be a JSON object: {manifest}")
        return data
    if (folder / "model_index.json").is_file():
        return {"id": folder.name, "name": folder.name, "tasks": ["text2img", "img2img", "inpaint", "outpaint"]}
    return None

def discover_models(root: str | Path) -> list[ModelSpec]:
    """Discover immediate child model folders; symlinks and remote IDs are ignored."""
    model_root = Path(root).expanduser().resolve()
    if not model_root.exists():
        return []
    if not model_root.is_dir():
        raise NotADirectoryError(model_root)
    models: list[ModelSpec] = []
    for folder in sorted(model_root.iterdir(), key=lambda item: item.name.casefold()):
        if folder.is_symlink() or not folder.is_dir():
            continue
        data = _read_manifest(folder)
        if data is None:
            continue
        model_id = str(data.get("id", folder.name)).strip()
        name = str(data.get("name", model_id)).strip()
        raw_tasks = data.get("tasks", ["text2img"])
        if not model_id or not name or not isinstance(raw_tasks, list):
            raise ValueError(f"Invalid id, name or tasks in {folder / 'imageforge.json'}")
        tasks = tuple(dict.fromkeys(str(task) for task in raw_tasks))
        unsupported = set(tasks) - SUPPORTED_TASKS
        if unsupported:
            raise ValueError(f"Unsupported tasks for {model_id}: {', '.join(sorted(unsupported))}")
        pipeline = data.get("pipeline")
        if pipeline is not None and pipeline not in ALLOWED_PIPELINES:
            raise ValueError(f"Unsupported pipeline class for {model_id}: {pipeline}")
        controlnet_path = None
        if data.get("controlnet"):
            candidate = (folder / str(data["controlnet"])).resolve()
            if folder.resolve() not in candidate.parents:
                raise ValueError(f"ControlNet path escapes model directory: {data['controlnet']}")
            if not candidate.is_dir():
                raise ValueError(f"ControlNet directory does not exist: {candidate}")
            controlnet_path = candidate
        models.append(ModelSpec(model_id, name, folder.resolve(), tasks, pipeline, controlnet_path,
                                 str(data.get("description", "")), str(data.get("family", "diffusers"))))
    return models
