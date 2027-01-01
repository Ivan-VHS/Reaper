"""Canonical source coordinates and diagnostic rendering for Reaper."""
from __future__ import annotations

from bisect import bisect_right
from dataclasses import dataclass


@dataclass(frozen=True, slots=True)
class SourceSpan:
    """A half-open source range with code-point and UTF-8 byte coordinates."""

    start: int
    end: int
    line: int
    column: int
    end_line: int
    end_column: int
    byte_start: int = 0
    byte_end: int = 0
    source_id: str = "<memory>"
    syntax_mode: str = "classic"

    @classmethod
    def cover(cls, *spans: SourceSpan | None) -> SourceSpan | None:
        """Return the minimal source span covering all supplied ranges."""
        present = [span for span in spans if span is not None]
        if not present:
            return None
        source_ids = {span.source_id for span in present}
        if len(source_ids) != 1:
            raise ValueError("cannot combine source spans from different source files")
        first = min(present, key=lambda span: (span.byte_start, span.start))
        last = max(present, key=lambda span: (span.byte_end, span.end))
        return cls(
            start=first.start,
            end=last.end,
            line=first.line,
            column=first.column,
            end_line=last.end_line,
            end_column=last.end_column,
            byte_start=first.byte_start,
            byte_end=last.byte_end,
            source_id=first.source_id,
            syntax_mode=first.syntax_mode,
        )

    @classmethod
    def cover(cls, *spans: SourceSpan | None) -> SourceSpan | None:
        """Return the smallest source range covering all supplied ranges."""
        present = [span for span in spans if span is not None]
        if not present:
            return None
        source_ids = {span.source_id for span in present}
        if len(source_ids) != 1:
            raise ValueError("cannot combine source spans from different sources")
        first = min(present, key=lambda span: (span.start, span.end))
        last = max(present, key=lambda span: (span.end, span.start))
        return cls(
            start=first.start,
            end=last.end,
            line=first.line,
            column=first.column,
            end_line=last.end_line,
            end_column=last.end_column,
            byte_start=first.byte_start,
            byte_end=last.byte_end,
            source_id=first.source_id,
        )

    def __post_init__(self) -> None:
        values = (
            self.start, self.end, self.line, self.column,
            self.end_line, self.end_column, self.byte_start, self.byte_end,
        )
        if any(type(value) is not int for value in values):
            raise TypeError("source span coordinates must be integers")
        if not isinstance(self.source_id, str) or not self.source_id:
            raise ValueError("source_id must be non-empty text")
        if not isinstance(self.syntax_mode, str) or not self.syntax_mode:
            raise ValueError("syntax_mode must be non-empty text")
        if self.start < 0 or self.end < self.start:
            raise ValueError("source span character offsets must be a valid half-open range")
        if self.byte_start < 0 or self.byte_end < self.byte_start:
            raise ValueError("source span byte offsets must be a valid half-open range")
        if self.line < 1 or self.end_line < self.line:
            raise ValueError("source span lines must be one-based and ordered")
        if self.column < 1 or self.end_column < 1:
            raise ValueError("source span columns must be one-based")
        if self.end_line == self.line and self.end_column < self.column:
            raise ValueError("source span end column precedes its start column")

    @classmethod
    def cover(cls, *spans: SourceSpan | None) -> SourceSpan | None:
        """Return the smallest source range containing all supplied spans."""
        present = [span for span in spans if span is not None]
        if not present:
            return None
        source_ids = {span.source_id for span in present}
        if len(source_ids) != 1:
            raise ValueError("cannot cover spans from different source files")
        first = min(present, key=lambda span: span.start)
        last = max(present, key=lambda span: span.end)
        return cls(
            start=first.start,
            end=last.end,
            line=first.line,
            column=first.column,
            end_line=last.end_line,
            end_column=last.end_column,
            byte_start=first.byte_start,
            byte_end=last.byte_end,
            source_id=first.source_id,
        )

    @property
    def length_bytes(self) -> int:
        return self.byte_end - self.byte_start

    def to_dict(self) -> dict[str, int]:
        return {
            "start": self.start,
            "end": self.end,
            "line": self.line,
            "column": self.column,
            "end_line": self.end_line,
            "end_column": self.end_column,
            "byte_start": self.byte_start,
            "byte_end": self.byte_end,
        }


Span = SourceSpan


