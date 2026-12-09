"""OCTA-8 v2 semantic companion envelopes for the Reaper reference runtime.

Version 1 remains wire-compatible and unchanged. Version 2 adds semantic scalar
kinds, node annotations, stable node IDs, references, sets and JSON sidecars.
"""
from __future__ import annotations

import base64
import hashlib
import json
import math
import re
import struct
from collections.abc import Mapping
from dataclasses import dataclass
from datetime import date, datetime, timedelta
from decimal import Decimal, InvalidOperation
from enum import Enum
from typing import Any
from urllib.parse import urlsplit
from uuid import UUID

SCHEMA = "ivan-vhs.octa8.v2"
KINDS = (
    "null", "boolean", "integer", "number", "text", "bytes", "sequence",
    "record", "decimal", "date", "datetime", "duration", "uuid", "uri",
    "set", "ref", "enum",
)
INTEGER_TYPES = {
    "i8": (-(2**7), 2**7 - 1), "u8": (0, 2**8 - 1),
    "i16": (-(2**15), 2**15 - 1), "u16": (0, 2**16 - 1),
    "i32": (-(2**31), 2**31 - 1), "u32": (0, 2**32 - 1),
    "i64": (-(2**63), 2**63 - 1), "u64": (0, 2**64 - 1),
}
FLOAT_TYPES = {"f32", "f64"}
MAX_DEPTH, MAX_NODES = 64, 100_000
MAX_TEXT_BYTES, MAX_BYTES = 1_048_576, 16 * 1024 * 1024
_ID_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_.:-]{0,127}$")
_REF_ID_RE = re.compile(r"^@[A-Za-z0-9][A-Za-z0-9_.:-]{0,127}$")
_DURATION_RE = re.compile(
    r"^-?P(?=\d|T\d)(?:\d+Y)?(?:\d+M)?(?:\d+D)?"
    r"(?:T(?:\d+H)?(?:\d+M)?(?:\d+(?:\.\d+)?S)?)?$"
)


class Octa8V2Error(ValueError):
    """Invalid OCTA-8 v2 value, annotation, reference or envelope."""


@dataclass(frozen=True, slots=True)
class Octa8Typed:
    type_name: str | None
    value: Any
    meta: Mapping[str, Any] | None = None
    node_id: str | None = None


@dataclass(frozen=True, slots=True)
class Octa8Reference:
    target: str


@dataclass(frozen=True, slots=True)
class Octa8Set:
    items: tuple[Any, ...]


def octa8_typed(type_name: str, value: Any, meta: Mapping[str, Any] | None = None,
                 node_id: str | None = None) -> Octa8Typed:
    if not isinstance(type_name, str) or type_name not in set(INTEGER_TYPES) | FLOAT_TYPES | set(KINDS):
        raise Octa8V2Error("unknown OCTA-8 v2 type tag")
    return Octa8Typed(type_name, value, meta, node_id)


def octa8_annotate(value: Any, meta: Mapping[str, Any], node_id: str | None = None) -> Octa8Typed:
    return Octa8Typed(None, value, meta, node_id)


def octa8_ref(target: str) -> Octa8Reference:
    if not isinstance(target, str) or not target or len(target.encode("utf-8")) > 4096:
        raise Octa8V2Error("reference target must be non-empty bounded text")
    if target.startswith("#"):
        if target != "#" and not target.startswith("#/"):
            raise Octa8V2Error("internal reference must use a JSON Pointer fragment")
    elif target.startswith("@"):
        if not _REF_ID_RE.fullmatch(target):
            raise Octa8V2Error("invalid stable node reference")
    else:
        _validate_uri(target)
    return Octa8Reference(target)


def _text(value: Any, label: str = "text") -> str:
    if not isinstance(value, str):
        raise Octa8V2Error(f"{label} must be text")
    try:
        size = len(value.encode("utf-8"))
    except UnicodeEncodeError as exc:
        raise Octa8V2Error(f"{label} is not valid UTF-8") from exc
    if size > MAX_TEXT_BYTES:
        raise Octa8V2Error(f"{label} exceeds the UTF-8 byte limit")
    return value


