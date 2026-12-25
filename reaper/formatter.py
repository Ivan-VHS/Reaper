"""Deterministic, semantics-preserving formatter for Reaper source documents."""

from __future__ import annotations

from .lexer import Lexer, LexError
from .style_profiles import get_style_profile

MAX_SOURCE_CHARS = 2 * 1024 * 1024
MAX_NESTING = 128


def format_document(
    source: str,
    *,
    indent_width: int | None = None,
    style: str = "neo-modern",
) -> str:
    """Format whitespace using a named visual profile without rewriting tokens."""
    if not isinstance(source, str):
        raise TypeError("source must be text")
    if len(source) > MAX_SOURCE_CHARS:
        raise ValueError("source exceeds the 2 MiB formatting limit")

    profile = get_style_profile(style)
    width = profile.indent_width if indent_width is None else indent_width
    if isinstance(width, bool) or not isinstance(width, int) or not 1 <= width <= 8:
        raise ValueError("indent_width must be an integer from 1 to 8")

    try:
        tokens = Lexer(source, "<format>").tokenize()
    except LexError as error:
        raise ValueError(str(error)) from error

    braces: dict[int, list[str]] = {}
    for token in tokens:
        if token.value in {"{", "}"} and token.kind not in {"STRING", "COMMENT"}:
            braces.setdefault(token.line - 1, []).append(token.value)

    lines = source.splitlines()
    formatted: list[str] = []
    depth = 0
    blank_run = 0

    for row, original in enumerate(lines):
        content = original.strip()
        if not content:
            if formatted and blank_run < profile.max_blank_lines:
                formatted.append("")
                blank_run += 1
            continue

        blank_run = 0
        row_tokens = braces.get(row, [])
        closing = sum(1 for value in row_tokens if value == "}")
        line_depth = max(0, depth - closing)
        formatted.append(" " * (line_depth * width) + content)

        for value in row_tokens:
            if value == "{":
                depth += 1
            else:
                depth = max(0, depth - 1)
            if depth > MAX_NESTING:
                raise ValueError(f"block nesting exceeds the {MAX_NESTING}-level limit")

    result = "\n".join(formatted).rstrip("\n")
    return result + ("\n" if lines else "")
