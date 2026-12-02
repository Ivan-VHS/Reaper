"""Tokenizer for Reaper source files."""

from __future__ import annotations

from dataclasses import dataclass

from .errors import LexError
from .source import SourceSpan
from .token_catalog import token_is_reserved
from .source import SourceBuffer, Span


MAX_SOURCE_CHARS = 4_000_000
MAX_TOKEN_COUNT = 1_000_000


KEYWORDS = {
    "make", "vary", "change", "craft", "yield", "emit", "when",
    "otherwise", "each", "in", "loop", "while", "true", "false",
    "nothing", "and", "or", "not", "import", "export", "as",
    "attempt", "recover", "finally", "throw",
}

# Exact Russian spellings map to canonical REAPER keyword spellings.
# Runtime support is limited to constructs implemented in parser.py and runtime.py;
# the remaining canonical words stay reserved until grammar and semantics exist.
KEYWORD_ALIASES = {
    "пусть": "make",
    "переменная": "vary",
    "изменить": "change",
    "функция": "craft",
    "вернуть": "yield",
    "вывести": "emit",
    "если": "when",
    "иначе": "otherwise",
    "для": "each",
    "в": "in",
    "цикл": "loop",
    "пока": "while",
    "истина": "true",
    "ложь": "false",
    "ничего": "nothing",
    "и": "and",
    "или": "or",
    "не": "not",
    "импорт": "import",
    "экспорт": "export",
    "как": "as",
    "попытка": "attempt",
    "обработать": "recover",
    "наконец": "finally",
    "бросить": "throw",
    "модуль": "module",
    "публичный": "pub",
    "процедура": "fn",
    "структура": "struct",
    "перечисление": "enum",
    "типаж": "trait",
    "реализация": "impl",
    "тип": "type",
    "константа": "const",
    "связать": "let",
    "изменяемый": "mut",
    "возврат": "return",
    "условие": "if",
    "альтернатива": "else",
    "выбор": "match",
    "область": "region",
    "сырой": "raw",
    "арена": "arena",
    "сигнал": "signal",
    "асинхронно": "async",
    "ожидать": "await",
    "тест": "test",
    "вычислить_при_сборке": "comptime",
    "требует": "requires",
    "гарантирует": "ensures",
    "небезопасно": "unsafe",
    "внешний": "extern",
    "где": "where",
    "уничтожить": "drop",
    "для_каждого": "for",
    "прервать": "break",
    "продолжить": "continue",
    "отложить": "defer",
    "случай": "case",
    "выбрать": "match",
}


@dataclass(frozen=True, slots=True)
class Span:
    """Half-open source range; offsets are UTF-8 bytes, lines/columns are 1-based."""

    source_name: str
    start_offset: int
    end_offset: int
    start_line: int
    start_column: int
    end_line: int
    end_column: int

    def to_dict(self) -> dict[str, object]:
        return {
            "file": self.source_name,
            "start_offset": self.start_offset,
            "end_offset": self.end_offset,
            "start": {"line": self.start_line, "column": self.start_column},
            "end": {"line": self.end_line, "column": self.end_column},
        }


@dataclass(frozen=True, slots=True)
class Token:
    kind: str
    value: str
    line: int
    column: int
    start_byte: int = 0
    end_byte: int = 0
    end_line: int | None = None
    end_column: int | None = None
    source_id: str = "<memory>"

    @property
    def span(self) -> SourceSpan:
        end_line = self.end_line if self.end_line is not None else self.line
        end_column = self.end_column if self.end_column is not None else self.column + max(1, len(self.value))
        return SourceSpan(
            self.source_id, self.start_byte, self.end_byte,
            self.line, self.column, end_line, end_column,
        )


