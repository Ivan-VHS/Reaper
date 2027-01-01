"""Tokenizer for Reaper source files."""

from __future__ import annotations

from dataclasses import dataclass, field, replace


from .errors import LexError
from .source import SourceSpan
from .source_profile import (
    localize_lex_message,
    prepare_source,
    span_from_offsets,
)
from .glyphs import ALPHABET as GLYPH_ALPHABET, match_glyph
from .token_catalog import token_is_reserved
from .unicode_xid import is_xid_continue, is_xid_start
from .syntax_profiles import (
    CLASSIC_KEYWORD_ALIASES,
    KA_KEYWORD_ALIASES,
    MOST_UK_KEYWORD_ALIASES,
    resolve_syntax_profile,
)

# Backwards-compatible union consumed by editor services. Tokenization itself
# always resolves the active profile and never applies this global union.
KEYWORD_ALIASES = {
    **REAPER_KEYWORD_ALIASES,
    **MOST_UK_KEYWORD_ALIASES,
    **CLASSIC_KEYWORD_ALIASES,
    **KA_KEYWORD_ALIASES,
}


MAX_SOURCE_CHARS = 4_000_000
MAX_SOURCE_BYTES = 16 * 1024 * 1024
MAX_TOKEN_COUNT = 1_000_000
MAX_IDENTIFIER_CHARS = 4_096
MAX_NUMERIC_LITERAL_CHARS = 256


KEYWORDS = {
    "make", "vary", "reg", "change", "craft", "scenario", "yield", "emit", "when",
    "otherwise", "each", "in", "loop", "while", "break", "continue", "true", "false",
    "nothing", "and", "or", "not", "import", "export", "as",
    "attempt", "recover", "finally", "throw", "match", "case", "if",
}

# Exact Russian spellings map to canonical REAPER keyword spellings.
# "runtime" aliases are accepted by the 0.1 reference grammar; additional words
# are reserved lexically for the evolving native grammar and do not imply parsing.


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
    span: SourceSpan | None = field(default=None, compare=False)
    syntax_mode: str = "classic"
    locale: str = "en"
    grammar_id: str = "reaper-core-v1"

    @property
    def start(self) -> int | None:
        return None if self.span is None else self.span.start

    @property
    def end(self) -> int | None:
        return None if self.span is None else self.span.end


