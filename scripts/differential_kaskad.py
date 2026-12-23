#!/usr/bin/env python3
"""Differential tests for Kaskad's pure K3 algorithms.

The Python package is the reference implementation. The same deterministic
cases are serialized to JSON, executed by the Reaper source runner, and
compared after normalizing only transport-specific tuple/Fraction/infinity
representations. Python originals are never deleted by this test.
"""
from __future__ import annotations

import argparse
import json
import math
import random
import subprocess
import sys
from fractions import Fraction
from pathlib import Path
from typing import Any, Callable

OPERATIONS: dict[str, Callable[..., Any]] = {}


def normalize(value: Any) -> Any:
    if isinstance(value, Fraction):
        return [value.numerator, value.denominator]
    if isinstance(value, tuple):
        return [normalize(item) for item in value]
    if isinstance(value, list):
        return [normalize(item) for item in value]
    if isinstance(value, dict):
        return {str(key): normalize(item) for key, item in value.items()}
    if isinstance(value, float) and math.isinf(value):
        return "infinity" if value > 0 else "-infinity"
    return value


def python_result(operation: str, arguments: list[Any]) -> list[Any]:
    function = OPERATIONS[operation]
    try:
        return [True, normalize(function(*arguments))]
    except TypeError:
        return [False, "type_error"]
    except (ValueError, ArithmeticError):
        return [False, "value_error"]


def build_operations(reference_root: Path) -> None:
    source_root = reference_root / "src"\n    sys.path.insert(0, str(source_root if source_root.is_dir() else reference_root))
    from kaskad_k3 import (
        add, compare, divmod_radix, distance_1000, equal, evaluate_coefficients,
        format_k3, k3_depth, low_groups, multiply, normalize as k3_normalize,
        parse_k3, parse_k3_pad, parse_k3_raw, residue, subtract, to_groups,
        valuation_1000, congruent_mod_radix_power,
    )
    from kaskad_k3.arithmetic import (
        is_unit_mod_radix, modular_inverse_radix_power, shift_coefficients,
    )

    OPERATIONS.update({
        "parse": parse_k3,
        "format": format_k3,
        "to_groups": to_groups,
        "coefficients": evaluate_coefficients,
        "normalize": k3_normalize,
        "add": add,
        "subtract": subtract,
        "multiply": multiply,
        "compare": compare,
        "divmod": divmod_radix,
        "residue": residue,
        "congruent": congruent_mod_radix_power,
        "valuation": valuation_1000,
        "distance": distance_1000,
        "depth": k3_depth,
        "low_groups": low_groups,
        "equal": equal,
        "shift": shift_coefficients,
        "is_unit": is_unit_mod_radix,
        "inverse": modular_inverse_radix_power,
        "parse_pad": parse_k3_pad,
        "parse_raw": parse_k3_raw,
    })