def _validate_uri(value: Any) -> str:
    value = _text(value, "URI")
    if len(value.encode("utf-8")) > 4096:
        raise Octa8V2Error("URI exceeds the 4 KiB limit")
    if any(ord(ch) < 0x20 or ch.isspace() for ch in value):
        raise Octa8V2Error("URI must not contain whitespace or control characters")
    try:
        urlsplit(value)
    except ValueError as exc:
        raise Octa8V2Error("invalid URI") from exc
    if not value:
        raise Octa8V2Error("URI cannot be empty")
    return value


def _metadata(value: Any, depth: int = 0, budget: list[int] | None = None) -> Any:
    if budget is None:
        budget = [0]
    budget[0] += 1
    if depth > 8:
        raise Octa8V2Error("annotation nesting limit exceeded")
    if budget[0] > 10_000:
        raise Octa8V2Error("annotation item limit exceeded")
    if value is None or type(value) is bool:
        return value
    if type(value) is int:
        if not -(2**53 - 1) <= value <= 2**53 - 1:
            raise Octa8V2Error("annotation integers must be JSON-safe")
        return value
    if type(value) is float:
        if not math.isfinite(value):
            raise Octa8V2Error("annotations cannot contain non-finite numbers")
        return value
    if isinstance(value, str):
        return _text(value, "annotation text")
    if isinstance(value, (list, tuple)):
        if len(value) > 1024:
            raise Octa8V2Error("annotation list is too large")
        return [_metadata(item, depth + 1, budget) for item in value]
    if isinstance(value, Mapping):
        if len(value) > 1024 or any(not isinstance(k, str) or len(k) > 128 for k in value):
            raise Octa8V2Error("annotations require bounded text keys")
        for key in value:
            _text(key, "annotation key")
        return {k: _metadata(value[k], depth + 1, budget) for k in sorted(value)}
    raise Octa8V2Error("annotations must contain JSON-compatible scalar/container values")


def _duration_text(value: timedelta) -> str:
    micros = (value.days * 86400 + value.seconds) * 1_000_000 + value.microseconds
    sign = "-" if micros < 0 else ""
    seconds = Decimal(abs(micros)) / Decimal(1_000_000)
    formatted = format(seconds, "f")
    if "." in formatted:
        formatted = formatted.rstrip("0").rstrip(".")
    return f"{sign}PT{formatted}S"


def _decimal_text(value: Any) -> str:
    if not isinstance(value, (Decimal, str)):
        raise Octa8V2Error("decimal requires Decimal or exact decimal text")
    try:
        number = value if isinstance(value, Decimal) else Decimal(value)
    except (InvalidOperation, ValueError) as exc:
        raise Octa8V2Error("decimal value is invalid") from exc
    if not number.is_finite():
        raise Octa8V2Error("decimal value must be finite")
    sign, digits, exponent = number.as_tuple()
    if exponent >= 0:
        estimated = len(digits) + exponent + sign
    else:
        integer_digits = max(1, len(digits) + exponent)
        estimated = integer_digits + 1 + (-exponent) + sign
    if estimated > MAX_TEXT_BYTES:
        raise Octa8V2Error("decimal value exceeds the text byte limit")
    result = format(number, "f")
    _text(result, "decimal")
    return result


