"""Discover trusted local Diffusers models for Reaper ImageForge."""
from __future__ import annotations

import json
import re
from dataclasses import dataclass
from pathlib import Path
from typing import Any

SUPPORTED_TASKS = frozenset({"text2img", "img2img", "inpaint", "outpaint", "upscale", "controlnet"})
_PIPELINE_NAME = re.compile(r"^[A-Za-z][A-Za-z0-9]*Pipeline$")
_VARIANT_NAME = re.compile(r"^[A-Za-z0-9_-]{1,32}$")


def _valid_pipeline_name(value: Any) -> bool:
    """Accept an exported Diffusers Pipeline class name, never a module/import path."""
    return isinstance(value, str) and bool(_PIPELINE_NAME.fullmatch(value))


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
    pipelines: dict[str, str] | None = None
    variant: str | None = None

    def supports(self, task: str) -> bool:
        return task in self.tasks

    def pipeline_for(self, task: str) -> str | None:
        if self.pipelines:
            selected = self.pipelines.get(task)
            if selected:
                return selected
        return self.pipeline

    def to_dict(self) -> dict[str, Any]:
        return {
            "id": self.model_id,
            "name": self.name,
            "path": str(self.path),
            "tasks": list(self.tasks),
            "pipeline": self.pipeline,
            "pipelines": dict(self.pipelines or {}),
            "variant": self.variant,
            "controlnet": str(self.controlnet_path) if self.controlnet_path else None,
            "description": self.description,
            "family": self.family,
        }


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
        return {
            "id": folder.name,
            "name": folder.name,
            "tasks": ["text2img"],
            "pipeline": "DiffusionPipeline",
        }
    return None


def discover_models(root: str | Path) -> list[ModelSpec]:
    """Discover immediate child model folders; symlinks and remote IDs are ignored."""
    model_root = Path(root).expanduser().resolve()
    if not model_root.exists():
        return []
    if not model_root.is_dir():
        raise NotADirectoryError(model_root)

    models: list[ModelSpec] = []
    seen_ids: set[str] = set()
    for folder in sorted(model_root.iterdir(), key=lambda item: item.name.casefold()):
        if folder.is_symlink() or not folder.is_dir():
            continue
        data = _read_manifest(folder)
        if data is None:
            continue

        model_id = str(data.get("id", folder.name)).strip()
        name = str(data.get("name", model_id)).strip()
        if model_id in seen_ids:
            raise ValueError(f"Duplicate local model id: {model_id}")
        seen_ids.add(model_id)
        raw_tasks = data.get("tasks", ["text2img"])
        if not model_id or not name or not isinstance(raw_tasks, list):
            raise ValueError(f"Invalid id, name or tasks in {folder / 'imageforge.json'}")
        tasks = tuple(dict.fromkeys(str(task) for task in raw_tasks))
        unsupported = set(tasks) - SUPPORTED_TASKS
        if unsupported:
            raise ValueError(f"Unsupported tasks for {model_id}: {', '.join(sorted(unsupported))}")

        pipeline = data.get("pipeline")
        if pipeline is not None and not _valid_pipeline_name(pipeline):
            raise ValueError(f"Invalid Diffusers pipeline class name for {model_id}: {pipeline}")

        raw_pipelines = data.get("pipelines", {})
        if not isinstance(raw_pipelines, dict):
            raise ValueError(f"'pipelines' must be a task-to-class object for {model_id}")
        pipelines: dict[str, str] = {}
        for task, class_name in raw_pipelines.items():
            if task not in SUPPORTED_TASKS:
                raise ValueError(f"Unknown pipeline task {task!r} for {model_id}")
            if not _valid_pipeline_name(class_name):
                raise ValueError(f"Invalid Diffusers pipeline class name for {model_id}: {class_name}")
            pipelines[task] = class_name

        variant = data.get("variant")
        if variant is not None and (
            not isinstance(variant, str) or not _VARIANT_NAME.fullmatch(variant)
        ):
            raise ValueError(f"Invalid Diffusers weight variant for {model_id}: {variant!r}")

        controlnet_path = None
        if data.get("controlnet"):
            candidate = (folder / str(data["controlnet"])).resolve()
            if folder.resolve() not in candidate.parents:
                raise ValueError(f"ControlNet path escapes model directory: {data['controlnet']}")
            if not candidate.is_dir():
                raise ValueError(f"ControlNet directory does not exist: {candidate}")
            controlnet_path = candidate

        models.append(ModelSpec(
            model_id=model_id,
            name=name,
            path=folder.resolve(),
            tasks=tasks,
            pipeline=pipeline,
            controlnet_path=controlnet_path,
            description=str(data.get("description", "")),
            family=str(data.get("family", "diffusers")),
            pipelines=pipelines,
            variant=variant,
        ))
    return models