class LineIndex:
    """Index source text in code points, UTF-8 bytes and LSP UTF-16 units."""

    __slots__ = ("source", "_lines", "_line_start_chars", "_line_start_bytes")

    def __init__(self, source: str) -> None:
        if not isinstance(source, str):
            raise TypeError("source must be text")
        self.source = source
        self._lines = source.split("\n")
        self._line_start_chars = [0]
        self._line_start_bytes = [0]
        byte_offset = 0
        for char_index, char in enumerate(source):
            byte_offset += len(char.encode("utf-8", errors="surrogatepass"))
            if char == "\n":
                self._line_start_chars.append(char_index + 1)
                self._line_start_bytes.append(byte_offset)

    @property
    def line_starts(self) -> tuple[int, ...]:
        """Zero-based Python code-point offsets of each line start."""
        return tuple(self._line_start_chars)

    @property
    def byte_length(self) -> int:
        """Length of the source when encoded as UTF-8 with surrogate preservation."""
        return len(self.source.encode("utf-8", errors="surrogatepass"))

    def line_text(self, line: int) -> str:
        if line < 1 or line > len(self._lines):
            return ""
        text = self._lines[line - 1]
        return text[:-1] if text.endswith("\r") else text

    @property
    def line_starts(self) -> tuple[int, ...]:
        """Zero-based Python code-point offsets for the first character of each line."""
        return tuple(self._line_start_chars)

    def codepoint_position(self, offset: int) -> tuple[int, int]:
        """Map a Python code-point offset to one-based line/column coordinates."""
        if isinstance(offset, bool) or not isinstance(offset, int) or not 0 <= offset <= len(self.source):
            raise ValueError("code-point offset is outside the source")
        line_index = bisect_right(self._line_start_chars, offset) - 1
        line_start = self._line_start_chars[line_index]
        line_end = self._line_content_end(line_index)
        clamped = min(offset, line_end)
        return line_index + 1, clamped - line_start + 1

    def _line_content_end(self, line_index: int) -> int:
        """Return the code-point offset before a line ending, excluding CRLF."""
        line_start = self._line_start_chars[line_index]
        line_end = self.source.find("\\n", line_start)
        if line_end < 0:
            return len(self.source)
        if line_end > line_start and self.source[line_end - 1] == "\\r":
            return line_end - 1
        return line_end

    def lsp_position(self, offset: int) -> tuple[int, int]:
        """Map a Python code-point offset to a zero-based LSP UTF-16 position."""
        if isinstance(offset, bool) or not isinstance(offset, int) or not 0 <= offset <= len(self.source):
            raise ValueError("code-point offset is outside the source")
        line_index = bisect_right(self._line_start_chars, offset) - 1
        line_start = self._line_start_chars[line_index]
        clamped = min(offset, self._line_content_end(line_index))
        character = len(
            self.source[line_start:clamped].encode("utf-16-le", errors="surrogatepass")
        ) // 2
        return line_index, character

    def byte_position(self, offset: int) -> tuple[int, int]:
        """Map a UTF-8 byte offset to one-based line/code-point coordinates.

        Offsets inside a multi-byte sequence resolve to the preceding complete
        code point. This keeps malformed or partially received editor ranges safe.
        """
        if isinstance(offset, bool) or not isinstance(offset, int) or offset < 0:
            raise ValueError("byte offset must be a non-negative integer")
        if offset > len(self.source.encode("utf-8", errors="surrogatepass")):
            raise ValueError("byte offset lies beyond the source")

        line_index = bisect_right(self._line_start_bytes, offset) - 1
        line_start = self._line_start_chars[line_index]
        byte_start = self._line_start_bytes[line_index]
        consumed = 0
        column = 1
        for char in self.source[line_start:]:
            if char == "\n":
                break
            width = len(char.encode("utf-8", errors="surrogatepass"))
            if consumed + width > offset - byte_start:
                break
            consumed += width
            column += 1
        return line_index + 1, column

    def lsp_position(self, offset: int) -> tuple[int, int]:
        """Convert a UTF-8 byte offset to a zero-based LSP UTF-16 position."""
        line, column = self.byte_position(offset)
        prefix = self.line_text(line)[:column - 1]
        return line - 1, len(prefix.encode("utf-16-le")) // 2


@dataclass(frozen=True, slots=True)
class SourceBuffer:
    """Immutable source text with stable identity and shared coordinate index."""

    text: str
    source_id: str = "<memory>"
    syntax_mode: str = "classic"
    line_index: LineIndex = field(init=False, repr=False, compare=False)

    def __post_init__(self) -> None:
        if not isinstance(self.text, str):
            raise TypeError("source buffer text must be a string")
        if not isinstance(self.source_id, str) or not self.source_id:
            raise ValueError("source buffer identity must be non-empty text")
        if self.syntax_mode not in {"classic", "flow", "reaper-classic", "reaper-flow", "localized-most", "most"}:
            raise ValueError("unsupported source buffer syntax mode")
        object.__setattr__(self, "line_index", LineIndex(self.text))

    @classmethod
    def from_text(cls, text: str, source_id: str = "<memory>", syntax_mode: str = "classic") -> SourceBuffer:
        return cls(text, source_id, syntax_mode)

    def with_syntax_mode(self, syntax_mode: str) -> SourceBuffer:
        return SourceBuffer(self.text, self.source_id, syntax_mode)

    def excerpt(self, span: SourceSpan) -> str:
        if not isinstance(span, SourceSpan):
            raise TypeError("source excerpt requires a SourceSpan")
        first = max(1, span.line)
        last = min(len(self.text.splitlines()) or 1, max(first, span.end_line))
        return "\n".join(self.line_index.line_text(number) for number in range(first, last + 1))


