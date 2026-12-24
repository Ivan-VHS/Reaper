"""Canonical calculation service shared by Kaskad workbench entrypoints."""
from __future__ import annotations

from typing import Any

from . import (
    add,
    compare,
    format_k3,
    k3_depth,
    multiply,
    parse_k3,
    subtract,
    to_groups,
    valuation_1000,
)

MAX_OPERAND_CHARS = 120
OPERATIONS = frozenset({"add", "subtract", "multiply", "compare"})


class WorkbenchInputError(ValueError):
    """Stable, user-facing validation error for a workbench request."""

    def __init__(self, code: str, message: str) -> None:
        self.code = code
        self.message = message
        super().__init__(f"{code}: {message}")


def calculate(left_text: str, right_text: str, operation: str) -> dict[str, Any]:
    """Run one exact K3 operation and return the canonical v1 result record."""
    if not isinstance(left_text, str) or not isinstance(right_text, str):
        raise WorkbenchInputError("K3-WB-E001", "both operands must be text values")
    left_word = left_text.strip()
    right_word = right_text.strip()
    if len(left_word) > MAX_OPERAND_CHARS or len(right_word) > MAX_OPERAND_CHARS:
        raise WorkbenchInputError(
            "K3-WB-E002",
            f"each operand is limited to {MAX_OPERAND_CHARS} characters",
        )
    if operation not in OPERATIONS:
        raise WorkbenchInputError("K3-WB-E003", f"unsupported operation: {operation}")

    try:
        left = parse_k3(left_word)
        right = parse_k3(right_word)
        if operation == "add":
            result_word = add(left_word, right_word)
            value = parse_k3(result_word)
            summary = f"{left_word} + {right_word} = {result_word}"
        elif operation == "subtract":
            result_word = subtract(left_word, right_word)
            value = parse_k3(result_word)
            summary = f"{left_word} - {right_word} = {result_word}"
        elif operation == "multiply":
            result_word = multiply(left_word, right_word)
            value = parse_k3(result_word)
            summary = f"{left_word} × {right_word} = {result_word}"
        else:
            relation = compare(left_word, right_word)
            symbol = "<" if relation < 0 else ">" if relation > 0 else "="
            summary = f"{left_word} {symbol} {right_word}"
            result_word = summary
            value = left
    except (TypeError, ValueError, ArithmeticError) as exc:
        raise WorkbenchInputError("K3-WB-E004", str(exc)) from exc

    details = [
        f"Left integer:  {left}",
        f"Right integer: {right}",
    ]
    if operation == "compare":
        details.append(f"Comparison: {result_word}")
    else:
        details.extend([
            f"Result word:   {result_word}",
            f"Result integer:{value}",
            f"Canonical groups (least-significant first): {to_groups(value)}",
            f"Representation depth: {k3_depth(value)}",
            f"Trailing zero groups: {valuation_1000(value)}",
            f"Round-trip: {parse_k3(format_k3(value)) == value}",
        ])
    return {
        "schema": "kaskad.workbench-result.v1",
        "ok": True,
        "operation": operation,
        "left": left_word,
        "right": right_word,
        "summary": summary,
        "details": "\n".join(details),
    }