def _validate_typed(type_name: str, value: Any) -> tuple[str, Any, dict[str, Any]]:
    extra_meta: dict[str, Any] = {}
    if type_name in INTEGER_TYPES:
        if isinstance(value, str) and re.fullmatch(r"-?(?:0|[1-9][0-9]*)", value):
            value = int(value)
        if type(value) is not int:
            raise Octa8V2Error(f"{type_name} requires an integer (boolean is not an integer)")
        lo, hi = INTEGER_TYPES[type_name]
        if not lo <= value <= hi:
            raise Octa8V2Error(f"integer is outside the {type_name} range")
        return "integer", value, {"type": type_name}
    if type_name in FLOAT_TYPES:
        if type(value) not in (int, float) or isinstance(value, bool) or not math.isfinite(float(value)):
            raise Octa8V2Error(f"{type_name} requires a finite number")
        number = float(value)
        if type_name == "f32":
            try:
                number = struct.unpack("!f", struct.pack("!f", number))[0]
            except OverflowError as exc:
                raise Octa8V2Error("number is outside the f32 range") from exc
        return "number", number, {"type": type_name}
    if type_name == "decimal":
        return "decimal", _decimal_text(value), extra_meta
    if type_name == "date":
        if isinstance(value, datetime):
            raise Octa8V2Error("date must not be a datetime")
        if isinstance(value, date):
            value = value.isoformat()
        try:
            return "date", date.fromisoformat(_text(value, "date")).isoformat(), extra_meta
        except ValueError as exc:
            raise Octa8V2Error("date must use YYYY-MM-DD") from exc
    if type_name == "datetime":
        if isinstance(value, datetime):
            if value.tzinfo is None or value.utcoffset() is None:
                raise Octa8V2Error("datetime requires an explicit timezone offset")
            value = value.isoformat()
        value = _text(value, "datetime")
        try:
            parsed = datetime.fromisoformat(value.replace("Z", "+00:00"))
        except ValueError as exc:
            raise Octa8V2Error("datetime must be ISO-8601/RFC-3339") from exc
        if parsed.tzinfo is None or parsed.utcoffset() is None:
            raise Octa8V2Error("datetime requires an explicit timezone offset")
        return "datetime", parsed.isoformat().replace("+00:00", "Z"), extra_meta
    if type_name == "duration":
        if isinstance(value, timedelta):
            value = _duration_text(value)
        value = _text(value, "duration")
        if not _DURATION_RE.fullmatch(value):
            raise Octa8V2Error("duration must use the ISO-8601 duration form")
        return "duration", value, extra_meta
    if type_name == "uuid":
        try:
            parsed = value if isinstance(value, UUID) else UUID(_text(value, "UUID"))
        except (ValueError, TypeError, AttributeError) as exc:
            raise Octa8V2Error("UUID value is invalid") from exc
        return "uuid", str(parsed), extra_meta
    if type_name == "uri":
        return "uri", _validate_uri(value), extra_meta
    if type_name == "ref":
        target = value.target if isinstance(value, Octa8Reference) else value
        return "ref", octa8_ref(target).target, extra_meta
    if type_name == "bytes":
        if isinstance(value, (bytes, bytearray, memoryview)):
            if len(value) > MAX_BYTES:
                raise Octa8V2Error("byte sequence exceeds the OCTA-8 size limit")
            return "bytes", base64.b64encode(bytes(value)).decode("ascii"), extra_meta
        if isinstance(value, str):
            if len(value) > ((MAX_BYTES + 2) // 3) * 4:
                raise Octa8V2Error("base64 text exceeds the OCTA-8 byte limit")
            try:
                raw_bytes = base64.b64decode(value.encode("ascii"), validate=True)
            except (UnicodeEncodeError, ValueError) as exc:
                raise Octa8V2Error("bytes kind contains invalid base64") from exc
            if len(raw_bytes) > MAX_BYTES or base64.b64encode(raw_bytes).decode("ascii") != value:
                raise Octa8V2Error("bytes kind contains non-canonical base64")
            return "bytes", value, extra_meta
        raise Octa8V2Error("bytes requires byte data or canonical base64 text")
    if type_name == "enum":
        if isinstance(value, Enum):
            extra_meta["enum_type"] = f"{type(value).__module__}.{type(value).__qualname__}"
            value = value.name
        member = _text(value, "enum member")
        if not member:
            raise Octa8V2Error("enum member cannot be empty")
        return "enum", member, extra_meta
    if type_name == "set":
        if not isinstance(value, (set, frozenset, list, tuple)):
            raise Octa8V2Error("set requires a collection")
        return "set", value, extra_meta
    if type_name in KINDS:
        if type_name == "ref":
            return _validate_typed("ref", value)
        if type_name == "set":
            return _validate_typed("set", value)
        return type_name, value, extra_meta
    raise Octa8V2Error("unsupported semantic type")


def _infer(value: Any) -> tuple[str, Any, dict[str, Any]]:
    if value is None:
        return "null", None, {}
    if type(value) is bool:
        return "boolean", value, {}
    if type(value) is int:
        if not -(2**63) <= value <= 2**64 - 1:
            raise Octa8V2Error("integer is outside the OCTA-8 v2 i64/u64 range")
        if value < -(2**53 - 1) or value > 2**53 - 1:
            return "integer", value, {"type": "i64" if value <= 2**63 - 1 else "u64"}
        return "integer", value, {}
    if type(value) is float:
        if not math.isfinite(value):
            raise Octa8V2Error("numbers must be finite")
        return "number", value, {}
    if isinstance(value, str):
        return "text", _text(value), {}
    if isinstance(value, (bytes, bytearray, memoryview)):
        if len(value) > MAX_BYTES:
            raise Octa8V2Error("byte sequence exceeds the OCTA-8 size limit")
        return "bytes", base64.b64encode(bytes(value)).decode("ascii"), {}
    if isinstance(value, Decimal):
        return _validate_typed("decimal", value)
    if isinstance(value, datetime):
        return _validate_typed("datetime", value)
    if isinstance(value, date):
        return _validate_typed("date", value)
    if isinstance(value, timedelta):
        return _validate_typed("duration", value)
    if isinstance(value, UUID):
        return _validate_typed("uuid", value)
    if isinstance(value, Octa8Reference):
        return _validate_typed("ref", value)
    if isinstance(value, Enum):
        return _validate_typed("enum", value)
    if isinstance(value, Octa8Set):
        return "set", value.items, {}
    if isinstance(value, (set, frozenset)):
        return "set", value, {}
    if isinstance(value, (list, tuple)):
        return "sequence", value, {}
    if isinstance(value, Mapping):
        if any(not isinstance(key, str) for key in value):
            raise Octa8V2Error("record keys must be UTF-8 text")
        for key in value:
            _text(key, "record key")
        return "record", value, {}
    raise Octa8V2Error(f"unsupported OCTA-8 v2 value type: {type(value).__name__}")


def _set_member_key(node: dict[str, Any]) -> str:
    # Metadata and node IDs describe a scalar; they do not make an equal value
    # a distinct set member.
    identity = {key: node[key] for key in ("kind", "type", "value") if key in node}
    return json.dumps(identity, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False)


def _encode(value: Any, depth: int, budget: list[int], stack: set[int]) -> dict[str, Any]:
    if depth > MAX_DEPTH:
        raise Octa8V2Error("OCTA-8 v2 nesting depth limit exceeded")
    wrapper = value if isinstance(value, Octa8Typed) else None
    if wrapper is not None:
        kind, raw, implied = _infer(wrapper.value) if wrapper.type_name is None else _validate_typed(wrapper.type_name, wrapper.value)
        meta = dict(implied)
        if wrapper.meta is not None:
            if not isinstance(wrapper.meta, Mapping):
                raise Octa8V2Error("node metadata must be a mapping")
            safe_meta = _metadata(wrapper.meta)
            if len(json.dumps(safe_meta, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")) > 65_536:
                raise Octa8V2Error("node metadata exceeds the 64 KiB limit")
            meta.update(safe_meta)
        node_id = wrapper.node_id
    else:
        kind, raw, meta = _infer(value)
        node_id = None
    if node_id is not None and (not isinstance(node_id, str) or not _ID_RE.fullmatch(node_id)):
        raise Octa8V2Error("node id has an invalid format")
    budget[0] += 1
    if budget[0] > MAX_NODES:
        raise Octa8V2Error("OCTA-8 v2 aggregate node limit exceeded")
    node: dict[str, Any] = {"kind": kind}
    if "type" in meta:
        node["type"] = meta.pop("type")
    if node_id is not None:
        node["id"] = node_id
    if wrapper is not None and wrapper.meta is not None:
        user_meta = _metadata(wrapper.meta)
        if "enum_type" in meta and "enum_type" not in user_meta:
            user_meta["enum_type"] = meta["enum_type"]
        if user_meta:
            node["meta"] = user_meta
    elif meta:
        node["meta"] = meta
    if kind in ("sequence", "set", "record"):
        marker = id(raw)
        if marker in stack:
            raise Octa8V2Error("cyclic containers are not supported; use explicit references")
        stack.add(marker)
        try:
            if kind == "record":
                if len(raw) > MAX_NODES:
                    raise Octa8V2Error("record exceeds the item limit")
                encoded = {key: _encode(raw[key], depth + 1, budget, stack) for key in sorted(raw)}
            else:
                if len(raw) > MAX_NODES:
                    raise Octa8V2Error("collection exceeds the item limit")
                values = [_encode(item, depth + 1, budget, stack) for item in raw]
                if kind == "set":
                    if any(item["kind"] in ("sequence", "record", "set") for item in values):
                        raise Octa8V2Error("set members must be scalar values")
                    keys = [_set_member_key(item) for item in values]
                    if len(set(keys)) != len(keys):
                        raise Octa8V2Error("set values must be unique")
                    values = [item for _, item in sorted(zip(keys, values), key=lambda pair: pair[0])]
                encoded = values
        finally:
            stack.remove(marker)
        node["value"] = encoded
    else:
        if kind == "bytes" and len(base64.b64decode(raw)) > MAX_BYTES:
            raise Octa8V2Error("byte sequence exceeds the OCTA-8 size limit")
        if kind == "text":
            _text(raw)
        node["value"] = raw
    return node


def _validate_doc(doc: Any) -> dict[str, Any]:
    if doc is None:
        return {}
    if not isinstance(doc, Mapping):
        raise Octa8V2Error("document metadata must be a mapping")
    result = _metadata(doc)
    for key in result:
        if key not in {"id", "created_at", "source", "schema", "producer", "version", "comment"}:
            raise Octa8V2Error(f"unknown document metadata field: {key}")
    if "id" in result and (not isinstance(result["id"], str) or not _ID_RE.fullmatch(result["id"])):
        raise Octa8V2Error("document id has an invalid format")
    if "created_at" in result:
        _, canonical_created_at, _ = _validate_typed("datetime", result["created_at"])
        result["created_at"] = canonical_created_at
    field_limits = {"source": 4096, "schema": 4096, "producer": 4096, "version": 128, "comment": 16384}
    for field, limit in field_limits.items():
        if field in result and (not isinstance(result[field], str) or len(result[field].encode("utf-8")) > limit):
            raise Octa8V2Error(f"document metadata field {field!r} exceeds its text limit")
    if len(json.dumps(result, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")) > 65_536:
        raise Octa8V2Error("document metadata exceeds the 64 KiB limit")
    return result


def _pointer_parts(pointer: str) -> list[str]:
    if pointer == "#":
        return []
    if not pointer.startswith("#/"):
        raise Octa8V2Error("invalid JSON Pointer reference")
    parts = pointer[2:].split("/")
    decoded = []
    for part in parts:
        if re.search(r"~(?![01])", part):
            raise Octa8V2Error("invalid JSON Pointer escape")
        decoded.append(part.replace("~1", "/").replace("~0", "~"))
    return decoded


def _verify_references(root: dict[str, Any]) -> None:
    ids: dict[str, dict[str, Any]] = {}
    refs: list[str] = []
    def walk(node: dict[str, Any]) -> None:
        node_id = node.get("id")
        if node_id is not None:
            if node_id in ids:
                raise Octa8V2Error(f"duplicate node id: {node_id}")
            ids[node_id] = node
        if node["kind"] == "ref":
            refs.append(node["value"])
        elif node["kind"] == "record":
            for child in node["value"].values(): walk(child)
        elif node["kind"] in ("sequence", "set"):
            for child in node["value"]: walk(child)
    walk(root)
    for target in refs:
        if target.startswith("@"):
            if target[1:] not in ids:
                raise Octa8V2Error(f"unresolved node reference: {target}")
        elif target.startswith("#"):
            current = root
            for part in _pointer_parts(target):
                if current["kind"] == "record" and part in current["value"]:
                    current = current["value"][part]
                elif current["kind"] == "sequence" and part.isdigit() and int(part) < len(current["value"]):
                    current = current["value"][int(part)]
                else:
                    raise Octa8V2Error(f"unresolved JSON Pointer reference: {target}")


def octa8_v2_pack(value: Any, doc: Mapping[str, Any] | None = None) -> dict[str, Any]:
    root = _encode(value, 0, [0], set())
    envelope: dict[str, Any] = {"schema": SCHEMA}
    metadata = _validate_doc(doc)
    if metadata:
        envelope["doc"] = metadata
    envelope["root"] = root
    _validate_node(root, 0, [0], set())
    _verify_references(root)
    return envelope


def _validate_node(node: Any, depth: int, budget: list[int], ids: set[str]) -> None:
    if depth > MAX_DEPTH or not isinstance(node, dict):
        raise Octa8V2Error("invalid node or nesting depth")
    allowed = {"kind", "value", "type", "meta", "id"}
    if set(node) - allowed or not {"kind", "value"}.issubset(node):
        raise Octa8V2Error("invalid OCTA-8 v2 node shape")
    kind = node["kind"]
    if not isinstance(kind, str) or kind not in KINDS:
        raise Octa8V2Error(f"unknown OCTA-8 v2 kind: {kind!r}")
    budget[0] += 1
    if budget[0] > MAX_NODES:
        raise Octa8V2Error("OCTA-8 v2 aggregate node limit exceeded")
    if "id" in node:
        node_id = node["id"]
        if not isinstance(node_id, str) or not _ID_RE.fullmatch(node_id) or node_id in ids:
            raise Octa8V2Error("invalid or duplicate node id")
        ids.add(node_id)
    if "meta" in node:
        if not isinstance(node["meta"], dict):
            raise Octa8V2Error("node metadata must be an object")
        safe_meta = _metadata(node["meta"])
        if len(json.dumps(safe_meta, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")) > 65_536:
            raise Octa8V2Error("node metadata exceeds the 64 KiB limit")
    value, type_name = node["value"], node.get("type")
    if kind == "null" and value is not None: raise Octa8V2Error("null kind must carry null")
    if kind == "boolean" and type(value) is not bool: raise Octa8V2Error("boolean kind must carry boolean")
    if kind == "integer":
        tag = type_name or "i64"
        if tag not in INTEGER_TYPES or type(value) is not int or not INTEGER_TYPES[tag][0] <= value <= INTEGER_TYPES[tag][1]:
            raise Octa8V2Error("integer value does not match its declared width")
    elif kind == "number":
        tag = type_name or "f64"
        if tag not in FLOAT_TYPES or type(value) not in (int, float) or isinstance(value, bool) or not math.isfinite(float(value)):
            raise Octa8V2Error("number value must be finite f32/f64")
    elif kind == "text": _text(value)
    elif kind == "bytes":
        if not isinstance(value, str) or len(value) > ((MAX_BYTES + 2) // 3) * 4: raise Octa8V2Error("invalid bytes payload")
        try: decoded = base64.b64decode(value.encode("ascii"), validate=True)
        except (UnicodeEncodeError, ValueError) as exc: raise Octa8V2Error("invalid base64 bytes payload") from exc
        if len(decoded) > MAX_BYTES or base64.b64encode(decoded).decode("ascii") != value: raise Octa8V2Error("non-canonical base64")
    elif kind == "decimal":
        canonical = _decimal_text(value)
        if canonical != value: raise Octa8V2Error("decimal must use finite canonical fixed-point text")
    elif kind == "date":
        _, canonical_value, _ = _validate_typed("date", value)
        if canonical_value != value: raise Octa8V2Error("date must use canonical YYYY-MM-DD text")
    elif kind == "datetime":
        _, canonical_value, _ = _validate_typed("datetime", value)
        if canonical_value != value: raise Octa8V2Error("datetime must use canonical ISO-8601 text")
    elif kind == "duration": _validate_typed("duration", value)
    elif kind == "uuid":
        try:
            canonical_uuid = str(UUID(_text(value, "UUID")))
        except (ValueError, TypeError, AttributeError) as exc:
            raise Octa8V2Error("UUID value is invalid") from exc
        if canonical_uuid != value: raise Octa8V2Error("UUID must be canonical lowercase text")
    elif kind == "uri": _validate_uri(value)
    elif kind == "ref": octa8_ref(value)
    elif kind == "enum": _text(value, "enum member")
    elif kind in ("sequence", "set"):
        if not isinstance(value, list) or len(value) > MAX_NODES: raise Octa8V2Error("collection value must be a bounded array")
        keys = []
        for child in value:
            _validate_node(child, depth + 1, budget, ids)
            if kind == "set":
                keys.append(_set_member_key(child))
        if kind == "set" and (len(keys) != len(set(keys)) or keys != sorted(keys)):
            raise Octa8V2Error("set values must be unique and canonically sorted")
    elif kind == "record":
        if not isinstance(value, dict) or len(value) > MAX_NODES or any(not isinstance(k, str) for k in value):
            raise Octa8V2Error("record value must be a bounded object with text keys")
        for key in sorted(value): _text(key, "record key"); _validate_node(value[key], depth + 1, budget, ids)
    if kind not in ("integer", "number") and type_name is not None:
        raise Octa8V2Error("type refinement is only valid for integer and number nodes")


def octa8_v2_unpack(envelope: Any) -> Any:
    if not isinstance(envelope, dict) or set(envelope) - {"schema", "doc", "root"} or not {"schema", "root"}.issubset(envelope):
        raise Octa8V2Error("invalid OCTA-8 v2 envelope shape")
    if envelope["schema"] != SCHEMA: raise Octa8V2Error("unsupported OCTA-8 v2 schema")
    if "doc" in envelope and not isinstance(envelope["doc"], Mapping):
        raise Octa8V2Error("document metadata must be an object")
    _validate_doc(envelope.get("doc"))
    ids: set[str] = set()
    _validate_node(envelope["root"], 0, [0], ids)
    _verify_references(envelope["root"])
    def decode(node: dict[str, Any]) -> Any:
        kind, value = node["kind"], node["value"]
        if kind == "bytes": result: Any = base64.b64decode(value)
        elif kind == "decimal": result = Decimal(value)
        elif kind == "date": result = date.fromisoformat(value)
        elif kind == "datetime": result = datetime.fromisoformat(value.replace("Z", "+00:00"))
        elif kind == "duration": result = value
        elif kind == "uuid": result = UUID(value)
        elif kind == "ref": result = Octa8Reference(value)
        elif kind == "sequence": result = [decode(item) for item in value]
        elif kind == "set": result = Octa8Set(tuple(decode(item) for item in value))
        elif kind == "record": result = {key: decode(value[key]) for key in sorted(value)}
        elif kind == "enum": result = value
        else: result = value
        if kind in {"decimal", "date", "datetime", "duration", "uuid", "uri", "enum", "ref"} or any(key in node for key in ("type", "meta", "id")):
            return Octa8Typed(node.get("type") or kind, result, node.get("meta"), node.get("id"))
        return result
    return decode(envelope["root"])


def octa8_v2_validate(envelope: Any) -> bool:
    try:
        octa8_v2_unpack(envelope)
        return True
    except (Octa8V2Error, TypeError, ValueError, OverflowError, InvalidOperation):
        return False


def octa8_v2_digest(envelope: Any) -> str:
    octa8_v2_unpack(envelope)
    wire = json.dumps(envelope, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False)
    return hashlib.sha256(wire.encode("utf-8")).hexdigest()


def _pointer(path: str, key: str | int) -> str:
    token = str(key).replace("~", "~0").replace("/", "~1")
    return path + "/" + token


def octa8_v2_to_json(envelope: Any) -> dict[str, Any]:
    octa8_v2_unpack(envelope)
    types: dict[str, str] = {}
    annotations: dict[str, Any] = {}
    ids: dict[str, str] = {}
    def project(node: dict[str, Any], path: str) -> Any:
        kind, value = node["kind"], node["value"]
        if kind in ("sequence", "set"):
            result = [project(child, _pointer(path, i)) for i, child in enumerate(value)]
        elif kind == "record":
            result = {key: project(value[key], _pointer(path, key)) for key in sorted(value)}
        elif kind == "bytes": result = value
        elif kind == "ref": result = value
        elif kind == "enum": result = value
        elif kind == "integer" and not -(2**53 - 1) <= value <= 2**53 - 1:
            result = str(value)
            types[path or "#"] = node.get("type") or "i64"
        else: result = value
        semantic = node.get("type") or (kind if kind not in ("null", "boolean", "integer", "number", "text", "sequence", "record") else None)
        if semantic: types[path or "#"] = semantic
        if "meta" in node: annotations[path or "#"] = node["meta"]
        if "id" in node: ids[path or "#"] = node["id"]
        return result
    companion = {"schema": SCHEMA, "doc": envelope.get("doc", {}), "types": types,
                 "annotations": annotations, "ids": ids}
    return {"data": project(envelope["root"], ""), "$octa8": companion}


def octa8_v2_from_json(document: Any, companion: Mapping[str, Any] | None = None) -> dict[str, Any]:
    if not isinstance(document, (Mapping, list, str, int, float, bool, type(None))):
        raise Octa8V2Error("JSON document contains an unsupported host value")
    if companion is None and isinstance(document, Mapping) and "$octa8" in document:
        companion = document["$octa8"]
        if set(document) != {"data", "$octa8"}: raise Octa8V2Error("wrapped JSON document must contain only data and $octa8")
        document = document["data"]
    if companion is not None:
        if not isinstance(companion, Mapping) or companion.get("schema") != SCHEMA:
            raise Octa8V2Error("invalid OCTA-8 JSON companion")
        types, annotations, ids = (companion.get(k, {}) for k in ("types", "annotations", "ids"))
        if any(not isinstance(x, Mapping) or len(x) > MAX_NODES for x in (types, annotations, ids)):
            raise Octa8V2Error("companion maps must be bounded objects")
        allowed = {"schema", "doc", "types", "annotations", "ids"}
        if set(companion) - allowed: raise Octa8V2Error("unknown companion fields")
        doc = _validate_doc(companion.get("doc"))
    else:
        types, annotations, ids, doc = {}, {}, {}, {}
    consumed: set[str] = set()
    def build(value: Any, path: str) -> Any:
        key = path or "#"
        type_name = types.get(key)
        meta = annotations.get(key)
        node_id = ids.get(key)
        consumed.add(key)
        if isinstance(value, Mapping): raw = {k: build(v, _pointer(path, k)) for k, v in value.items()}
        elif isinstance(value, list): raw = [build(v, _pointer(path, i)) for i, v in enumerate(value)]
        else: raw = value
        if type_name is not None or meta is not None or node_id is not None:
            return Octa8Typed(type_name, raw, meta, node_id)
        return raw
    wrapped = octa8_v2_pack(build(document, ""), doc)
    expected = set(types) | set(annotations) | set(ids)
    if expected - consumed: raise Octa8V2Error("companion contains paths not present in the JSON payload")
    return wrapped


def octa8_v2_map(envelope: Any, transform: Any) -> dict[str, Any]:
    if not callable(transform): raise Octa8V2Error("OCTA-8 v2 map requires a callable")
    value = octa8_v2_unpack(envelope)
    doc = envelope.get("doc")
    return octa8_v2_pack(transform(value), doc)
