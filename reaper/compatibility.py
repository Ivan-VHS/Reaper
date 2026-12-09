"""Executable cross-language semantic compatibility profile and conformance harness.

A shared JSON wire representation is not sufficient for language compatibility.
This profile defines a narrow typed subset and deterministic vectors. External
language backends remain unverified until a real adapter runs the full vector set.
"""
from __future__ import annotations

import argparse
import base64
import hashlib
import json
import math
import sys
from dataclasses import dataclass
from typing import Any, Callable, Mapping, Sequence

PROFILE_SCHEMA = "ivan-vhs.semantic-compatibility-profile.v1"
REPORT_SCHEMA = "ivan-vhs.semantic-compatibility-report.v1"
PROFILE_ID = "ivan-vhs.typed-core.v1"
I64_MIN = -(2**63)
I64_MAX = 2**63 - 1
MAX_VECTOR_COUNT = 512
MAX_STRING_BYTES = 1024 * 1024
MAX_COLLECTION_ITEMS = 100_000


class CompatibilityError(ValueError):
    """Invalid compatibility value, profile or adapter result."""


def _canonical(value: Any) -> bytes:
    try:
        return json.dumps(value, ensure_ascii=False, sort_keys=True,
                          separators=(",", ":"), allow_nan=False).encode("utf-8")
    except (TypeError, ValueError) as error:
        raise CompatibilityError("compatibility value is not finite canonical JSON") from error


def _i64(value: Any) -> int:
    if isinstance(value, bool) or not isinstance(value, int) or not I64_MIN <= value <= I64_MAX:
        raise CompatibilityError("expected a signed 64-bit integer")
    return value


def _string(value: Any) -> str:
    if not isinstance(value, str):
        raise CompatibilityError("expected a Unicode string")
    try:
        encoded = value.encode("utf-8", errors="strict")
    except UnicodeEncodeError as error:
        raise CompatibilityError("unpaired UTF-16 surrogate is not a Unicode scalar value") from error
    if len(encoded) > MAX_STRING_BYTES:
        raise CompatibilityError("string exceeds the compatibility profile byte limit")
    return value


def _decode(value: Any, expected_type: str | None = None) -> tuple[str, Any]:
    if not isinstance(value, dict) or set(value) != {"type", "value"}:
        raise CompatibilityError("typed value must contain exactly type and value")
    kind, raw = value["type"], value["value"]
    if expected_type is not None and kind != expected_type:
        raise CompatibilityError(f"expected {expected_type}, received {kind}")
    if kind == "i64":
        return kind, _i64(raw)
    if kind == "f64":
        if isinstance(raw, bool) or not isinstance(raw, (int, float)) or not math.isfinite(float(raw)):
            raise CompatibilityError("f64 must be finite")
        number = float(raw)
        # The v1 wire model canonicalizes negative zero to positive zero.
        if number == 0.0:
            number = 0.0
        return kind, number
    if kind == "bool":
        if not isinstance(raw, bool):
            raise CompatibilityError("bool requires a JSON boolean")
        return kind, raw
    if kind == "string":
        return kind, _string(raw)
    if kind == "bytes":
        if not isinstance(raw, str):
            raise CompatibilityError("bytes use canonical base64 text")
        try:
            decoded = base64.b64decode(raw, validate=True)
        except Exception as error:
            raise CompatibilityError("bytes value is not valid base64") from error
        if base64.b64encode(decoded).decode("ascii") != raw:
            raise CompatibilityError("bytes value must use canonical padded base64")
        return kind, decoded
    if kind == "null":
        if raw is not None:
            raise CompatibilityError("null type requires JSON null")
        return kind, None
    if kind == "list":
        if not isinstance(raw, list) or len(raw) > MAX_COLLECTION_ITEMS:
            raise CompatibilityError("list must be a bounded array of typed values")
        return kind, [_decode(item) for item in raw]
    if kind == "record":
        if not isinstance(raw, dict) or len(raw) > MAX_COLLECTION_ITEMS:
            raise CompatibilityError("record must be a bounded object")
        normalized = {}
        for key, item in raw.items():
            normalized[_string(key)] = _decode(item)
        return kind, dict(sorted(normalized.items()))
    raise CompatibilityError(f"unsupported compatibility value type: {kind}")


def _encode(kind: str, value: Any) -> dict[str, Any]:
    if kind == "bytes":
        encoded: Any = base64.b64encode(value).decode("ascii")
    elif kind == "list":
        encoded = [_encode(item_kind, item) for item_kind, item in value]
    elif kind == "record":
        encoded = {key: _encode(item_kind, item) for key, (item_kind, item) in value.items()}
    else:
        encoded = value
    return {"type": kind, "value": encoded}


def _trunc_div(left: int, right: int) -> int:
    if right == 0:
        raise CompatibilityError("division_by_zero")
    if left == I64_MIN and right == -1:
        raise CompatibilityError("integer_overflow")
    quotient = abs(left) // abs(right)
    return -quotient if (left < 0) != (right < 0) else quotient


