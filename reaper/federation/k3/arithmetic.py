"""Exact radix arithmetic and divisibility metrics for K3."""

from __future__ import annotations

from collections.abc import Iterable
from fractions import Fraction
from math import gcd, inf

from .syntax import (
    RADIX,
    _coerce_coefficients,
    _require_int,
    format_k3,
    parse_k3,
)

def add(left: str, right: str) -> str:
    """Add two canonical K3 integers and return canonical K3 text."""
    return format_k3(parse_k3(left) + parse_k3(right))


def subtract(left: str, right: str) -> str:
    """Subtract two canonical K3 integers and return canonical K3 text."""
    return format_k3(parse_k3(left) - parse_k3(right))


def multiply(left: str, right: str) -> str:
    """Multiply two canonical K3 integers and return canonical K3 text."""
    return format_k3(parse_k3(left) * parse_k3(right))


def valuation_1000(value: int) -> int | float:
    """Return the largest r with 1000**r dividing value; infinity for zero.

    This is a divisibility depth, not a multiplicative p-adic valuation:
    1000 is composite and the function is not additive on products.
    """
    number = abs(_require_int(value, "value"))
    if number == 0:
        return inf

    depth = 0
    while number % RADIX == 0:
        number //= RADIX
        depth += 1
    return depth


def residue(value: int, depth: int) -> int:
    """Return the Euclidean residue modulo 1000**depth."""
    number = _require_int(value, "value")
    depth = _require_int(depth, "depth")
    if depth < 0:
        raise ValueError("depth must be nonnegative")
    return number % (RADIX**depth)


def congruent_mod_radix_power(left: int, right: int, depth: int) -> bool:
    """Return whether left and right agree modulo 1000**depth."""
    left_value = _require_int(left, "left")
    right_value = _require_int(right, "right")
    return residue(left_value - right_value, depth) == 0


def distance_1000(left: int, right: int) -> Fraction:
    """Return the exact K3 divisibility ultrametric distance.

    The result is 0 when the inputs agree and 1000**(-r) otherwise, where r
    is the number of common low-order zero groups in their difference.
    """
    difference = _require_int(left, "left") - _require_int(right, "right")
    if difference == 0:
        return Fraction(0, 1)
    depth = valuation_1000(difference)
    return Fraction(1, RADIX**int(depth))


def compare(left: str, right: str) -> int:
    """Compare canonical K3 integers; return -1, 0, or 1."""
    left_value = parse_k3(left)
    right_value = parse_k3(right)
    return (left_value > right_value) - (left_value < right_value)


def divmod_radix(value: int) -> tuple[int, int]:
    """Return Euclidean quotient and remainder when dividing by 1000."""
    number = _require_int(value, "value")
    return divmod(number, RADIX)


def low_groups(value: int, count: int) -> tuple[int, ...]:
    """Return count least-significant magnitude groups, zero-padded."""
    number = abs(_require_int(value, "value"))
    length = _require_int(count, "count")
    if length < 0:
        raise ValueError("count must be nonnegative")
    groups: list[int] = []
    for _ in range(length):
        number, group = divmod(number, RADIX)
        groups.append(group)
    return tuple(groups)


def equal(left: str, right: str) -> bool:
    """Return whether two canonical K3 words encode the same integer."""
    return compare(left, right) == 0


def shift_coefficients(
    coefficients: Iterable[int], positions: int = 1
) -> tuple[int, ...]:
    """Apply the positional shift S_B by prepending zero coefficients."""
    values = _coerce_coefficients(coefficients)
    shift = _require_int(positions, "positions")
    if shift < 0:
        raise ValueError("positions must be nonnegative")
    return (0,) * shift + values


def is_unit_mod_radix(value: int) -> bool:
    """Test invertibility modulo every positive power of 1000."""
    number = _require_int(value, "value")
    return gcd(number, RADIX) == 1


def modular_inverse_radix_power(value: int, depth: int) -> int:
    """Return value's canonical inverse modulo 1000**depth.

    Because the K3 radix is composite, an inverse exists exactly when
    gcd(value, 1000) == 1. Depth is capped to bound big-integer work.
    """
    number = _require_int(value, "value")
    positions = _require_int(depth, "depth")
    if not 1 <= positions <= 1024:
        raise ValueError("depth must be between 1 and 1024")
    if gcd(number, RADIX) != 1:
        raise ValueError("value is not invertible modulo a power of 1000")
    return pow(number, -1, RADIX**positions)


__all__ = [
    "add",
    "subtract",
    "multiply",
    "valuation_1000",
    "residue",
    "congruent_mod_radix_power",
    "distance_1000",
    "compare",
    "divmod_radix",
    "low_groups",
    "equal",
    "shift_coefficients",
    "is_unit_mod_radix",
    "modular_inverse_radix_power",
]
