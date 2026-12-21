"""Bounded, privacy-aware observation buffer for Reaper :: pipeline stages."""
from __future__ import annotations
from collections import deque
from threading import RLock
from typing import Any, Mapping
import math
import re
import json

_SECRET_KEY = re.compile(r"password|passwd|secret|token|api[_-]?key|access[_-]?key|credential|private[_-]?key", re.I)
_SECRET_VALUE = re.compile(r"(?i)(bearer\s+)[A-Za-z0-9._~+/-]+|\b(sk|pk|ghp|github_pat)_[A-Za-z0-9_]{12,}\b|(password|token|secret|api[_-]?key)\s*[:=]\s*[^,\s]+")

class PipelineTraceError(ValueError):
    """Invalid trace limits or sequence cursor."""

def _safe_value(value: Any, *, depth: int, max_depth: int, max_items: int, max_text: int) -> Any:
    if depth > max_depth:
        return "<depth-limit>"
    if value is None or isinstance(value, (bool, int)):
        return value
    if isinstance(value, float):
        return value if math.isfinite(value) else str(value)
    if isinstance(value, str):
        text = value[:max_text]
        text = _SECRET_VALUE.sub(lambda match: (match.group(1) or "") + "<redacted>", text)
        return text + ("…" if len(value) > max_text else "")
    if isinstance(value, Mapping):
        result = {}
        for index, (key, item) in enumerate(value.items()):
            if index >= max_items:
                result["…"] = "<item-limit>"
                break
            name = str(key)[:80]
            result[name] = "<redacted>" if _SECRET_KEY.search(name) else _safe_value(
                item, depth=depth+1, max_depth=max_depth, max_items=max_items, max_text=max_text)
        return result
    if isinstance(value, (list, tuple, set, frozenset)):
        values = list(value)
        result = [_safe_value(item, depth=depth+1, max_depth=max_depth, max_items=max_items, max_text=max_text)
                  for item in values[:max_items]]
        if len(values) > max_items:
            result.append("<item-limit>")
        return result
    return {"opaque_type": type(value).__name__}

class PipelineTraceBuffer:
    def __init__(self, max_events: int = 256, max_value_chars: int = 2048, max_depth: int = 4, max_items: int = 24) -> None:
        if not 1 <= max_events <= 4096 or not 64 <= max_value_chars <= 16384:
            raise PipelineTraceError("trace limits are outside the permitted range")
        if not 1 <= max_depth <= 8 or not 1 <= max_items <= 128:
            raise PipelineTraceError("trace structure limits are outside the permitted range")
        self.max_events, self.max_value_chars = max_events, max_value_chars
        self.max_depth, self.max_items = max_depth, max_items
        self._events: deque[dict[str, Any]] = deque(maxlen=max_events)
        self._sequence, self._lock = 0, RLock()

    def clear(self) -> None:
        with self._lock:
            self._events.clear()
            self._sequence = 0

    def observe(self, stage_id: str, stage_name: str, before: Any, after: Any, token: Any = None, call_stack: Any = ()) -> dict[str, Any]:
        if not isinstance(stage_id, str) or not stage_id.strip() or not isinstance(stage_name, str) or not stage_name.strip():
            raise PipelineTraceError("stage identity and name must be non-empty")
        stage_id, stage_name = stage_id[:512], stage_name[:128]
        span = getattr(token, "span", None) if token is not None else None
        location = None
        if span is not None:
            location = {"source_id": str(getattr(span, "source_id", ""))[:512],
                "start": getattr(span, "start", None), "end": getattr(span, "end", None),
                "byte_start": getattr(span, "byte_start", None), "byte_end": getattr(span, "byte_end", None),
                "line": getattr(token, "line", None), "column": getattr(token, "column", None)}
        with self._lock:
            self._sequence += 1
            event = {"sequence": self._sequence, "stage_id": stage_id, "stage_name": stage_name,
                "location": location,
                "call_stack": [str(x)[:128] for x in list(call_stack)[:32]] if isinstance(call_stack, (list, tuple)) else [],
                "before": _safe_value(before, depth=0, max_depth=self.max_depth, max_items=self.max_items, max_text=self.max_value_chars),
                "after": _safe_value(after, depth=0, max_depth=self.max_depth, max_items=self.max_items, max_text=self.max_value_chars)}
            if len(json.dumps(event, ensure_ascii=False, separators=(",", ":")).encode("utf-8")) > 12288:
                event["before"] = event["after"] = "<event-size-limit>"
            self._events.append(event)
            return dict(event)

    def snapshot(self, after_sequence: int = 0, limit: int = 100) -> dict[str, Any]:
        if type(after_sequence) is not int or after_sequence < 0:
            raise PipelineTraceError("after_sequence must be a non-negative integer")
        if type(limit) is not int or not 1 <= limit <= 200:
            raise PipelineTraceError("limit must be between 1 and 200")
        with self._lock:
            retained = list(self._events)
            events = [dict(x) for x in retained if x["sequence"] > after_sequence][:limit]
            oldest = retained[0]["sequence"] if retained else self._sequence + 1
            return {"events": events, "next_sequence": events[-1]["sequence"] if events else after_sequence,
                    "latest_sequence": self._sequence, "truncated": after_sequence < oldest-1, "retained": len(retained)}