def evaluate(operation: str, arguments: Sequence[Mapping[str, Any]]) -> dict[str, Any]:
    if not isinstance(operation, str) or not isinstance(arguments, (list, tuple)):
        raise CompatibilityError("operation and argument list are required")
    if len(arguments) > 8:
        raise CompatibilityError("operation argument count exceeds v1 limit")

    if operation == "i64.add":
        if len(arguments) != 2:
            raise CompatibilityError("i64.add expects two arguments")
        left, right = (_decode(arg, "i64")[1] for arg in arguments)
        value = left + right
        if not I64_MIN <= value <= I64_MAX:
            raise CompatibilityError("integer_overflow")
        return _encode("i64", value)

    if operation == "i64.div_trunc":
        if len(arguments) != 2:
            raise CompatibilityError("i64.div_trunc expects two arguments")
        left, right = (_decode(arg, "i64")[1] for arg in arguments)
        return _encode("i64", _trunc_div(left, right))

    if operation in {"bool.and", "bool.or", "bool.xor"}:
        if len(arguments) != 2:
            raise CompatibilityError(f"{operation} expects two arguments")
        left, right = (_decode(arg, "bool")[1] for arg in arguments)
        result = left and right if operation == "bool.and" else (
            left or right if operation == "bool.or" else left != right
        )
        return _encode("bool", result)

    if operation == "string.scalar_length":
        if len(arguments) != 1:
            raise CompatibilityError("string.scalar_length expects one argument")
        string = _decode(arguments[0], "string")[1]
        # Python 3 strings iterate Unicode scalar values; combining marks remain separate.
        return _encode("i64", len(string))

    if operation == "bytes.concat":
        if len(arguments) != 2:
            raise CompatibilityError("bytes.concat expects two arguments")
        left, right = (_decode(arg, "bytes")[1] for arg in arguments)
        return _encode("bytes", left + right)

    if operation == "value.strict_equal":
        if len(arguments) != 2:
            raise CompatibilityError("value.strict_equal expects two arguments")
        left_kind, left_value = _decode(arguments[0])
        right_kind, right_value = _decode(arguments[1])
        return _encode("bool", left_kind == right_kind and left_value == right_value)

    raise CompatibilityError(f"unsupported compatibility operation: {operation}")


@dataclass(frozen=True, slots=True)
class ConformanceResult:
    adapter_id: str
    profile_id: str
    vectors_total: int
    vectors_passed: int
    vectors_failed: int
    status: str
    failures: tuple[dict[str, str], ...]
    report_sha256: str


def default_vectors() -> list[dict[str, Any]]:
    return [
        {"id": "i64-positive-add", "operation": "i64.add",
         "arguments": [{"type": "i64", "value": 40}, {"type": "i64", "value": 2}],
         "expected": {"type": "i64", "value": 42}},
        {"id": "i64-negative-trunc-div", "operation": "i64.div_trunc",
         "arguments": [{"type": "i64", "value": -7}, {"type": "i64", "value": 3}],
         "expected": {"type": "i64", "value": -2}},
        {"id": "i64-min-div-negative-one", "operation": "i64.div_trunc",
         "arguments": [{"type": "i64", "value": I64_MIN}, {"type": "i64", "value": -1}],
         "expected_error": "integer_overflow"},
        {"id": "bool-xor", "operation": "bool.xor",
         "arguments": [{"type": "bool", "value": True}, {"type": "bool", "value": False}],
         "expected": {"type": "bool", "value": True}},
        {"id": "unicode-combining-sequence", "operation": "string.scalar_length",
         "arguments": [{"type": "string", "value": "e\u0301"}],
         "expected": {"type": "i64", "value": 2}},
        {"id": "unicode-astral-scalar", "operation": "string.scalar_length",
         "arguments": [{"type": "string", "value": "🧊"}],
         "expected": {"type": "i64", "value": 1}},
        {"id": "bytes-concat-canonical-base64", "operation": "bytes.concat",
         "arguments": [{"type": "bytes", "value": "YQ=="}, {"type": "bytes", "value": "Yg=="}],
         "expected": {"type": "bytes", "value": "YWI="}},
        {"id": "strict-bool-not-int", "operation": "value.strict_equal",
         "arguments": [{"type": "bool", "value": True}, {"type": "i64", "value": 1}],
         "expected": {"type": "bool", "value": False}},
        {"id": "f64-finite", "operation": "value.strict_equal",
         "arguments": [{"type": "f64", "value": -0.0}, {"type": "f64", "value": 0.0}],
         "expected": {"type": "bool", "value": True}},
        {"id": "division-by-zero", "operation": "i64.div_trunc",
         "arguments": [{"type": "i64", "value": 3}, {"type": "i64", "value": 0}],
         "expected_error": "division_by_zero"},
    ]


