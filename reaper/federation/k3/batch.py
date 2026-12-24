"""Bounded batch execution for exact K3 reference operations."""
from __future__ import annotations

from collections.abc import Mapping, Sequence
from typing import Any, Callable

from . import core

MAX_BATCH_OPERATIONS = 4096


class K3BatchError(ValueError):
    """A batch operation failed, with its stable input index and operation name."""

    def __init__(self, index: int, operation: str, reason: str) -> None:
        self.index = index
        self.operation = operation
        self.reason = reason
        super().__init__(f"operation {index} ({operation}): {reason}")


_OPERATIONS: dict[str, tuple[Callable[..., Any], int, int]] = {
    "add": (core.add, 2, 2),
    "subtract": (core.subtract, 2, 2),
    "multiply": (core.multiply, 2, 2),
    "compare": (core.compare, 2, 2),
    "equal": (core.equal, 2, 2),
    "format": (core.format_k3, 1, 1),
    "parse": (core.parse_k3, 1, 1),
    "normalize": (core.normalize, 1, 1),
    "evaluate_coefficients": (core.evaluate_coefficients, 1, 1),
    "to_groups": (core.to_groups, 1, 1),
    "depth": (core.k3_depth, 1, 1),
    "valuation": (core.valuation_1000, 1, 1),
    "residue": (core.residue, 2, 2),
    "congruent": (core.congruent_mod_radix_power, 3, 3),
    "distance": (core.distance_1000, 2, 2),
    "divmod": (core.divmod_radix, 1, 1),
    "low_groups": (core.low_groups, 2, 2),
    "shift": (core.shift_coefficients, 1, 2),
    "unit": (core.is_unit_mod_radix, 1, 1),
    "parse_padded": (core.parse_k3_pad, 1, 1),
    "parse_raw": (core.parse_k3_raw, 1, 1),
    "serialize": (core.serialize_k3, 1, 1),
    "deserialize": (core.deserialize_k3, 1, 1),
}


def evaluate_batch(
    operations: Sequence[Mapping[str, Any]],
) -> tuple[Any, ...]:
    """Evaluate an ordered, bounded list of K3 operations as one request.

    Each operation is a mapping with exactly two keys: op and args.
    Results preserve operation order and exact Python value types, including
    Fraction. A failing operation aborts the batch and identifies its index;
    no partial result collection is returned.
    """
    if not isinstance(operations, (list, tuple)):
        raise TypeError("K3 batch operations must be a list or tuple")
    if len(operations) > MAX_BATCH_OPERATIONS:
        raise ValueError(
            f"K3 batch exceeds the {MAX_BATCH_OPERATIONS} operation limit"
        )

    results: list[Any] = []
    for index, item in enumerate(operations):
        if not isinstance(item, Mapping):
            raise K3BatchError(index, "<invalid>", "operation entry must be a mapping")
        if set(item.keys()) != {"op", "args"}:
            name = item.get("op")
            label = name if isinstance(name, str) else "<invalid>"
            raise K3BatchError(index, label, "entry must contain exactly op and args")

        name = item["op"]
        arguments = item["args"]
        if not isinstance(name, str) or name not in _OPERATIONS:
            label = name if isinstance(name, str) else "<invalid>"
            raise K3BatchError(index, label, "unknown K3 operation")
        if not isinstance(arguments, (list, tuple)):
            raise K3BatchError(index, name, "args must be a list or tuple")

        function, minimum, maximum = _OPERATIONS[name]
        if not minimum <= len(arguments) <= maximum:
            expected = str(minimum) if minimum == maximum else f"{minimum}..{maximum}"
            raise K3BatchError(
                index, name,
                f"expected {expected} argument(s), received {len(arguments)}",
            )
        try:
            results.append(function(*arguments))
        except (TypeError, ValueError, ArithmeticError, OverflowError) as error:
            raise K3BatchError(index, name, str(error)) from error

    return tuple(results)


__all__ = ["K3BatchError", "MAX_BATCH_OPERATIONS", "evaluate_batch"]
