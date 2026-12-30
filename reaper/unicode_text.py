"""Unicode scalar and UTF-8 operations for Reaper text values.

The public API works on Unicode scalar values, not grapheme clusters.  It never
normalizes source text implicitly; callers choose normalization explicitly.
"""
from __future__ import annotations

import unicodedata
from typing import Any


_NORMALIZATION_FORMS = frozenset({"NFC", "NFD", "NFKC", "NFKD"})


def _check_text(value: Any, max_text_length: int | None = None) -> str:
    if not isinstance(value, str):
        raise TypeError("expected Text")
    if max_text_length is not None and len(value) > max_text_length:
        raise ValueError(f"text length limit ({max_text_length}) exceeded")
    try:
        value.encode("utf-8", errors="strict")
    except UnicodeEncodeError as error:
        raise ValueError("text contains an invalid Unicode surrogate") from error
    return value


def _check_collection(values: Any, max_items: int | None = None) -> list[Any]:
    if not isinstance(values, (list, tuple)):
        raise TypeError("expected a List")
    if max_items is not None and len(values) > max_items:
        raise ValueError(f"collection item limit ({max_items}) exceeded")
    return list(values)


def _normalization_form(form: Any) -> str:
    if not isinstance(form, str):
        raise TypeError("normalization form must be Text")
    normalized = form.upper()
    if normalized not in _NORMALIZATION_FORMS:
        raise ValueError("normalization form must be NFC, NFD, NFKC or NFKD")
    return normalized


def unicode_chars(
    value: Any, *, max_items: int | None = None, max_text_length: int | None = None
) -> list[str]:
    """Return one string per Unicode scalar value (not per grapheme cluster)."""
    source = _check_text(value, max_text_length)
    if max_items is not None and len(source) > max_items:
        raise ValueError(f"collection item limit ({max_items}) exceeded")
    return list(source)


def unicode_codepoints(
    value: Any, *, max_items: int | None = None, max_text_length: int | None = None
) -> list[int]:
    """Return the Unicode scalar value of each character in source order."""
    source = _check_text(value, max_text_length)
    if max_items is not None and len(source) > max_items:
        raise ValueError(f"collection item limit ({max_items}) exceeded")
    return [ord(character) for character in source]


def unicode_from_codepoints(
    values: Any, *, max_items: int | None = None, max_text_length: int | None = None
) -> str:
    """Build text from validated Unicode scalar values."""
    items = _check_collection(values, max_items)
    characters: list[str] = []
    for index, value in enumerate(items):
        if not isinstance(value, int) or isinstance(value, bool):
            raise TypeError(f"code point at index {index} must be an integer")
        if value < 0 or value > 0x10FFFF:
            raise ValueError(f"code point at index {index} is outside Unicode range")
        if 0xD800 <= value <= 0xDFFF:
            raise ValueError(f"code point at index {index} is a surrogate, not a Unicode scalar")
        characters.append(chr(value))
    return _check_text("".join(characters), max_text_length)


def unicode_normalize(
    value: Any, form: Any = "NFC", *, max_text_length: int | None = None
) -> str:
    """Normalize explicitly using one of the four Unicode normalization forms."""
    source = _check_text(value, max_text_length)
    result = unicodedata.normalize(_normalization_form(form), source)
    return _check_text(result, max_text_length)


def unicode_is_normalized(
    value: Any, form: Any = "NFC", *, max_text_length: int | None = None
) -> bool:
    """Test normalization without changing the input."""
    source = _check_text(value, max_text_length)
    return unicodedata.is_normalized(_normalization_form(form), source)


def unicode_casefold(value: Any, *, max_text_length: int | None = None) -> str:
    """Return Unicode caseless comparison text; does not normalize implicitly."""
    source = _check_text(value, max_text_length)
    return _check_text(source.casefold(), max_text_length)


def utf8_bytes(
    value: Any, *, max_items: int | None = None, max_text_length: int | None = None
) -> list[int]:
    """Encode text as an ordered list of unsigned UTF-8 byte values."""
    source = _check_text(value, max_text_length)
    encoded = source.encode("utf-8", errors="strict")
    if max_items is not None and len(encoded) > max_items:
        raise ValueError(f"collection item limit ({max_items}) exceeded")
    return list(encoded)


def utf8_text(
    values: Any, *, max_items: int | None = None, max_text_length: int | None = None
) -> str:
    """Decode unsigned byte values as strict UTF-8, rejecting malformed sequences."""
    items = _check_collection(values, max_items)
    octets: list[int] = []
    for index, value in enumerate(items):
        if not isinstance(value, int) or isinstance(value, bool):
            raise TypeError(f"UTF-8 byte at index {index} must be an integer")
        if value < 0 or value > 255:
            raise ValueError(f"UTF-8 byte at index {index} must be in range 0..255")
        octets.append(value)
    try:
        decoded = bytes(octets).decode("utf-8", errors="strict")
    except UnicodeDecodeError as error:
        raise ValueError(f"invalid UTF-8 sequence at byte {error.start}") from error
    return _check_text(decoded, max_text_length)


def unicode_profile(
    value: Any, *, max_items: int | None = None, max_text_length: int | None = None
) -> list[dict[str, object]]:
    """Describe every scalar and its zero-based half-open UTF-8 byte range."""
    source = _check_text(value, max_text_length)
    if max_items is not None and len(source) > max_items:
        raise ValueError(f"collection item limit ({max_items}) exceeded")
    result: list[dict[str, object]] = []
    byte_offset = 0
    for index, character in enumerate(source):
        encoded_length = len(character.encode("utf-8"))
        codepoint = ord(character)
        result.append({
            "index": index,
            "character": character,
            "codepoint": codepoint,
            "hex": f"U+{codepoint:04X}",
            "utf8_start": byte_offset,
            "utf8_end": byte_offset + encoded_length,
            "category": unicodedata.category(character),
            "combining_class": unicodedata.combining(character),
            "name": unicodedata.name(character, "<unnamed>"),
            "east_asian_width": unicodedata.east_asian_width(character),
            "mirrored": bool(unicodedata.mirrored(character)),
        })
        byte_offset += encoded_length
    return result


def unicode_data_version() -> str:
    """Return the Unicode Character Database version used by this runtime."""
    return unicodedata.unidata_version