class SourceMap:
    """Deterministic lookup from source identity to immutable source buffers."""

    __slots__ = ("_buffers",)

    def __init__(self, buffers: tuple[SourceBuffer, ...] | list[SourceBuffer] = ()) -> None:
        self._buffers: dict[str, SourceBuffer] = {}
        for buffer in buffers:
            self.add(buffer)

    @classmethod
    def from_buffers(cls, buffers: tuple[SourceBuffer, ...] | list[SourceBuffer]) -> SourceMap:
        return cls(buffers)

    def add(self, buffer: SourceBuffer) -> None:
        if not isinstance(buffer, SourceBuffer):
            raise TypeError("SourceMap.add expects a SourceBuffer")
        existing = self._buffers.get(buffer.source_id)
        if existing is not None and existing.text != buffer.text:
            raise ValueError(f"source identity {buffer.source_id!r} already maps to different text")
        self._buffers[buffer.source_id] = buffer

    def resolve(self, span: SourceSpan) -> tuple[SourceBuffer, int, int]:
        if not isinstance(span, SourceSpan):
            raise TypeError("SourceMap.resolve expects a SourceSpan")
        try:
            buffer = self._buffers[span.source_id]
        except KeyError:
            raise KeyError(span.source_id) from None
        line, column = buffer.line_index.byte_position(span.byte_start)
        return buffer, line, column

    @property
    def buffers(self) -> tuple[SourceBuffer, ...]:
        return tuple(self._buffers[key] for key in sorted(self._buffers))


def span_to_data(span: SourceSpan | None) -> dict[str, int] | None:
    """Return the stable numeric JSON representation used by AST/IR source maps."""
    return None if span is None else span.to_dict()


def format_source_diagnostic(
    code: str,
    message: str,
    span: SourceSpan,
    source_text: str,
    *,
    syntax_mode: str = "flow",
    node_kind: str | None = None,
    notes: tuple[str, ...] = (),
) -> str:
    """Render a caret diagnostic against the original source text."""
    if not isinstance(span, SourceSpan):
        raise TypeError("diagnostic span must be a SourceSpan")
    index = LineIndex(source_text)
    line_text = index.line_text(span.line)
    start_column = min(max(span.column, 1), len(line_text) + 1)
    if span.end_line == span.line:
        width = max(1, min(span.end_column, len(line_text) + 1) - start_column)
    else:
        width = max(1, len(line_text) - start_column + 1)
    prefix = line_text[: start_column - 1]
    caret_prefix = "".join("\t" if char == "\t" else " " for char in prefix)
    output = [
        f"error[{code}]: {message}",
        f"  --> {span.source_id}:{span.line}:{span.column}",
        "   |",
        f"{span.line:2} | {line_text}",
        f"   | {caret_prefix}{'^' * width}",
        f"   = syntax_mode: {syntax_mode}",
    ]
    if node_kind:
        output.append(f"   = ir_node: {node_kind}")
    output.extend(f"   = note: {note}" for note in notes)
    return "\n".join(output)



class SourceBuffer:
    """Immutable text snapshot with code-point, UTF-8 and LSP coordinates.

    Unpaired Python surrogates are retained so an editor can display malformed
    input while the canonical lexer reports its diagnostic.
    """

    __slots__ = ("text", "source_id", "line_index")

    def __init__(self, text: str, source_id: str = "<memory>") -> None:
        if not isinstance(text, str):
            raise TypeError("source text must be str")
        if not isinstance(source_id, str) or not source_id:
            raise ValueError("source_id must be non-empty text")
        self.text = text
        self.source_id = source_id
        self.line_index = LineIndex(text)

    @classmethod
    def from_text(cls, text: str, source_id: str = "<memory>") -> "SourceBuffer":
        return cls(text, source_id)

    @property
    def filename(self) -> str:
        return self.source_id

    def span(self, start: int, end: int) -> SourceSpan:
        """Build a half-open source span from Python code-point offsets."""
        if (
            isinstance(start, bool) or not isinstance(start, int)
            or isinstance(end, bool) or not isinstance(end, int)
        ):
            raise TypeError("source offsets must be integers")
        if start < 0 or end < start or end > len(self.text):
            raise ValueError("source span must be a valid half-open range")
        line, column = self.line_index.codepoint_position(start)
        end_line, end_column = self.line_index.codepoint_position(end)
        byte_start = len(self.text[:start].encode("utf-8", errors="surrogatepass"))
        byte_end = len(self.text[:end].encode("utf-8", errors="surrogatepass"))
        return SourceSpan(
            start, end, line, column, end_line, end_column,
            byte_start, byte_end, self.source_id,
        )
