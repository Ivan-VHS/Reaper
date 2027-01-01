"""Canonical syntax, coefficient representation and normalization for K3."""

from __future__ import annotations

from collections.abc import Iterable
import re

RADIX = 1000
GROUP_MIN = 0
GROUP_MAX = RADIX - 1

_GROUP_PATTERN = re.compile(r"(?:0|[1-9][0-9]{0,2})\Z")


class K3SyntaxError(ValueError):
    """Raised when text is not a canonical K3 integer."""


def _require_int(value: int, name: str) -> int:
    if isinstance(value, bool) or not isinstance(value, int):
        raise TypeError(f"{name} must be an integer, not {type(value).__name__}")
    return value


def _coerce_coefficients(values: Iterable[int]) -> tuple[int, ...]:
    if isinstance(values, (str, bytes)):
        raise TypeError("coefficients must be an iterable of integers")
    try:
        result = tuple(values)
    except TypeError as exc:
        raise TypeError("coefficients must be an iterable of integers") from exc

    for index, coefficient in enumerate(result):
        _require_int(coefficient, f"coefficients[{index}]")
    return result


def evaluate_coefficients(coefficients: Iterable[int]) -> int:
    """Evaluate a finite coefficient vector in least-significant-first order."""
    values = _coerce_coefficients(coefficients)
    return sum(coefficient * RADIX**index for index, coefficient in enumerate(values))


def to_groups(value: int) -> tuple[int, ...]:
    """Return canonical coefficients of abs(value), least-significant group first."""
    number = abs(_require_int(value, "value"))
    if number == 0:
        return (0,)

    groups: list[int] = []
    while number:
        number, group = divmod(number, RADIX)
        groups.append(group)
    return tuple(groups)


def _format_magnitude_groups(groups: Iterable[int]) -> str:
    digits = list(groups)
    if not digits:
        return "0"

    for index, digit in enumerate(digits):
        if isinstance(digit, bool) or not isinstance(digit, int):
            raise TypeError(f"groups[{index}] must be an integer")
        if not GROUP_MIN <= digit <= GROUP_MAX:
            raise ValueError(f"groups[{index}] must be between 0 and 999")

    while len(digits) > 1 and digits[-1] == 0:
        digits.pop()

    if all(digit == 0 for digit in digits):
        return "0"

    high_to_low = [str(digit) for digit in reversed(digits)]
    if digits[0] == 0:
        # The final k stands for exactly one omitted zero at position zero.
        high_to_low.pop()
        return "k".join(high_to_low) + "k"
    return "k".join(high_to_low)


def format_k3(value: int) -> str:
    """Encode any integer as its unique canonical K3 word."""
    number = _require_int(value, "value")
    sign = "-" if number < 0 else ""
    return sign + _format_magnitude_groups(to_groups(number))


def parse_k3(word: str) -> int:
    """Parse a canonical K3 word and return its exact integer value.

    Groups are written most-significant first. A terminal separator contributes
    one additional zero group at the least-significant end.
    """
    if not isinstance(word, str):
        raise TypeError("word must be a string")
    if not word:
        raise K3SyntaxError("an empty string is not a K3 word")

    negative = word.startswith("-")
    body = word[1:] if negative else word
    if not body:
        raise K3SyntaxError("a sign must be followed by a positive K3 word")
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
        if not _GROUP_PATTERN.fullmatch(part):
            raise K3SyntaxError(f"invalid group at position {index}: {part!r}")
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



def parse_k3_pad(word: str) -> int:
    """Parse an explicitly selected K3-PAD import word.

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
    """Parse a typed K3-RAW operand into high-to-low explicit group values.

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

def _normalize_nonnegative(coefficients: tuple[int, ...]) -> tuple[int, ...]:
    """Run the Euclidean carry recurrence for a nonnegative total value."""
    digits: list[int] = []
    carry = 0

    for coefficient in coefficients:
        carry, digit = divmod(coefficient + carry, RADIX)
        digits.append(digit)

    while carry > 0:
        carry, digit = divmod(carry, RADIX)
        digits.append(digit)

    if carry < 0:
        raise ArithmeticError("normalization ended with a negative carry")

    if not digits:
        digits.append(0)
    while len(digits) > 1 and digits[-1] == 0:
        digits.pop()
    return tuple(digits)


def normalize(coefficients: Iterable[int]) -> str:
    """Normalize an arbitrary finite signed coefficient vector to K3 text.

    Input coefficients are ordered from the least-significant position up.
    The resulting word represents their exact weighted sum.
    """
    values = _coerce_coefficients(coefficients)
    total = evaluate_coefficients(values)
    sign = "-" if total < 0 else ""
    magnitude_coefficients = tuple(-item for item in values) if total < 0 else values
    normalized = _normalize_nonnegative(magnitude_coefficients)
    return sign + _format_magnitude_groups(normalized)