class Lexer:
    """Convert source text into a profile-aware, position-aware token stream."""

    _TWO_CHAR = {":=", "==", "!=", "<=", ">=", "//", "**", "++", "::", "..", "+-", "--", "=+", "??"}
    _DOMAIN_TAGS = frozenset({"bus"})
    _ONE_CHAR = set("+-*/%<>(){}[],:;>.")
    _MULTI_CHAR = (
        "&&&", "...", "..<", "..="
        "::!", "::*", "::?", "::@"
        "<<<", ">>>", "|=>", "|>>"
        "|||", "-+", "--", "=>"
        "?.", "??"
    )
    _RESERVED_MULTI_CHAR = frozenset({
        "...", "|>>", "|=>", "&&&", "|||", "<<<", ">>>",
        "::@", "::*", "::?", "::!", "=>", "-+", "--",
    })
    _GLYPH_CHARS = frozenset(GLYPH_ALPHABET)
    _DOMAIN_TAGS = frozenset({"bus"})
    _RESERVED_MULTI_CHAR = frozenset({
        "...", "=>", "|>>", "|=>", "-+", "--", "&&&", "|||",
        "<<<", ">>>", "::@", "::*", "::?", "::!",
    })
    # Scan registered multi-character forms longest-first. Keep :: and ..
    # on their contextual paths, and leave ?? behind the expressive-v2 gate.
    _MULTI_CHAR = tuple(sorted(
        (_TWO_CHAR - {"::", "..", "??"})
        | {
            "...", "=>", "|>>", "|=>", "-+", "&&&", "|||",
            "<<<", ">>>", "::@", "::*", "::?", "::!",
        },
        key=lambda value: (-len(value), value),
    ))

    def __init__(self, source: str, filename: str = "<memory>", syntax: str | None = None) -> None:
        self.original_source = source
        self.filename = filename
        self.profile = resolve_syntax_profile(syntax, filename)
        self.prepared = prepare_source(
            source, filename, default_locale=self.profile.default_locale
        )
        self.source = self.prepared.text
        self.index = 0
        self.byte_index = 0
        self.line = 1
        self.column = 1
        self.tokens: list[Token] = []
        self._delimiter_stack: list[str] = []

    def tokenize(self) -> list[Token]:
        if not isinstance(self.source, str):
            raise LexError(f"{self.filename}: source must be text")
        if len(self.source) > MAX_SOURCE_CHARS:
            raise LexError(
                f"{self.filename}: source exceeds the {MAX_SOURCE_CHARS}-character limit"
            )
        try:
            source_bytes = len(self.source.encode("utf-8", errors="strict"))
        except UnicodeEncodeError as error:
            prefix = self.source[:error.start]
            line = prefix.count("\n") + 1
            column = len(prefix.rsplit("\n", 1)[-1]) + 1
            raise LexError(
                f"{self.filename}:{line}:{column}: source contains an invalid Unicode surrogate"
            ) from error
        if source_bytes > MAX_SOURCE_BYTES:
            raise LexError(
                f"{self.filename}: source exceeds the {MAX_SOURCE_BYTES}-byte UTF-8 limit"
            )
        nul_index = self.source.find("\0")
        if nul_index >= 0:
            prefix = self.source[:nul_index]
            line = prefix.count("\n") + 1
            column = len(prefix.rsplit("\n", 1)[-1]) + 1
            raise LexError(f"{self.filename}:{line}:{column}: NUL is not allowed in source text")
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
                self._token("NEWLINE", "\n")
            elif char == "#":
                self._skip_comment()
            elif char == "_" and (
                self._peek(1) == "_"
                or (self._peek(1).isascii() and self._peek(1).isalnum())
                or (self.profile.unicode_identifiers and self._peek(1).isalpha())
            ):
                # A leading underscore followed by identifier characters is a
                # name, even though underscore also belongs to the glyph alphabet.
                self._identifier()
            elif char in self._GLYPH_CHARS:
                self._glyph_operator()
            elif char == '"':
                self._string()
            elif char.isascii() and char.isdigit():
                self._number()
            elif (char.isascii() and (char.isalpha() or char == "_")) or is_xid_start(char):
                # Exact localized aliases are accepted in every profile. Arbitrary
                # Unicode identifiers remain gated by the selected source profile.
                self._identifier()
            else:
                self._operator_or_punctuation()
        eof_span = self._span(self.index, self.byte_index, self.line, self.column)
        self._append_token(Token("EOF", "", self.line, self.column, eof_span))
        return self.tokens

    def _at_end(self) -> bool:
        return self.index >= len(self.source)

    def _peek(self, offset: int = 0) -> str:
        position = self.index + offset
        return self.source[position] if position < len(self.source) else "\0"

    def _advance(self) -> str:
        char = self.source[self.index]
        try:
            byte_length = len(char.encode("utf-8"))
        except UnicodeEncodeError as error:
            raise LexError(
                f"{self.filename}:{self.line}:{self.column}: "
                "source contains an invalid Unicode scalar value"
            ) from error
        self.index += 1
        self.byte_index += byte_length
        if char == "\n":
            self.line += 1
            self.column = 1
        else:
            self.column += 1
        return char

    def _span(self, start: int, byte_start: int, line: int, column: int) -> SourceSpan:
        return SourceSpan(
            start=start, end=self.index, line=line, column=column,
            end_line=self.line, end_column=self.column,
            byte_start=byte_start, byte_end=self.byte_index,
            source_id=self.filename,
        )

    def _append_token(self, token: Token) -> None:
        if len(self.tokens) >= MAX_TOKEN_COUNT:
            start = token.start if token.start is not None else self.index
            end = token.end if token.end is not None else start
            self._raise_lex_error(
                f"token limit ({MAX_TOKEN_COUNT}) exceeded", start, end
            )
        offset = token.start if token.start is not None else self.index
        mode, locale = self._profile_at(offset)
        self.tokens.append(
            replace(
                token,
                syntax_mode=mode,
                locale=locale,
                grammar_id=self.profile.grammar_id,
            )
        )
        delimiter_openers = {"(", "[", "{"}
        delimiter_closers = {")": "(", "]": "[", "}": "{"}
        if token.kind in delimiter_openers:
            self._delimiter_stack.append(token.kind)
        elif token.kind in delimiter_closers:
            if self._delimiter_stack and self._delimiter_stack[-1] == delimiter_closers[token.kind]:
                self._delimiter_stack.pop()

    def _emit_token(
        self, kind: str, value: str, line: int, column: int, byte_start: int
    ) -> None:
        start = self.index - len(value)
        self._append_token(Token(
            kind, value, line, column,
            self._span(start, byte_start, line, column),
        ))

    def _triplet_is_balanced_delimiters(self, value: str) -> bool:
        """Return false if this lexeme would consume a delimiter opened earlier."""
        openers = {"(": ")", "[": "]", "{": "}"}
        closers = {")": "(", "]": "[", "}": "{"}
        stack = list(self._delimiter_stack)
        base_depth = len(stack)
        for char in value:
            if char in openers:
                stack.append(char)
            elif char in closers and stack and stack[-1] == closers[char]:
                if len(stack) <= base_depth:
                    return False
                stack.pop()
        return True

    def _profile_at(self, offset: int) -> tuple[str, str]:
        if self.prepared is None:
            return "classic", "en"
        return self.prepared.profile_at(offset)

    def _raise_lex_error(self, message: str, start: int, end: int) -> None:
        span = span_from_offsets(self.original_source, self.filename, start, end)
        mode, locale = self._profile_at(start)
        localized = localize_lex_message(locale, message)
        raise LexError(
            f"{self.filename}:{span.line}:{span.col}: {localized}",
            span=span,
            syntax_mode=mode,
            locale=locale,
        )

    def _token(self, kind: str, value: str) -> None:
        start, byte_start = self.index, self.byte_index
        line, column = self.line, self.column
        self._advance()
        self._append_token(Token(kind, value, line, column,
                                 self._span(start, byte_start, line, column)))

    def _skip_comment(self) -> None:
        while not self._at_end() and self._peek() != "\n":
            self._advance()

    def _string(self) -> None:
        start_line, start_column = self.line, self.column
        start, byte_start = self.index, self.byte_index
        self._advance()
        value: list[str] = []
        escapes = {"n": "\n", "r": "\r", "t": "\t", '"': '"', "\\": "\\"}
        while not self._at_end() and self._peek() != '"':
            char = self._advance()
            if char == "\n":
                self._raise_lex_error(
                    "string literal cannot span lines",
                    self.index - 1,
                    self.index,
                )
            if char == "\\":
                if self._at_end():
                    break
                escaped = self._advance()
                if escaped not in escapes:
                    self._raise_lex_error(
                        f"unknown escape sequence \\{escaped}",
                        self.index - 2,
                        self.index,
                    )
                value.append(escapes[escaped])
            else:
                value.append(char)
        if self._at_end():
            self._raise_lex_error(
                "unterminated string literal", start, start + 1
            )
        self._advance()
        self._append_token(Token(
            "STRING", "".join(value), start_line, start_column,
            self._span(start, byte_start, start_line, start_column),
        ))

    def _number(self) -> None:
        start = self.index
        start_line, start_column = self.line, self.column
        byte_start = self.byte_index
        while self._peek().isascii() and self._peek().isdigit():
            self._advance()
            if self.index - start > MAX_NUMERIC_LITERAL_CHARS:
                raise LexError(
                    f"{self.filename}:{start_line}:{start_column}: numeric literal exceeds "
                    f"the {MAX_NUMERIC_LITERAL_CHARS}-character limit"
                )
        if self._peek() == "." and self._peek(1).isascii() and self._peek(1).isdigit():
            self._advance()
            while self._peek().isascii() and self._peek().isdigit():
                self._advance()
                if self.index - start > MAX_NUMERIC_LITERAL_CHARS:
                    raise LexError(
                        f"{self.filename}:{start_line}:{start_column}: numeric literal exceeds "
                        f"the {MAX_NUMERIC_LITERAL_CHARS}-character limit"
                    )
        self._append_token(Token(
            "NUMBER", self.source[start:self.index], start_line, start_column,
            self._span(start, byte_start, start_line, start_column),
        ))

    def _identifier(self) -> None:
        start_line, start_column = self.line, self.column
        start, byte_start = self.index, self.byte_index
        while (
            (self._peek().isascii() and self._peek().isalnum())
            or self._peek() == "_"
            or is_xid_continue(self._peek())
        ):
            self._advance()
        if self.index - start > MAX_IDENTIFIER_CHARS:
            raise LexError(
                f"{self.filename}:{start_line}:{start_column}: identifier exceeds "
                f"the {MAX_IDENTIFIER_CHARS}-character limit"
            )
        value = self.source[start:self.index]
        _mode, locale = self._profile_at(start)
        aliases = self.profile.keyword_aliases
        if locale == "uk" and self.profile.default_locale != "uk":
            aliases = MOST_UK_KEYWORD_ALIASES
        canonical = aliases.get(value)
        if not value.isascii() and canonical is None and not self.profile.unicode_identifiers:
            self._raise_lex_error(
                "non-ASCII identifiers require a Unicode-enabled syntax profile",
                start,
                self.index,
            )
        kind = canonical.upper() if canonical is not None else (
            value.upper() if value in KEYWORDS else "IDENT"
        )
        self._append_token(Token(
            kind, value, start_line, start_column,
            self._span(start, byte_start, start_line, start_column),
        ))

    def _scan_context_tag(self) -> bool:
        """Scan ::# metadata anywhere; domain directives only at statement start."""
        if self.source.startswith("::#", self.index):
            start_line, start_column = self.line, self.column
            start, byte_start = self.index, self.byte_index
            for _ in range(3):
                self._advance()
            first = self._peek()
            if not (first.isascii() and (first.isalpha() or first == "_")):
                self._raise_lex_error(
                    "expected an identifier after '::#'", start, self.index
                )
            while self._peek().isascii() and (
                self._peek().isalnum() or self._peek() == "_"
            ):
                self._advance()
            value = self.source[start:self.index]
            self._append_token(Token(
                "META_TAG", value, start_line, start_column,
                self._span(start, byte_start, start_line, start_column),
            ))
            return True

        line_start = self.source.rfind("\n", 0, self.index) + 1
        if self.source[line_start:self.index].strip(" \t"):
            return False

        if not self.source.startswith("::", self.index):
            return False
        word_start = self.index + 2
        cursor = word_start
        while cursor < len(self.source) and self.source[cursor].isascii() and (
            self.source[cursor].isalnum() or self.source[cursor] == "_"
        ):
            cursor += 1
        domain = self.source[word_start:cursor]
        if domain not in self._DOMAIN_TAGS:
            return False
        if cursor < len(self.source) and self.source[cursor].isascii() and (
            self.source[cursor].isalnum() or self.source[cursor] == "_"
        ):
            return False

        start_line, start_column = self.line, self.column
        start, byte_start = self.index, self.byte_index
        for _ in range(cursor - start):
            self._advance()
        value = self.source[start:self.index]
        self._append_token(Token(
            "DOMAIN_TAG", value, start_line, start_column,
            self._span(start, byte_start, start_line, start_column),
        ))
        return True

    def _glyph_operator(self) -> None:
        if self._scan_context_tag():
            return
        # The glyph alphabet has its own scanner path. Apply the same longest
        # match here before recognizing a shorter registered glyph run.
        for lexeme in self._MULTI_CHAR:
            if lexeme in {"??", "..=", "..<"} and self.profile.grammar_id != "reaper-expressive-v2":
                continue
            if self.source.startswith(lexeme, self.index):
                start_line, start_column = self.line, self.column
                start, byte_start = self.index, self.byte_index
                for _ in lexeme:
                    self._advance()
                kind = (
                    "CATALOG_OPERATOR" if token_is_reserved(lexeme)
                    else "RESERVED_OPERATOR" if lexeme in self._RESERVED_MULTI_CHAR
                    else lexeme
                )
                self._append_token(Token(
                    kind, lexeme, start_line, start_column,
                    self._span(start, byte_start, start_line, start_column),
                ))
                return
        triplet = self.source[self.index:self.index + 3]
        if token_is_reserved(triplet) and self._triplet_is_balanced_delimiters(triplet):
            start_line, start_column = self.line, self.column
            start, byte_start = self.index, self.byte_index
            for _ in range(3):
                self._advance()
            self._append_token(Token(
                "CATALOG_OPERATOR", triplet, start_line, start_column,
                self._span(start, byte_start, start_line, start_column),
            ))
            return
        glyph = match_glyph(self.source, self.index)
        if glyph is None or not self._triplet_is_balanced_delimiters(glyph):
            self._operator_or_punctuation()
            return
        start_line, start_column = self.line, self.column
        start, byte_start = self.index, self.byte_index
        for _ in glyph:
            self._advance()
        self._append_token(Token(
            "GLYPH", glyph, start_line, start_column,
            self._span(start, byte_start, start_line, start_column),
        ))

    def _is_function_return_arrow(self) -> bool:
        """Recognize the arrow used by a craft return-type annotation."""
        if not self.tokens or self.tokens[-1].kind != ")":
            return False
        for token in reversed(self.tokens):
            if token.kind in {"{", "}", ";"}:
                return False
            if token.kind == "CRAFT":
                return True
        return False

    def _operator_or_punctuation(self) -> None:
        start_line, start_column = self.line, self.column
        start, byte_start = self.index, self.byte_index
        for lexeme in self._MULTI_CHAR:
            if lexeme in {"??", "..=", "..<"} and self.profile.grammar_id != "reaper-expressive-v2":
                continue
            if self.source.startswith(lexeme, self.index):
                start_line, start_column = self.line, self.column
                start, byte_start = self.index, self.byte_index
                for _ in lexeme:
                    self._advance()
                kind = "RESERVED_OPERATOR" if lexeme in self._RESERVED_MULTI_CHAR else lexeme
                self._append_token(Token(
                    kind, lexeme, start_line, start_column,
                    self._span(start, byte_start, start_line, start_column),
                ))
                return

        triplet = self.source[self.index:self.index + 3]
        # ZDMO's allocation sigil is a real executable token, not a catalog glyph.
        if triplet == "=$=":
            for _ in range(3):
                self._advance()
            self._append_token(Token(
                "=$=", triplet, start_line, start_column,
                self._span(start, byte_start, start_line, start_column),
            ))
            return
        # A catalogue lexeme must not swallow adjacent delimiters that close
        # a currently open list, call, or block (for example, []] or ]]]).
        if token_is_reserved(triplet) and self._triplet_is_balanced_delimiters(triplet):
            for _ in range(3):
                self._advance()
            self._append_token(Token(
                "CATALOG_OPERATOR", triplet, start_line, start_column,
                self._span(start, byte_start, start_line, start_column),
            ))
            return

        triplet = self.source[self.index:self.index + 3]
        if self.profile.grammar_id == "reaper-expressive-v2" and triplet in {"..<", "..="}:
            for _ in range(3):
                self._advance()
            self._append_token(Token(
                triplet, triplet, start_line, start_column,
                self._span(start, byte_start, start_line, start_column),
            ))
            return

        pair = self._peek() + self._peek(1)
        if pair == "-+":
            self._raise_lex_error(
                "unsupported operator sequence '-+'; separate the operators with whitespace",
                start, start + 2,
            )
        if pair == "|>":
            if self._peek(2) == ">":
                self._raise_lex_error(
                    "unsupported operator sequence '|>>'",
                    start, start + 3,
                )
            self._raise_lex_error(
                "'|>' is not supported; use '::' for data flow",
                start, start + len(pair),
            )
        if pair == "|=" and self._peek(2) == ">":
            self._raise_lex_error(
                "unsupported operator sequence '|=>'",
                start, start + 3,
            )
        if pair == "->" and self._is_function_return_arrow():
            self._advance()
            self._advance()
            self._append_token(Token(
                "->", "->", start_line, start_column,
                self._span(start, byte_start, start_line, start_column),
            ))
            return

        if pair == "::":
            line_start = self.source.rfind("\n", 0, self.index) + 1
            is_line_step = not self.source[line_start:self.index].strip(" \t")
            self._advance()
            self._advance()
            # The canonical token works inline and as an indented continuation.
            kind = "PIPE" if is_line_step else "::"
            self._append_token(Token(
                kind, "::", start_line, start_column,
                self._span(start, byte_start, start_line, start_column),
            ))
            return
        if pair == "->":
            self._raise_lex_error(
                "'->' is reserved for function return types; use '::' for data flow",
                start, start + len(pair),
            )

        if pair in self._TWO_CHAR:
            self._advance()
            self._advance()
            self._append_token(Token(
                pair, pair, start_line, start_column,
                self._span(start, byte_start, start_line, start_column),
            ))
            return

        char = self._peek()
        if char in self._ONE_CHAR:
            self._advance()
            self._append_token(Token(
                char, char, start_line, start_column,
                self._span(start, byte_start, start_line, start_column),
            ))
            return
        self._raise_lex_error(
            f"unexpected character {char!r}", start, start + 1
        )


def tokenize(source: str, filename: str = "<memory>", syntax: str | None = None) -> list[Token]:
    return Lexer(source, filename, syntax).tokenize()
