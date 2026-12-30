"""Typed access to the Fundamental Atoms 136 registry and portable binary primitives."""
from __future__ import annotations

import json
from dataclasses import dataclass
from functools import lru_cache
from pathlib import Path
from typing import Any

_CATALOG_PATH = Path(__file__).resolve().parents[1] / "fundamental_atoms.v1.json"


class FundamentalAtomError(ValueError):
    """Invalid atom identifier, bit range, or encoded value."""


@dataclass(frozen=True, slots=True)
class Atom:
    id: str
    ordinal: int
    domain: str
    name: str
    label_ru: str
    definition_ru: str
    execution_class: str


@lru_cache(maxsize=1)
def _catalog() -> dict[str, Atom]:
    try:
        payload = json.loads(_CATALOG_PATH.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise FundamentalAtomError(f"cannot load atom registry: {error}") from error
    if payload.get("schema") != "ivan-vhs.fundamental-atoms.v1" or payload.get("atom_count") != 136:
        raise FundamentalAtomError("unsupported or incomplete Fundamental Atoms registry")
    result: dict[str, Atom] = {}
    for item in payload.get("atoms", []):
        atom = Atom(**item)
        if atom.id in result or atom.ordinal != len(result) + 1:
            raise FundamentalAtomError("atom registry contains duplicate IDs or unstable ordinals")
        result[atom.id] = atom
    if len(result) != 136:
        raise FundamentalAtomError(f"expected 136 atoms, found {len(result)}")
    return result


def atom(identifier: str) -> Atom:
    """Return one stable registry entry by its canonical ID."""
    if not isinstance(identifier, str):
        raise TypeError("identifier must be a string")
    try:
        return _catalog()[identifier]
    except KeyError as error:
        raise FundamentalAtomError(f"unknown atom: {identifier}") from error


def atoms(domain: str | None = None) -> tuple[Atom, ...]:
    """Return all atoms, optionally filtered by a domain ID."""
    values = tuple(_catalog().values())
    if domain is None:
        return values
    return tuple(item for item in values if item.domain == domain)


def _width_mask(width: int) -> int:
    if isinstance(width, bool) or not isinstance(width, int) or not 1 <= width <= 64:
        raise FundamentalAtomError("width must be an integer in 1..64")
    return (1 << width) - 1


def extract_bits(value: int, offset: int, width: int, *, bits: int = 64) -> int:
    """Extract a checked bitfield from an unsigned integer."""
    full_mask = _width_mask(bits)
    field_mask = _width_mask(width)
    if isinstance(value, bool) or not isinstance(value, int) or not 0 <= value <= full_mask:
        raise FundamentalAtomError("value is outside the selected unsigned width")
    if isinstance(offset, bool) or not isinstance(offset, int) or offset < 0 or offset + width > bits:
        raise FundamentalAtomError("bitfield range is outside the selected width")
    return (value >> offset) & field_mask


def rotate_left(value: int, amount: int, *, width: int = 64) -> int:
    """Rotate within a fixed unsigned width; no host-width assumptions."""
    mask = _width_mask(width)
    if isinstance(value, bool) or not isinstance(value, int) or not 0 <= value <= mask:
        raise FundamentalAtomError("value is outside the selected unsigned width")
    if isinstance(amount, bool) or not isinstance(amount, int):
        raise TypeError("amount must be an integer")
    shift = amount % width
    value &= mask
    return ((value << shift) | (value >> ((width - shift) % width))) & mask


def popcount(value: int, *, width: int = 64) -> int:
    mask = _width_mask(width)
    if isinstance(value, bool) or not isinstance(value, int) or not 0 <= value <= mask:
        raise FundamentalAtomError("value is outside the selected unsigned width")
    return value.bit_count()


def count_leading_zeros(value: int, *, width: int = 64) -> int:
    mask = _width_mask(width)
    if isinstance(value, bool) or not isinstance(value, int) or not 0 <= value <= mask:
        raise FundamentalAtomError("value is outside the selected unsigned width")
    return width if value == 0 else width - value.bit_length()


def count_trailing_zeros(value: int, *, width: int = 64) -> int:
    mask = _width_mask(width)
    if isinstance(value, bool) or not isinstance(value, int) or not 0 <= value <= mask:
        raise FundamentalAtomError("value is outside the selected unsigned width")
    return width if value == 0 else (value & -value).bit_length() - 1


def byte_swap(value: int, *, byte_count: int) -> int:
    if isinstance(byte_count, bool) or not isinstance(byte_count, int) or not 1 <= byte_count <= 8:
        raise FundamentalAtomError("byte_count must be an integer in 1..8")
    mask = _width_mask(byte_count * 8)
    if isinstance(value, bool) or not isinstance(value, int) or not 0 <= value <= mask:
        raise FundamentalAtomError("value must fit the selected byte width")
    return int.from_bytes(value.to_bytes(byte_count, "big"), "little")


def twos_complement(value: int, *, width: int) -> int:
    mask = _width_mask(width)
    if isinstance(value, bool) or not isinstance(value, int) or not 0 <= value <= mask:
        raise FundamentalAtomError("value is outside the selected unsigned width")
    sign_bit = 1 << (width - 1)
    return value - (1 << width) if value & sign_bit else value


def ieee754_fields(data: bytes, *, width: int = 64) -> tuple[int, int, int]:
    """Return (sign, exponent, fraction) without converting NaN payloads."""
    if width not in (32, 64) or len(data) != width // 8:
        raise FundamentalAtomError("IEEE-754 width must be 32 or 64 and match the byte count")
    raw = int.from_bytes(data, "big")
    fraction_bits = 23 if width == 32 else 52
    exponent_bits = 8 if width == 32 else 11
    fraction_mask = (1 << fraction_bits) - 1
    exponent_mask = (1 << exponent_bits) - 1
    fraction = raw & fraction_mask
    exponent = (raw >> fraction_bits) & exponent_mask
    sign = (raw >> (width - 1)) & 1
    return sign, exponent, fraction


def validate_utf8(data: bytes) -> bool:
    """Validate UTF-8 including overlong, surrogate, and out-of-range exclusions."""
    if not isinstance(data, bytes):
        raise TypeError("data must be bytes")
    try:
        data.decode("utf-8", errors="strict")
    except UnicodeDecodeError:
        return False
    return True


def decode_vlq(data: bytes, *, offset: int = 0, max_bits: int = 64) -> tuple[int, int]:
    """Decode a bounded unsigned base-128 integer; return (value, bytes_consumed)."""
    if not isinstance(data, bytes):
        raise TypeError("data must be bytes")
    if isinstance(offset, bool) or not isinstance(offset, int) or not 0 <= offset <= len(data):
        raise FundamentalAtomError("offset is outside the input")
    if isinstance(max_bits, bool) or not isinstance(max_bits, int) or not 1 <= max_bits <= 64:
        raise FundamentalAtomError("max_bits must be in 1..64")
    max_bytes = (max_bits + 6) // 7
    value = 0
    for index in range(max_bytes):
        position = offset + index
        if position >= len(data):
            raise FundamentalAtomError("truncated VLQ value")
        byte = data[position]
        payload = byte & 0x7F
        if value > ((1 << max_bits) - 1 - payload) // 128:
            raise FundamentalAtomError("VLQ value overflows the selected width")
        value = value * 128 + payload
        if not byte & 0x80:
            return value, index + 1
    raise FundamentalAtomError("VLQ value exceeds the maximum encoded length")


__all__ = [
    "Atom", "FundamentalAtomError", "atom", "atoms", "extract_bits", "rotate_left",
    "popcount", "count_leading_zeros", "count_trailing_zeros", "byte_swap",
    "twos_complement", "ieee754_fields", "validate_utf8", "decode_vlq",
]
