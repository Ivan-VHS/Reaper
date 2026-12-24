"""Strict, deterministic JSON codec for the K3 integer representation.

This module owns serialization only. Radix arithmetic and canonical textual
semantics remain in :mod:`kaskad_k3.core`.
"""
from __future__ import annotations

import json

from .core import GROUP_MAX, GROUP_MIN, RADIX, _require_int, to_groups

def _unique_json_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate JSON field: {key}")
        result[key] = value
    return result


def serialize_k3(value: int) -> str:
    """Serialize an integer as deterministic, versioned K3 JSON."""
    number = _require_int(value, "value")
    payload = {
        "format": "K3",
        "version": 1,
        "sign": 0 if number == 0 else (1 if number > 0 else -1),
        "groups": list(to_groups(number)),
    }
    return json.dumps(payload, ensure_ascii=True, separators=(",", ":"))


def deserialize_k3(payload: str) -> int:
    """Decode the strict version-1 canonical K3 JSON representation."""
    if not isinstance(payload, str):
        raise TypeError("payload must be a string")
    try:
        data = json.loads(payload, object_pairs_hook=_unique_json_object)
    except json.JSONDecodeError as exc:
        raise ValueError(f"invalid K3 JSON: {exc.msg}") from exc

    if not isinstance(data, dict):
        raise ValueError("K3 serialization must be a JSON object")
    if set(data) != {"format", "version", "sign", "groups"}:
        raise ValueError("K3 serialization has missing or unknown fields")
    if data["format"] != "K3":
        raise ValueError("unsupported serialization format")
    version = data["version"]
    if isinstance(version, bool) or not isinstance(version, int) or version != 1:
        raise ValueError("unsupported K3 serialization version")

    sign = data["sign"]
    if isinstance(sign, bool) or not isinstance(sign, int) or sign not in (-1, 0, 1):
        raise ValueError("sign must be -1, 0, or 1")
    groups = data["groups"]
    if not isinstance(groups, list) or not groups:
        raise ValueError("groups must be a nonempty JSON array")
    for index, group in enumerate(groups):
        if isinstance(group, bool) or not isinstance(group, int):
            raise ValueError(f"groups[{index}] must be an integer")
        if not GROUP_MIN <= group <= GROUP_MAX:
            raise ValueError(f"groups[{index}] must be between 0 and 999")

    if sign == 0:
        if groups != [0]:
            raise ValueError("zero must use sign 0 and the single group [0]")
        return 0
    if groups[-1] == 0:
        raise ValueError("a nonzero canonical vector must have a nonzero high group")
    magnitude = 0
    for group in reversed(groups):
        magnitude = magnitude * RADIX + group
    if magnitude == 0:
        raise ValueError("nonzero sign cannot encode zero")
    return sign * magnitude
