"""Validation helpers for Reaper's existing namespaced diagnostic families."""
from __future__ import annotations
from dataclasses import dataclass
from typing import Any, Iterable, Mapping
import re

# Supports RPR-E0001, RPR-EFF0001, RPR-V2-0010, RPR-IMP-0001 and RPR-FWK-010-F01.
_CODE = re.compile(r"^RPR-(?=[A-Z0-9-]*[0-9])[A-Z0-9]+(?:-[A-Z0-9]+)*$")
_SEVERITIES = frozenset({"error", "warning", "information", "hint", "block"})

class DiagnosticContractError(ValueError):
    """Diagnostic or catalogue entry violates the shared Reaper contract."""

@dataclass(frozen=True, slots=True)
class DiagnosticRecord:
    code: str
    severity: str
    message: str
    stage: str
    span: Mapping[str, Any] | None = None

def _mapping(value: Any) -> Mapping[str, Any]:
    if isinstance(value, Mapping):
        return value
    to_dict = getattr(value, "to_dict", None)
    if callable(to_dict):
        converted = to_dict()
        if isinstance(converted, Mapping):
            return converted
    raise DiagnosticContractError("diagnostic must be a mapping or expose to_dict()")

def _validate_span(span: Any) -> None:
    if span is None:
        return
    if not isinstance(span, Mapping):
        raise DiagnosticContractError("diagnostic span must be an object")
    has_start = "start" in span
    has_end = "end" in span
    if has_start != has_end:
        raise DiagnosticContractError("diagnostic span offsets must include both start and end")
    if has_start:
        start, end = span["start"], span["end"]
        if type(start) is not int or type(end) is not int:
            raise DiagnosticContractError("diagnostic span offsets must be integers")
        if start < 0 or end < start:
            raise DiagnosticContractError("diagnostic span offsets are invalid")
    if "range" in span:
        area = span["range"]
        if not isinstance(area, Mapping) or not isinstance(area.get("start"), Mapping) or not isinstance(area.get("end"), Mapping):
            raise DiagnosticContractError("diagnostic editor range is malformed")
        for edge in (area["start"], area["end"]):
            line, column = edge.get("line"), edge.get("character")
            if type(line) is not int or type(column) is not int or line < 0 or column < 0:
                raise DiagnosticContractError("diagnostic editor range coordinates are invalid")
        if (area["end"]["line"], area["end"]["character"]) < (area["start"]["line"], area["start"]["character"]):
            raise DiagnosticContractError("diagnostic editor range end precedes start")

def validate_diagnostic(value: Any) -> DiagnosticRecord:
    item = _mapping(value)
    code, severity = item.get("code"), item.get("severity")
    message, stage = item.get("message", item.get("title")), item.get("stage", "catalogue")
    if not isinstance(code, str) or not _CODE.fullmatch(code):
        raise DiagnosticContractError(f"invalid stable diagnostic code: {code!r}")
    if severity not in _SEVERITIES:
        raise DiagnosticContractError(f"invalid diagnostic severity: {severity!r}")
    if not isinstance(message, str) or not message.strip():
        raise DiagnosticContractError("diagnostic message must be non-empty text")
    if not isinstance(stage, str) or not stage.strip():
        raise DiagnosticContractError("diagnostic stage must be non-empty text")
    span = item.get("span")
    _validate_span(span)
    return DiagnosticRecord(code, severity, message, stage, span)

def validate_catalogue(entries: Iterable[Any], retired_codes: Iterable[str] = ()) -> tuple[DiagnosticRecord, ...]:
    records, seen, retired = [], set(), set(retired_codes)
    for raw in entries:
        record = validate_diagnostic(raw)
        if record.code in seen:
            raise DiagnosticContractError(f"duplicate diagnostic code: {record.code}")
        if record.code in retired:
            raise DiagnosticContractError(f"retired diagnostic code cannot be reused: {record.code}")
        seen.add(record.code)
        records.append(record)
    return tuple(records)

def audit_registered_diagnostics(locale: str = "en") -> tuple[DiagnosticRecord, ...]:
    """Validate the active diagnostic catalogue without renumbering existing IDs."""
    from .diagnostic_catalog import diagnostic_definitions
    normalized = []
    for definition in diagnostic_definitions(locale):
        item = dict(definition)
        item["message"] = item.get("title", item.get("summary", "catalogue diagnostic"))
        item["stage"] = item.get("stage", "catalogue")
        normalized.append(item)
    return validate_catalogue(normalized)