def run_conformance(
    adapter_id: str,
    invoke: Callable[[str, Sequence[Mapping[str, Any]]], Mapping[str, Any]],
    vectors: Sequence[Mapping[str, Any]] | None = None,
) -> ConformanceResult:
    if not isinstance(adapter_id, str) or not adapter_id.strip() or len(adapter_id) > 96:
        raise CompatibilityError("adapter_id is required and bounded")
    suite = list(vectors if vectors is not None else default_vectors())
    if not 1 <= len(suite) <= MAX_VECTOR_COUNT:
        raise CompatibilityError(f"vector suite must contain 1..{MAX_VECTOR_COUNT} cases")
    failures: list[dict[str, str]] = []
    passed = 0
    seen: set[str] = set()
    for case in suite:
        vector_id = case.get("id")
        if not isinstance(vector_id, str) or not vector_id or vector_id in seen:
            raise CompatibilityError("vector ids must be unique and non-empty")
        seen.add(vector_id)
        try:
            actual = invoke(case["operation"], case["arguments"])
            if "expected_error" in case:
                failures.append({"vector_id": vector_id, "reason": "expected_error_but_returned_value"})
                continue
            normalized_actual = _encode(*_decode(actual))
            normalized_expected = _encode(*_decode(case["expected"]))
            if _canonical(normalized_actual) != _canonical(normalized_expected):
                failures.append({"vector_id": vector_id, "reason": "semantic_result_mismatch"})
            else:
                passed += 1
        except CompatibilityError as error:
            expected_error = case.get("expected_error")
            if expected_error and str(error) == expected_error:
                passed += 1
            else:
                failures.append({"vector_id": vector_id, "reason": str(error)[:256]})
        except Exception as error:  # adapter boundary: convert failures to a conformance record
            failures.append({"vector_id": vector_id, "reason": f"adapter_exception:{type(error).__name__}"})

    body = {
        "schema": REPORT_SCHEMA,
        "profile_id": PROFILE_ID,
        "adapter_id": adapter_id,
        "vectors_total": len(suite),
        "vectors_passed": passed,
        "vectors_failed": len(failures),
        "status": "PASS" if not failures else "FAIL",
        "failures": failures,
        "external_backend_claim": "not_claimed",
    }
    digest = hashlib.sha256(_canonical(body)).hexdigest()
    return ConformanceResult(
        adapter_id, PROFILE_ID, len(suite), passed, len(failures),
        body["status"], tuple(failures), digest,
    )


def build_profile() -> dict[str, Any]:
    targets = [
        {"language": "Python", "baseline": "Python 3", "status": "reference"},
        {"language": "C", "baseline": "ISO C17", "status": "not_verified"},
        {"language": "C++", "baseline": "ISO C++20", "status": "not_verified"},
        {"language": "Rust", "baseline": "Rust 2021 edition", "status": "not_verified"},
        {"language": "Go", "baseline": "Go language specification", "status": "not_verified"},
        {"language": "Java", "baseline": "Java SE", "status": "not_verified"},
        {"language": "Kotlin", "baseline": "Kotlin language specification", "status": "not_verified"},
        {"language": "CSharp", "baseline": "ECMA-334 / .NET", "status": "not_verified"},
        {"language": "Swift", "baseline": "Swift language reference", "status": "not_verified"},
        {"language": "WebAssembly", "baseline": "Core specification", "status": "not_verified"},
    ]
    return {
        "schema": PROFILE_SCHEMA,
        "profile_id": PROFILE_ID,
        "version": 1,
        "semantic_scope": [
            "signed 64-bit integer overflow and truncating division",
            "typed boolean logic",
            "Unicode scalar-value strings without normalization",
            "canonical base64 byte sequences",
            "strict typed equality",
            "finite IEEE-754 binary64 values with negative-zero normalization",
            "deterministic error classes for overflow and division by zero",
        ],
        "wire_contract": {
            "format": "UTF-8 JSON",
            "typed_values_required": True,
            "integer_range": [I64_MIN, I64_MAX],
            "float_non_finite_allowed": False,
            "string_counting": "Unicode scalar values",
            "string_normalization": "none",
            "bytes_encoding": "RFC 4648 canonical padded base64",
            "record_key_order": "Unicode code-point ascending for canonical hash",
        },
        "conformance_vectors": default_vectors(),
        "targets": targets,
        "support_policy": {
            "toolchain_discovery_is_not_compatibility": True,
            "target_status_requires_full_vector_pass": True,
            "semantic_claim_requires_executed_adapter": True,
            "partial_vector_pass_does_not_establish_profile_compatibility": True,
        },
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="reaper-compatibility")
    parser.add_argument("action", choices=("profile", "vectors", "verify-reference"))
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)
    profile = build_profile()
    if args.action == "profile":
        print(json.dumps(profile, ensure_ascii=False, sort_keys=True, indent=2))
        return 0
    if args.action == "vectors":
        print(json.dumps({"profile_id": PROFILE_ID, "vectors": default_vectors()},
                         ensure_ascii=False, sort_keys=True, indent=2))
        return 0
    result = run_conformance("python-reference", evaluate)
    print(json.dumps({
        "schema": REPORT_SCHEMA, "profile_id": PROFILE_ID,
        "adapter_id": result.adapter_id, "vectors_total": result.vectors_total,
        "vectors_passed": result.vectors_passed, "vectors_failed": result.vectors_failed,
        "status": result.status, "failures": list(result.failures),
        "report_sha256": result.report_sha256,
    }, ensure_ascii=False, sort_keys=True, indent=2))
    return 0 if result.status == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
