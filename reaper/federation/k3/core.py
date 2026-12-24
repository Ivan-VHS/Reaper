"""Exact reference operations for the finite K3 positional system."""

from __future__ import annotations

from collections.abc import Iterable
from fractions import Fraction
from math import gcd, inf

from .representation.codec import (
    GROUP_MAX,
    GROUP_MIN,
    RADIX,
    K3SyntaxError,
    _coerce_coefficients,
    _require_int,
    evaluate_coefficients,
    format_k3,
    normalize,
    parse_k3,
    to_groups,
)

def k3_depth(value: int) -> int:
    """Return the number of radix-1000 positions in a finite K3 integer.

    Zero has one canonical position. For nonzero values this equals
    floor(log_1000(abs(value))) + 1. It is a representation depth, not
    valuation_1000 (the count of trailing zero groups).
    """
    return len(to_groups(value))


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


# Compatibility facade: preserve the historic core-module API.
from .serialization import deserialize_k3, serialize_k3


__all__ = [
    "GROUP_MAX",
    "GROUP_MIN",
    "K3SyntaxError",
    "RADIX",
    "add",
    "compare",
    "deserialize_k3",
    "divmod_radix",
    "equal",
    "low_groups",
    "congruent_mod_radix_power",
    "distance_1000",
    "evaluate_coefficients",
    "format_k3",
    "k3_depth",
    "multiply",
    "normalize",
    "parse_k3",
    "parse_k3_pad",
    "parse_k3_raw",
    "residue",
    "serialize_k3",
    "subtract",
    "to_groups",
    "valuation_1000",
]


def parse_k3_pad(word: str) -> int:
    """Parse an explicitly selected K3-PAD import word."""
    from .representation.codec import parse_k3_pad as parse_padded, K3SyntaxError as SyntaxError

    K3-PAD accepts one-to-three digit group tokens, including leading zeroes.
    It retains the strict structural rules: no empty groups, a nonzero most
    significant group, and an explicit terminal k for a zero low group.
    The returned integer is exact; format_k3 returns its strict canonical word.
    """
    if not isinstance(word, str):
        raise TypeError("word must be a string")
    if not word:
        raise K3SyntaxError("an empty string is not a K3-PAD word")

    negative = word.startswith("-")
    body = word[1:] if negative else word
    if not body:
        raise K3SyntaxError("a sign must be followed by a positive K3-PAD word")
    if body == "0":
        if negative:
            raise K3SyntaxError("negative zero is not canonical; use 0")
        return 0

    has_implicit_zero = body.endswith("k")
    explicit = body[:-1] if has_implicit_zero else body
    parts = explicit.split("k")
    if not parts or any(not part for part in parts):
        raise K3SyntaxError("empty groups and repeated separators are forbidden")

    groups_high_to_low: list[int] = []
    for index, part in enumerate(parts):
        if not re.fullmatch(r"[0-9]{1,3}", part):
            raise K3SyntaxError(f"invalid padded group at position {index}: {part!r}")
        group = int(part)
        if index == 0 and group == 0:
            raise K3SyntaxError("the most-significant group must be nonzero")
        groups_high_to_low.append(group)

    if not has_implicit_zero and groups_high_to_low[-1] == 0:
        raise K3SyntaxError(
            "a zero least-significant group must be represented by a terminal k"
        )
    if has_implicit_zero:
        groups_high_to_low.append(0)

    value = sum(
        group * RADIX**index
        for index, group in enumerate(reversed(groups_high_to_low))
    )
    return -value if negative else value


def parse_k3_raw(word: str) -> tuple[int, ...]:
    """Parse an explicitly selected K3-RAW high-to-low group sequence."""
    from .representation.codec import parse_k3_raw as parse_raw, K3SyntaxError as SyntaxError

    Unlike a canonical word or K3-PAD import, K3-RAW may retain an explicitly
    written final zero group (for example, 5k0). It is a structural operand,
    not a canonical textual number. A terminal separator is not accepted:
    every raw group must be explicit.
    """
    if not isinstance(word, str):
        raise TypeError("word must be a string")
    if not word:
        raise K3SyntaxError("an empty string is not a K3-RAW operand")
    if word.startswith("-"):
        raise K3SyntaxError("K3-RAW operands are nonnegative group sequences")

    parts = word.split("k")
    if any(not part for part in parts):
        raise K3SyntaxError("K3-RAW requires nonempty explicit groups")

    groups: list[int] = []
    for index, part in enumerate(parts):
        if not _GROUP_PATTERN.fullmatch(part):
            raise K3SyntaxError(f"invalid raw group at position {index}: {part!r}")
        group = int(part)
        if index == 0 and group == 0 and len(parts) > 1:
            raise K3SyntaxError("the most-significant raw group must be nonzero")
        groups.append(group)
    return tuple(groups)