def make_cases() -> list[dict[str, Any]]:
    cases: list[dict[str, Any]] = []

    def add_case(operation: str, *arguments: Any) -> None:
        cases.append({
            "id": f"case-{len(cases):05d}",
            "op": operation,
            "args": list(arguments),
        })

    # Canonical and signed text coverage, including implicit low zero groups.
    edge_values = [
        0, 1, -1, 7, -7, 999, -999, 1000, -1000, 1005, -1005,
        1_000_000, -1_000_000, 50_000_001, -50_000_001,
        999_999_999, -999_999_999, 10**100, -(10**100 + 50_000_001),
        999 * 1000**12 + 7,
    ]
    for value in edge_values:
        word = OPERATIONS["format"](value)
        add_case("parse", word)
        add_case("format", value)
        add_case("to_groups", value)
        add_case("depth", value)
        add_case("valuation", value)
        add_case("divmod", value)
        add_case("low_groups", value, 5)
    add_case("valuation", 0)

    invalid_words = [
        "", "-", "+1", "00", "000", "01k2", "1000", "k5", "1kk2",
        "1k0", "1k00k", "1 k2", "1K2", "1k-2", "0k", "-0", "-00",
    ]
    for word in invalid_words:
        add_case("parse", word)
    for value in (True, 1.0, "3", None):
        add_case("format", value)
        add_case("to_groups", value)
        add_case("depth", value)
        add_case("valuation", value)
        add_case("divmod", value)
    add_case("parse", 42)
    add_case("parse", True)
    add_case("parse", None)

    # Coefficient evaluation and Euclidean carry normalization.
    coefficient_cases = [
        [], [0], [1000], [-1, 1], [0, -1], [1000, -1],
        [0, 0, -1], [999, 999], [1, 0, 50], [-999, 1001],
        [1, -1000, 1],
    ]
    for coefficients in coefficient_cases:
        add_case("coefficients", coefficients)
        add_case("normalize", coefficients)
    for invalid in (None, "123", [True], [1.0], [1, "2"]):
        add_case("coefficients", invalid)
        add_case("normalize", invalid)

    # Deterministic generated arithmetic; no external randomness or timestamps.
    rng = random.Random(20261223)
    generated_values = [rng.randint(-(10**30), 10**30) for _ in range(80)]
    for value in generated_values:
        add_case("parse", OPERATIONS["format"](value))
        add_case("format", value)
        add_case("to_groups", value)
        add_case("depth", value)
        add_case("valuation", value)
        add_case("residue", value, rng.randint(0, 5))
        add_case("divmod", value)
    arithmetic_values = edge_values[:16] + generated_values[:32]
    for _ in range(100):
        left, right = rng.sample(arithmetic_values, 2)
        left_word = OPERATIONS["format"](left)
        right_word = OPERATIONS["format"](right)
        add_case("add", left_word, right_word)
        add_case("subtract", left_word, right_word)
        add_case("multiply", left_word, right_word)
        add_case("compare", left_word, right_word)
        add_case("equal", left_word, right_word)
        depth = rng.randint(0, 5)
        add_case("congruent", left, right, depth)
        add_case("distance", left, right)

    # Exact modular arithmetic and invalid-domain cases.
    for value in (-2001, -1001, -1, 0, 1, 999, 1000, 1001, 2001):
        for depth in (0, 1, 2, 4):
            add_case("residue", value, depth)
            add_case("low_groups", value, depth)
    for args in ((1, -1), (1, True), (1.0, 1)):
        add_case("residue", *args)
    add_case("residue", 3, -1)
    add_case("low_groups", 3, -1)
    add_case("low_groups", True, 1)
    add_case("congruent", 1000, 0, 1)
    add_case("congruent", -1, 999, 1)
    add_case("congruent", 10, 1, -1)
    add_case("distance", 0, 0)
    add_case("distance", -1, 999)
    add_case("distance", True, 1)

    # Strict K3-PAD and K3-RAW are separate import/operand profiles.
    for word in ("0", "1", "1k2", "1k002", "1k00k", "-1k005", "999k999"):
        add_case("parse_pad", word)
    for word in ("", "-", "0k", "000", "1k0", "1k000", "1kk2", "00k1", "1k1000", "-0"):
        add_case("parse_pad", word)
    add_case("parse_pad", 7)
    for word in ("0", "5k0", "999k999", "1k0k1"):
        add_case("parse_raw", word)
    for word in ("", "-", "01k2", "1k", "1kk2", "1000", "1k00"):
        add_case("parse_raw", word)
    add_case("parse_raw", None)

    # Positional shifts and modular units / inverses.
    for coefficients, positions in (
        ([], 0), ([1, 0, 50], 1), ([-1, 2], 3), ([1000, -1000], 0),
    ):
        add_case("shift", coefficients, positions)
    for args in (([1], -1), ([True], 1), ("x", 1), ([1], 10001)):
        add_case("shift", *args)
    for value in (-1001, -7, -1, 0, 1, 3, 7, 999, 1000, 1001, 2, 5, 10):
        add_case("is_unit", value)
        for depth in (1, 2, 3):
            add_case("inverse", value, depth)
    add_case("is_unit", True)
    add_case("inverse", 7, 0)
    add_case("inverse", 7, 1025)
    add_case("inverse", True, 2)

    return cases


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--python-root", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()

    repo_root = args.repo_root.resolve()
    reference_root = args.python_root.resolve()
    runner = args.runner.resolve()
    build = repo_root / "build"
    build.mkdir(parents=True, exist_ok=True)

    build_operations(reference_root)
    cases = make_cases()
    cases_path = build / "kaskad-cases.json"
    output_path = build / "kaskad-rpr-output.json"
    cases_path.write_text(
        json.dumps(cases, ensure_ascii=False, separators=(",", ":")) + "\n",
        encoding="utf-8",
    )
    output_path.unlink(missing_ok=True)

    completed = subprocess.run(
        [sys.executable, "-m", "reaper", str(runner)],
        cwd=repo_root,
        text=True,
        capture_output=True,
        timeout=180,
        check=False,
    )
    if completed.returncode != 0:
        raise SystemExit(
            "Reaper runner failed.\n"
            f"stdout:\n{completed.stdout}\n"
            f"stderr:\n{completed.stderr}"
        )
    if "KASKAD_REAPER_DIFFERENTIAL_READY" not in completed.stdout:
        raise SystemExit(
            "Reaper runner did not emit its completion marker.\n"
            f"stdout:\n{completed.stdout}\n"
            f"stderr:\n{completed.stderr}"
        )
    if not output_path.is_file():
        raise SystemExit("Reaper runner did not create build/kaskad-rpr-output.json")

    raw_outputs = json.loads(output_path.read_text(encoding="utf-8"))
    actual = {identifier: result for identifier, result in raw_outputs}
    mismatches: list[dict[str, Any]] = []
    for item in cases:
        expected = python_result(item["op"], item["args"])
        observed = actual.get(item["id"])
        if observed != expected:
            mismatches.append({
                "id": item["id"],
                "operation": item["op"],
                "arguments": item["args"],
                "python": expected,
                "reaper": observed,
            })

    if mismatches:
        print(json.dumps({
            "schema": "kaskad.python-reaper-differential.v1",
            "status": "MISMATCH",
            "cases": len(cases),
            "mismatches": len(mismatches),
            "examples": mismatches[:25],
        }, ensure_ascii=False, indent=2))
        return 1

    print(json.dumps({
        "schema": "kaskad.python-reaper-differential.v1",
        "status": "PASS",
        "cases": len(cases),
        "mismatches": 0,
        "seed": 20261223,
        "python_reference": "Kaskad/src/kaskad_k3",
        "reaper_module": "ecosystem/kaskad/k3_core.rpr",
    }, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
