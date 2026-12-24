"""Compatibility exports for canonical K3 syntax operations.

The implementation is owned by :mod:`kaskad_k3.core`. Keeping this module
as a thin facade preserves existing imports without maintaining a second
copy of parsing, formatting and coefficient-normalization logic.
"""

from .core import (
    GROUP_MAX,
    GROUP_MIN,
    RADIX,
    K3SyntaxError,
    _coerce_coefficients,
    _format_magnitude_groups,
    _normalize_nonnegative,
    _require_int,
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
