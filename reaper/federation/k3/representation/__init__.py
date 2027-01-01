"""Canonical K3 syntax, coefficient representation and normalization.

The codec is the sole implementation for canonical and explicitly selected
non-canonical input forms. Arithmetic operations import it from this boundary.
"""

from .codec import (
    GROUP_MAX,
    GROUP_MIN,
    RADIX,
    K3SyntaxError,
    evaluate_coefficients,
    format_k3,
    normalize,
    parse_k3,
    parse_k3_pad,
    parse_k3_raw,
    to_groups,
)

__all__ = [
    "GROUP_MAX",
    "GROUP_MIN",
    "RADIX",
    "K3SyntaxError",
    "evaluate_coefficients",
    "format_k3",
    "normalize",
    "parse_k3",
    "parse_k3_pad",
    "parse_k3_raw",
    "to_groups",
]
