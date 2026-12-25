"""Bounded input adapter for the Reaper-native game resource policy."""
from __future__ import annotations

from pathlib import Path
from typing import Any

from reaper.errors import ReaperError
from reaper.runtime import Interpreter

from .application_input import ApplicationInputError, optional_number, require_object


_SOURCE_PATH = Path(__file__).with_suffix(".rpr")


def run(payload: dict[str, Any]) -> dict[str, Any]:
    hardware = require_object(payload.get("hardware"), "hardware")
    gpu_temp = optional_number(
        hardware, "gpu_temp_c", 0.0, minimum=-20.0, maximum=150.0
    )
    cpu_load = optional_number(
        hardware, "cpu_load_pct", 0.0, minimum=0.0, maximum=100.0
    )
    vram_free = optional_number(hardware, "vram_free_mb", 0.0, minimum=0.0)

    try:
        source = _SOURCE_PATH.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as error:
        raise ApplicationInputError(
            f"game_tuner_source_unavailable: {type(error).__name__}"
        ) from error

    interpreter = Interpreter(output=lambda _line: None)
    interpreter.globals.define("gpu_temp_c", gpu_temp)
    interpreter.globals.define("cpu_load_pct", cpu_load)
    interpreter.globals.define("vram_free_mb", vram_free)
    try:
        interpreter.run(source, filename=str(_SOURCE_PATH), engine="treewalk")
        decision = interpreter.globals.get("profile")
    except ReaperError as error:
        raise ApplicationInputError(
            f"game_tuner_reaper_execution_failed: {error}"
        ) from error

    if (
        not isinstance(decision, list)
        or len(decision) != 4
        or not isinstance(decision[0], str)
        or type(decision[1]) is not int
        or not isinstance(decision[2], str)
        or not isinstance(decision[3], str)
    ):
        raise ApplicationInputError("game_tuner_invalid_reaper_result")

    return {
        "profile": {
            "preset": decision[0],
            "fps_cap": decision[1],
            "io_priority": decision[2],
            "reason": decision[3],
        },
        "observed": {
            "gpu_temp_c": gpu_temp,
            "cpu_load_pct": cpu_load,
            "vram_free_mb": vram_free,
        },
        "applied": False,
        "scope": "recommendation_only",
    }