class Lexer:
    """Convert source text into a position-aware token stream."""

    _TWO_CHAR = {":=", "==", "!=", "<=", ">=", "//", "**", "++", "::", "->"}
    _ONE_CHAR = set("+-*/%<>(){}[],")

    def __init__(
        self,
        source: str | SourceBuffer,
        filename: str = "<memory>",
        *,
        keyword_aliases: dict[str, str] | None = None,
    ) -> None:
        self.buffer = source if isinstance(source, SourceBuffer) else SourceBuffer.from_text(
            source, filename
        )
        self.source = self.buffer.text
        self.filename = self.buffer.source_id
        self.keyword_aliases = KEYWORD_ALIASES if keyword_aliases is None else keyword_aliases
        self.index = 0
        self.byte_index = 0
        self.line = 1
        self.column = 1
        self.tokens: list[Token] = []

    def tokenize(self) -> list[Token]:
        if len(self.source) > MAX_SOURCE_CHARS:
            raise LexError(
                f"{self.filename}: source exceeds the {MAX_SOURCE_CHARS}-character limit"
            )
        while not self._at_end():
            char = self._peek()
            if char == "\r" and self._peek(1) == "\n":
                start_line, start_column, start_byte = self.line, self.column, self.byte_index
                self.index += 2
                self.byte_index += 2
                self.line += 1
                self.column = 1
                self._emit_token("NEWLINE", "\r\n", start_line, start_column, start_byte)
            elif char in " \t\r":
                self._advance()
            elif char == "\n":
                start_line, start_column, start_byte = self.line, self.column, self.byte_index
                self._advance()
                self._emit_token("NEWLINE", "\n", start_line, start_column, start_byte)
            elif char == "#":
                self._skip_comment()
            elif (glyph := match_glyph(self.source, self.index)) is not None:
                start_line, start_column = self.line, self.column
                for _ in glyph:
                    self._advance()
                self.tokens.append(Token("GLYPH", glyph, start_line, start_column))
            elif char == '"':
                self._string()
            elif char.isascii() and char.isdigit():
                self._number()
            elif char.isascii() and (char.isalpha() or char == "_"):
                self._identifier()
            elif char in self._GLYPH_CHARS:
                self._glyph_operator()
            else:
                self._operator_or_punctuation()
        self._append_token(Token(
            "EOF", "", self.line, self.column,
            self.byte_index, self.byte_index, self.line, self.column, self.filename,
        ))
        return self.tokens

    def _at_end(self) -> bool:
        return self.index >= len(self.source)

    def _peek(self, offset: int = 0) -> str:
        position = self.index + offset
        return self.source[position] if position < len(self.source) else "\0"

    def _advance(self) -> str:
        char = self.source[self.index]
        self.index += 1
        self.byte_index += len(char.encode("utf-8"))
        if char == "\n":
            self.line += 1
            self.column = 1
        else:
            self.column += 1
        return char

    def _lex_error(self, message: str, start: int | None = None, end: int | None = None) -> LexError:
        start_offset = self.index if start is None else start
        end_offset = start_offset if end is None else end
        span = self.buffer.span(start_offset, end_offset)
        return LexError(
            f"{self.filename}:{span.line}:{span.column}: {message}",
            code="RPR-E0001",
            stage="lexer",
            span=span,
            syntax_mode=self.buffer.syntax_mode,
        )

    def _append_token(self, token: Token) -> None:
        if len(self.tokens) >= MAX_TOKEN_COUNT:
            raise self._lex_error(f"token limit ({MAX_TOKEN_COUNT}) exceeded")
        self.tokens.append(token)

    def _emit_token(
        self,
        kind: str,
        value: str,
        start_line: int,
        start_column: int,
        start_byte: int,
    ) -> None:
        self._append_token(Token(
            kind, value, start_line, start_column,
            start_byte, self.byte_index, self.line, self.column, self.filename,
        ))

    def _skip_comment(self) -> None:
        while not self._at_end() and self._peek() != "\n":
            self._advance()

    def _string(self) -> None:
        start_line, start_column, start_byte = self.line, self.column, self.byte_index
        self._advance()
        value: list[str] = []
        escapes = {"n": "\n", "r": "\r", "t": "\t", '"': '"', "\\": "\\"}
        while not self._at_end() and self._peek() != '"':
            char = self._advance()
            if char == "\n":
                raise self._lex_error(
                    "string literal cannot span lines", start_offset, self.index
                )
            if char == "\\":
                if self._at_end():
                    break
                escaped = self._advance()
                if escaped not in escapes:
                    raise self._lex_error(
                        f"unknown escape sequence \\{escaped}",
                        self.index - 2,
                        self.index,
                    )
                value.append(escapes[escaped])
            else:
                value.append(char)
        if self._at_end():
            raise self._lex_error(
                "unterminated string literal", start_offset, self.index
            )
        self._advance()
        self._emit_token("STRING", "".join(value), start_line, start_column, start_byte)

    def _number(self) -> None:
        start = self.index
        start_line, start_column, start_byte = self.line, self.column, self.byte_index
        while self._peek().isdigit():
            self._advance()
        if self._peek() == "." and self._peek(1).isascii() and self._peek(1).isdigit():
            self._advance()
            while self._peek().isdigit():
                self._advance()
        self._emit_token("NUMBER", self.source[start:self.index], start_line, start_column, start_byte)

    def _identifier(self) -> None:
        start = self.index
        start_line, start_column, start_byte = self.line, self.column, self.byte_index
        while self._peek().isalnum() or self._peek() == "_":
            self._advance()
        value = self.source[start:self.index]
        canonical = self.keyword_aliases.get(value)
        kind = canonical.upper() if canonical is not None else (
            value.upper() if value in KEYWORDS else "IDENT"
        )
        self._emit_token(kind, value, start_line, start_column, start_byte)

    def _operator_or_punctuation(self) -> None:
        start_line, start_column, start_byte = self.line, self.column, self.byte_index
        triplet = self.source[self.index:self.index + 3]
        if triplet in self._THREE_CHAR:
            for _ in range(3):
                self._advance()
            self.tokens.append(Token(triplet, triplet, start_line, start_column))
            return
        if token_is_reserved(triplet):
            for _ in range(3):
                self._advance()
            self._emit_token("CATALOG_OPERATOR", triplet, start_line, start_column, start_byte)
            return
        pair = self._peek() + self._peek(1)
        if pair in self._TWO_CHAR:
            self._advance()
            self._advance()
            self._emit_token(pair, pair, start_line, start_column, start_byte)
            return
        char = self._peek()
        if char in self._ONE_CHAR:
            self._advance()
            self._emit_token(char, char, start_line, start_column, start_byte)
            return
        raise self._lex_error(f"unexpected character {char!r}", start_offset, start_offset + 1)


def tokenize(
    source: str | SourceBuffer,
    filename: str = "<memory>",
    *,
    keyword_aliases: dict[str, str] | None = None,
) -> list[Token]:
    return Lexer(source, filename, keyword_aliases=keyword_aliases).tokenize()
