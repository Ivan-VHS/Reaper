"""Bounded dipteral communication primitives for the Reaper reference runtime.

The names are inspired by dipteran sensory and flight behavior. The operations
are deterministic data transforms; they do not create threads or host effects.
"""
from __future__ import annotations

import math
from collections.abc import Mapping
from typing import Any

_UINT32_MAX = (1 << 32) - 1
_DEFAULT_MAX_ITEMS = 100_000
_DEFAULT_MAX_TEXT = 1_000_000


def _whole_number(value: Any, label: str, *, minimum: int, maximum: int | None = None) -> int:
    if isinstance(value, bool) or not isinstance(value, int):
        raise TypeError(f"{label} must be a whole number")
    if value < minimum:
        raise ValueError(f"{label} must be at least {minimum}")
    if maximum is not None and value > maximum:
        raise ValueError(f"{label} exceeds the maximum value ({maximum})")
    return value


def _text(value: Any, label: str, maximum: int) -> str:
    if not isinstance(value, str):
        raise TypeError(f"{label} must be text")
    if len(value) > maximum:
        raise ValueError(f"{label} exceeds the text length limit ({maximum})")
    return value


def _balanced_ranges(item_count: int, group_count: int) -> list[tuple[int, int]]:
    base, extra = divmod(item_count, group_count)
    ranges: list[tuple[int, int]] = []
    offset = 0
    for index in range(group_count):
        width = base + (1 if index < extra else 0)
        ranges.append((offset, width))
        offset += width
    return ranges


def ommatidator(
    value: Any,
    facet_count: Any,
    max_items: int = _DEFAULT_MAX_ITEMS,
) -> list[dict[str, Any]]:
    """Split a list or string-keyed mapping into stable, balanced facets."""
    facet_count = _whole_number(
        facet_count, "facet_count", minimum=1, maximum=max_items
    )
    if isinstance(value, Mapping):
        if len(value) > max_items:
            raise ValueError(f"collection item limit ({max_items}) exceeded")
        entries = list(value.items())
        if any(not isinstance(key, str) or not key for key, _ in entries):
            raise TypeError("ommatidator mapping keys must be non-empty text")
        source: Any = entries
        is_mapping = True
    elif isinstance(value, (list, tuple)):
        if len(value) > max_items:
            raise ValueError(f"collection item limit ({max_items}) exceeded")
        source = list(value)
        is_mapping = False
    else:
        raise TypeError("ommatidator expects a list, tuple, or mapping")

    result: list[dict[str, Any]] = []
    for index, (offset, count) in enumerate(_balanced_ranges(len(source), facet_count)):
        segment = source[offset:offset + count]
        result.append({
            "facet": index,
            "offset": offset,
            "count": count,
            "value": dict(segment) if is_mapping else segment,
        })
    return result


def saccadator(
    current: Any,
    candidate: Any,
    reason: Any,
    max_text_length: int = _DEFAULT_MAX_TEXT,
) -> dict[str, Any]:
    """Record one explicit hypothesis/context transition without losing its cause."""
    current = _text(current, "current hypothesis", max_text_length)
    candidate = _text(candidate, "candidate hypothesis", max_text_length)
    reason = tarsator(reason, max_text_length)
    if not current.strip() or not candidate.strip():
        raise ValueError("hypotheses must not be empty")
    if not reason.strip():
        raise ValueError("saccadator reason must not be empty")
    return {
        "changed": current != candidate,
        "from": current,
        "to": candidate,
        "reason": reason,
    }


def tarsator(value: Any, max_text_length: int = _DEFAULT_MAX_TEXT) -> str:
    """Normalize line endings and remove ASCII controls and line-end padding."""
    value = _text(value, "tarsator input", max_text_length)
    normalized = value.replace("\r\n", "\n").replace("\r", "\n")
    lines = []
    for line in normalized.split("\n"):
        clean = "".join(
            character
            for character in line
            if character == "\t" or (ord(character) >= 0x20 and ord(character) != 0x7F)
        )
        lines.append(clean.rstrip(" \t"))
    result = "\n".join(lines)
    if len(result) > max_text_length:
        raise ValueError(f"text length limit ({max_text_length}) exceeded")
    return result


def _finite_number(value: Any, label: str) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise TypeError(f"{label} must be a finite number")
    try:
        number = float(value)
    except (OverflowError, ValueError) as error:
        raise ValueError(f"{label} must be a finite number") from error
    if not math.isfinite(number):
        raise ValueError(f"{label} must be a finite number")
    return number


def halterator(goal: Any, observed: Any, tolerance: Any = 0.0) -> dict[str, Any]:
    """Measure numeric deviation from a goal and report whether it is in tolerance."""
    goal_value = _finite_number(goal, "goal")
    observed_value = _finite_number(observed, "observed value")
    tolerance_value = _finite_number(tolerance, "tolerance")
    if tolerance_value < 0.0:
        raise ValueError("tolerance must be non-negative")
    drift = abs(goal_value - observed_value)
    if not math.isfinite(drift):
        raise ValueError("numeric drift exceeds the finite range")
    return {
        "goal": goal_value,
        "observed": observed_value,
        "drift": drift,
        "tolerance": tolerance_value,
        "stable": drift <= tolerance_value,
    }


def proboscidator(value: Any, path: Any, default: Any = None) -> Any:
    """Read an exact dotted path through mappings and numeric list indexes."""
    path = _text(path, "path", _DEFAULT_MAX_TEXT)
    if not path:
        raise ValueError("path must not be empty")
    segments = path.split(".")
    if any(not segment for segment in segments):
        raise ValueError("path segments must not be empty")

    current = value
    for segment in segments:
        if isinstance(current, Mapping):
            if segment not in current:
                return default
            current = current[segment]
            continue
        if isinstance(current, (list, tuple)):
            if not segment.isascii() or not segment.isdigit():
                return default
            index = int(segment, 10)
            if index >= len(current):
                return default
            current = current[index]
            continue
        return default
    return current


def refluxator(attempt: Any, base_delay_ms: Any, max_delay_ms: Any) -> int:
    """Return a capped, deterministic exponential retry delay (attempt is zero-based)."""
    attempt = _whole_number(attempt, "attempt", minimum=0, maximum=_UINT32_MAX)
    base_delay_ms = _whole_number(
        base_delay_ms, "base_delay_ms", minimum=1, maximum=_UINT32_MAX
    )
    max_delay_ms = _whole_number(
        max_delay_ms, "max_delay_ms", minimum=base_delay_ms, maximum=_UINT32_MAX
    )
    if attempt >= max_delay_ms.bit_length():
        return max_delay_ms
    return min(max_delay_ms, base_delay_ms << attempt)


def dipteral_pool(
    values: Any,
    worker_count: Any,
    max_items: int = _DEFAULT_MAX_ITEMS,
) -> list[dict[str, Any]]:
    """Build a stable contiguous worker-dispatch plan; it does not start threads."""
    if not isinstance(values, (list, tuple)):
        raise TypeError("dipteral_pool expects a list or tuple")
    if len(values) > max_items:
        raise ValueError(f"collection item limit ({max_items}) exceeded")
    worker_count = _whole_number(
        worker_count, "worker_count", minimum=1, maximum=max_items
    )

    plan: list[dict[str, Any]] = []
    for worker, (offset, count) in enumerate(_balanced_ranges(len(values), worker_count)):
        plan.append({
            "worker": worker,
            "offset": offset,
            "count": count,
            "items": list(values[offset:offset + count]),
        })
    return plan
