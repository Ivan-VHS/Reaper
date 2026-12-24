"""Bounded tokenizer for OPL v1."""
from __future__ import annotations

import json
from dataclasses import dataclass

from .diagnostics import OplDiagnostic, SourceSpan

MAX_SOURCE_CHARS = 1024 * 1024
MAX_TOKENS = 100_000
MAX_TOKEN_CHARS = 65_536
MAX_INTEGER_MAGNITUDE = 1 << 63

_KEYWORDS = {
    "oplague": "OPLAGUE",
    "workspace": "WORKSPACE",
    "root": "ROOT",
    "max_files": "MAX_FILES",
    "max_file_bytes": "MAX_FILE_BYTES",
    "policy": "POLICY",
    "mode": "MODE",
    "read_only": "READ_ONLY",
    "allowed_architectures": "ALLOWED_ARCHITECTURES",
    "require_signature": "REQUIRE_SIGNATURE",
    "inspect": "INSPECT",
    "inf": "INF",
    "udrv": "UDRV",
    "pe": "PE",
    "driver": "DRIVER",
    "dll": "DLL",
    "config": "CONFIG",
    "as": "AS",
    "require": "REQUIRE",
    "report": "REPORT",
    "json": "JSON",
    "and": "AND",
    "or": "OR",
    "not": "NOT",
    "in": "IN",
    "true": "TRUE",
    "false": "FALSE",
}

_SINGLE = {
    "{": "LBRACE",
    "}": "RBRACE",
    "(": "LPAREN",
    ")": "RPAREN",
    "[": "LBRACKET",
    "]": "RBRACKET",
    ";": "SEMICOLON",
    ",": "COMMA",
    ".": "DOT",
    "-": "MINUS",
}
_DOUBLE = {
    "==": "EQ",
    "!=": "NE",
    "<=": "LE",
    ">=": "GE",
}
_COMPARE = {"<": "LT", ">": "GT"}


@dataclass(frozen=True, slots=True)
class Token:
    kind: str
    value: object
    lexeme: str
    span: SourceSpan


class Lexer:
    def __init__(self, source: str) -> None:
        if not isinstance(source, str):
            raise TypeError("OPL source must be text")
        if len(source) > MAX_SOURCE_CHARS:
            raise OplDiagnostic("OPL-E001", f"source exceeds {MAX_SOURCE_CHARS} characters")
        self.source = source
        self.length = len(source)
        self.offset = 0
        self.line = 1
        self.column = 1
        self.tokens: list[Token] = []

    def _peek(self, distance: int = 0) -> str:
        position = self.offset + distance
        return self.source[position] if position < self.length else ""

    def _advance(self) -> str:
        char = self._peek()
        if char:
            self.offset += 1
            if char == "\n":
                self.line += 1
                self.column = 1
            else:
                self.column += 1
        return char

    def _span(self, start: int, line: int, column: int) -> SourceSpan:
        return SourceSpan(start, self.offset - start, line, column)

    def _emit(self, kind: str, value: object, start: int, line: int, column: int) -> None:
        if len(self.tokens) >= MAX_TOKENS:
            raise OplDiagnostic("OPL-E002", f"token count exceeds {MAX_TOKENS}", self._span(start, line, column))
        lexeme = self.source[start:self.offset]
        if len(lexeme) > MAX_TOKEN_CHARS:
            raise OplDiagnostic("OPL-E003", f"token exceeds {MAX_TOKEN_CHARS} characters", self._span(start, line, column))
        self.tokens.append(Token(kind, value, lexeme, self._span(start, line, column)))

    def _string(self) -> None:
        start, line, column = self.offset, self.line, self.column
        self._advance()
        while self._peek() and self._peek() != '"':
            char = self._peek()
            if char in "\r\n":
                raise OplDiagnostic("OPL-E004", "newline inside string literal", SourceSpan(start, self.offset - start, line, column))
            if char == "\\":
                self._advance()
                if not self._peek():
                    raise OplDiagnostic("OPL-E004", "unterminated string literal", SourceSpan(start, self.offset - start, line, column))
                self._advance()
            else:
                self._advance()
            if self.offset - start > MAX_TOKEN_CHARS:
                raise OplDiagnostic("OPL-E003", f"string exceeds {MAX_TOKEN_CHARS} characters", SourceSpan(start, self.offset - start, line, column))
        if self._peek() != '"':
            raise OplDiagnostic("OPL-E004", "unterminated string literal", SourceSpan(start, self.offset - start, line, column))
        self._advance()
        raw = self.source[start:self.offset]
        try:
            value = json.loads(raw)
        except json.JSONDecodeError as error:
            raise OplDiagnostic("OPL-E005", f"invalid string escape: {error.msg}", SourceSpan(start, self.offset - start, line, column)) from error
        self._emit("STRING", value, start, line, column)

    def tokenize(self) -> list[Token]:
        while self.offset < self.length:
            char = self._peek()
            if char.isspace():
                self._advance()
                continue
            if char == "#":
                while self._peek() and self._peek() != "\n":
                    self._advance()
                continue

            start, line, column = self.offset, self.line, self.column
            if char == '"':
                self._string()
                continue
            if char.isascii() and (char.isalpha() or char == "_"):
                self._advance()
                while self._peek().isascii() and (self._peek().isalnum() or self._peek() == "_"):
                    self._advance()
                word = self.source[start:self.offset]
                self._emit(_KEYWORDS.get(word, "IDENT"), word, start, line, column)
                continue
            if char.isascii() and char.isdigit():
                self._advance()
                while self._peek().isascii() and self._peek().isdigit():
                    self._advance()
                raw = self.source[start:self.offset]
                try:
                    value = int(raw)
                except ValueError as error:
                    raise OplDiagnostic("OPL-E007", "integer literal exceeds the supported range", self._span(start, line, column)) from error
                if value > MAX_INTEGER_MAGNITUDE:
                    raise OplDiagnostic("OPL-E007", "integer literal exceeds signed 64-bit range", self._span(start, line, column))
                self._emit("INTEGER", value, start, line, column)
                continue
            pair = char + self._peek(1)
            if pair in _DOUBLE:
                self._advance()
                self._advance()
                self._emit(_DOUBLE[pair], pair, start, line, column)
                continue
            if char in _COMPARE:
                self._advance()
                self._emit(_COMPARE[char], char, start, line, column)
                continue
            if char in _SINGLE:
                self._advance()
                self._emit(_SINGLE[char], char, start, line, column)
                continue
            raise OplDiagnostic("OPL-E006", f"unexpected character {char!r}", SourceSpan(start, 1, line, column))

        eof_span = SourceSpan(self.offset, 0, self.line, self.column)
        if len(self.tokens) >= MAX_TOKENS:
            raise OplDiagnostic(
                "OPL-E002",
                f"token count exceeds {MAX_TOKENS}",
                eof_span,
            )
        self.tokens.append(Token("EOF", None, "", eof_span))
        return self.tokens


def tokenize(source: str) -> list[Token]:
    """Tokenize source after enforcing the language source/token bounds."""
    return Lexer(source).tokenize()
