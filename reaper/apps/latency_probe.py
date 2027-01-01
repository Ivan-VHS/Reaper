"""Bounded input adapter for the Reaper-native latency probe application."""
from __future__ import annotations

from pathlib import Path
from typing import Any

from ..errors import ReaperError
from ..runtime import Interpreter
from .common import ApplicationInputError, require_array, require_number


_SOURCE_PATH = Path(__file__).with_suffix(".rpr")


def run(payload: dict[str, Any]) -> dict[str, Any]:
    raw = require_array(payload, "samples_ms")
    samples: list[float] = []
    rejected = 0
    for index, value in enumerate(raw):
        try:
            samples.append(require_number(value, f"samples_ms[{index}]", minimum=0.0))
        except ApplicationInputError:
            rejected += 1
    if not samples:
        raise ApplicationInputError("empty_samples")

    try:
        source = _SOURCE_PATH.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as error:
        raise ApplicationInputError(f"latency_probe_source_unavailable: {error}") from error

    interpreter = Interpreter(output=lambda _line: None)
    interpreter.globals.define("samples_ms", samples)
    interpreter.globals.define("rejected_count", rejected)
    try:
        interpreter.run(source, filename=str(_SOURCE_PATH), engine="treewalk")
    except ReaperError as error:
        raise ApplicationInputError(f"latency_probe_reaper_execution_failed: {error}") from error

    summary = interpreter.globals.get("summary")
    if not isinstance(summary, list) or len(summary) != 8:
        raise ApplicationInputError("latency_probe_invalid_reaper_result")

    return {
        "count": summary[0],
        "rejected": summary[1],
        "min_ms": summary[2],
        "p50_ms": summary[3],
        "p95_ms": summary[4],
        "p99_ms": summary[5],
        "max_ms": summary[6],
        "quantile_method": summary[7],
    }
