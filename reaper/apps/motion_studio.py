"""DIND Motion Studio project validator and declarative render-plan adapter.

Reaper owns this bounded integration surface only. DIND/Blender/FFmpeg own
local rendering effects; this handler never reads files or launches processes.
"""
from __future__ import annotations

from typing import Any

from .application_input import ApplicationInputError, require_object

MAX_DIMENSION = 16384
MAX_FRAMES = 250_000


def _issue(code: str, path: str, message: str) -> dict[str, str]:
    return {"code": code, "path": path, "message": message}


def _validate(project: dict[str, Any]) -> list[dict[str, str]]:
    issues: list[dict[str, str]] = []
    if project.get("schema") != "dind.motion-project.v1":
        issues.append(_issue("RPR-MOT-SCHEMA", "schema", "expected dind.motion-project.v1"))
    timeline = project.get("timeline")
    render = project.get("render")
    if not isinstance(timeline, dict):
        issues.append(_issue("RPR-MOT-TIMELINE", "timeline", "timeline must be an object"))
        timeline = {}
    if not isinstance(render, dict):
        issues.append(_issue("RPR-MOT-RENDER", "render", "render must be an object"))
        render = {}
    fps = timeline.get("fps")
    start = timeline.get("frame_start")
    end = timeline.get("frame_end")
    if not isinstance(fps, int) or isinstance(fps, bool) or not 1 <= fps <= 240:
        issues.append(_issue("RPR-MOT-FPS", "timeline.fps", "fps must be an integer from 1 to 240"))
    if (not isinstance(start, int) or isinstance(start, bool) or
            not isinstance(end, int) or isinstance(end, bool) or start < 0 or end < start):
        issues.append(_issue("RPR-MOT-RANGE", "timeline", "frame bounds must satisfy 0 <= start <= end"))
    elif end - start + 1 > MAX_FRAMES:
        issues.append(_issue("RPR-MOT-FRAME-LIMIT", "timeline", "frame range exceeds 250000 frames"))
    for key in ("width", "height"):
        value = render.get(key)
        if not isinstance(value, int) or isinstance(value, bool) or not 1 <= value <= MAX_DIMENSION:
            issues.append(_issue("RPR-MOT-DIMENSION", f"render.{key}", f"{key} must be from 1 to {MAX_DIMENSION}"))
    samples = render.get("samples", 128)
    if not isinstance(samples, int) or isinstance(samples, bool) or not 1 <= samples <= 4096:
        issues.append(_issue("RPR-MOT-SAMPLES", "render.samples", "samples must be an integer from 1 to 4096"))
    if render.get("engine") not in {"CYCLES", "BLENDER_EEVEE_NEXT"}:
        issues.append(_issue("RPR-MOT-ENGINE", "render.engine", "unsupported Blender render engine"))
    if render.get("output_codec") not in {"hevc-main10", "prores-4444"}:
        issues.append(_issue("RPR-MOT-CODEC", "render.output_codec", "unsupported delivery codec"))
    return issues


def run(payload: dict[str, Any]) -> dict[str, Any]:
    data = require_object(payload)
    task = data.get("task", "catalog")
    if task == "catalog":
        return {
            "schema": "reaper.motion-studio.catalog.v1",
            "owner": "DIND",
            "project_schema": "dind.motion-project.v1",
            "tasks": ["catalog", "validate", "plan"],
            "renderers": ["Blender Cycles", "Blender Eevee Next"],
            "encoders": ["FFmpeg HEVC Main 10", "FFmpeg ProRes 4444"],
            "side_effects": "none",
        }
    if task not in {"validate", "plan"}:
        raise ApplicationInputError("task must be catalog, validate or plan")
    project = require_object(data.get("project"), "project")
    issues = _validate(project)
    if task == "validate":
        return {
            "schema": "reaper.motion-studio.validation.v1",
            "ok": not issues,
            "issue_count": len(issues),
            "issues": issues,
            "render_executed": False,
        }
    timeline = project.get("timeline", {})
    start, end = timeline.get("frame_start", 0), timeline.get("frame_end", -1)
    frame_count = end - start + 1 if isinstance(start, int) and isinstance(end, int) else 0
    return {
        "schema": "reaper.motion-studio.plan.v1",
        "status": "blocked" if issues else "ready-for-duck-capability-check",
        "project_schema": "dind.motion-project.v1",
        "frame_count": max(0, frame_count),
        "steps": [
            {"id": "project.validate", "owner": "Reaper", "effect": "none"},
            {"id": "capability.check", "owner": "Duck", "effect": "project-scoped-capability-request"},
            {"id": "scene.render", "owner": "Blender", "effect": "local-render"},
            {"id": "frames.qa", "owner": "DIND", "effect": "local-frame-verification"},
            {"id": "video.encode", "owner": "FFmpeg", "effect": "local-video-write"},
            {"id": "video.verify", "owner": "FFprobe", "effect": "local-stream-read"},
        ],
        "issues": issues,
        "execution_performed": False,
    }
