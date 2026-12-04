"""Recursive-descent statements and Pratt expressions for Reaper."""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any

from .errors import ParseError
from .lexer import Token, tokenize
from .source import SourceSpan
from .source_profile import localize_parse_message, span_for_token

# Keep recursive descent below Python's recursion ceiling while matching the
# reference C parser's 256-level expression limit. Block nesting is stricter
# because each level also owns a statement-list frame.
MAX_EXPRESSION_DEPTH = 256
MAX_BLOCK_DEPTH = 128


def _cover_spans(*spans: SourceSpan | None) -> SourceSpan | None:
    """Cover a collection of token/source spans without losing UTF-8 coordinates."""
    valid = [span for span in spans if span is not None]
    if not valid:
        return None
    first = min(valid, key=lambda span: span.start)
    last = max(valid, key=lambda span: span.end)
    if first.source_id != last.source_id:
        return None
    return SourceSpan(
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


@dataclass(slots=True)
class Node:
    kind: str
    token: Token
    value: Any = None
    children: list["Node"] | None = None
    metadata: dict[str, Any] | None = None
    end_token: Token | None = field(default=None, repr=False, compare=False)
    span: SourceSpan | None = field(default=None, repr=False, compare=False)
    start_token: Token | None = field(default=None, repr=False, compare=False)

    def __post_init__(self) -> None:
        if self.span is not None:
            return
        children = self.children or []
        if self.start_token is not None:
            start_span = getattr(self.start_token, "span", None)
        elif self.kind in {"binary", "index"} and children and children[0].span is not None:
            start_span = children[0].span
        else:
            start_span = getattr(self.token, "span", None)
        if self.end_token is not None:
            end_span = getattr(self.end_token, "span", None)
        elif children and children[-1].span is not None:
            end_span = children[-1].span
        else:
            end_span = getattr(self.token, "span", None)
        self.span = _cover_spans(start_span, end_span)


_PRECEDENCE = {
    "::": 1, "->": 1,
    "OR": 2,
    "AND": 3,
    "==": 4, "!=": 4, "<": 4, "<=": 4, ">": 4, ">=": 4,
    "++": 5, "..": 5,
    "+": 6, "-": 6,
    "*": 7, "/": 7, "//": 7, "%": 7,
    "**": 8,
}


class Parser:
    def __init__(
        self,
        tokens: list[Token],
        filename: str = "<memory>",
        *,
        flow_arrows: bool = False,
        source_buffer: SourceBuffer | None = None,
    ) -> None:
        self.tokens = tokens
        self.filename = filename
        self.flow_arrows = flow_arrows
        self.source_buffer = source_buffer
        self.current = 0
        self._expression_depth = 0
        self._block_depth = 0

    def parse(self) -> Node:
        statements = self._parse_statements("EOF")
        eof = self._peek()
        return Node("program", eof, children=statements, end_token=eof)

    def _parse_statements(self, terminator: str) -> list[Node]:
        statements: list[Node] = []
        self._skip_newlines()
        while not self._check(terminator) and not self._check("EOF"):
            if self._check("PIPE"):
                raise self._error(
                    self._peek(),
                    "flow step requires a preceding expression",
                )
            statement = self._statement()
            statement.end_token = self._previous()
            self._attach_flow_continuations(statement)
            statements.append(statement)
            self._statement_end()
        return statements

    def _attach_flow_continuations(self, statement: Node) -> None:
        """Attach indented, line-leading flow steps to the previous expression."""
        if statement.kind not in {"declare", "change", "emit", "yield", "expression"}:
            return
        if not statement.children:
            return

        target = statement.children[0]
        while True:
            saved = self.current
            self._skip_newlines()
            if not self._check("PIPE"):
                self.current = saved
                return

            pipe = self._advance()
            step = self._expression()
            target = Node(
                "binary", pipe, value="::", children=[target, step],
                end_token=step.end_token or step.token,
            )
            statement.children[0] = target
            statement.end_token = target.end_token

    def _statement(self) -> Node:
        if self._match("MAZA"):
            token = self._previous()
            specifier = self._consume("STRING", "expected a quoted .rpr foundation path after 'maza'")
            self._consume("AS", "MAZA requires an explicit namespace alias after 'as'")
            alias = self._consume("IDENT", "expected a namespace alias after 'as'")
            return Node("maza", token, value=(specifier.value, alias.value))
        if self._match("IMPORT"):
            token = self._previous()
            specifier = self._consume("STRING", "expected a quoted Reaper module path after 'import'")
            alias = None

            if self._match("AS"):
                alias = self._consume(
                    "IDENT",
                    "expected an import alias after 'as'",
                ).value

            return Node("import", token, value=(specifier.value, alias))

        if self._match("EXPORT"):
            token = self._previous()

            if self._check("MAKE") or self._check("VARY") or self._check("CRAFT"):
                declaration = self._statement()
                if declaration.kind not in {"declare", "function"}:
                    raise self._error(token, "inline export must declare a name or craft")
                return Node("export", token, children=[declaration])

            name = self._consume("IDENT", "expected a name after 'export'")
            return Node("export", token, value=name.value)

        if self._match("MAKE", "VARY"):
            declaration = self._previous()
            name = self._consume("IDENT", "expected a name after declaration")
            declared_type = None
            if self._match(":"):
                declared_type = self._consume("IDENT", "expected a fixed-width type after ':'").value
            self._consume(":=", "expected ':=' after the name or type annotation")
            value = self._expression()
            return Node("declare", declaration, value=(name.value, declaration.kind == "VARY"), children=[value])
        if self._match("REG"):
            declaration = self._previous()
            name = self._consume("IDENT", "expected a register name after 'reg'")
            self._consume(":=", "expected ':=' after the register name")
            return Node("register", declaration, value=name.value, children=[self._expression()])
        if self._match("CHANGE"):
            token = self._previous()
            name = self._consume("IDENT", "expected a mutable name after 'change'")
            self._consume(":=", "expected ':=' after the name")
            value = self._expression()

            return Node("change", token, value=name.value, children=[value])

        if self._match("EMIT"):
            token = self._previous()
            return Node("emit", token, children=[self._expression()])

        if self._match("YIELD"):
            token = self._previous()
            if self._check("NEWLINE") or self._check(";") or self._check("}") or self._check("EOF"):
                return Node("yield", token)
            return Node("yield", token, children=[self._expression()])
        if self._match("CRAFT", "SCENARIO"):
            return self._function_declaration(self._previous())
        if self._match("CONTINUE"):
            token = self._previous()
            if self.loop_depth == 0:
                raise self._error(token, "'continue' can only be used inside a loop")
            return Node("continue", token)
        if self._match("WHEN"):
            return self._when(self._previous())

        if self._match("EACH"):
            return self._each(self._previous())

        if self._match("LOOP"):
            token = self._previous()
            self._consume("WHILE", "expected 'while' after 'loop'")
            condition = self._expression()
            self.loop_depth += 1
            try:
                body = self._block()
            finally:
                self.loop_depth -= 1
            return Node("while", token, children=[condition, body])
        if self._match("ATTEMPT"):
            return self._attempt(self._previous())
        expression = self._expression()
        return Node("expression", expression.token, children=[expression])

    def _match_statement(self, token: Token) -> Node:
        subject = self._expression()
        self._consume("{", "expected '{' after match value")
        cases: list[Node] = []
        self._skip_newlines()
        while not self._check("}") and not self._check("EOF"):
            case_token = self._consume("CASE", "expected 'case' in match block")
            pattern = self._pattern()
            guard = self._expression() if self._match("IF") else None
            body = self._block()
            cases.append(Node("match_case", case_token, value=pattern,
                              children=[guard, body] if guard is not None else [body]))
            self._skip_newlines()
        self._consume("}", "expected '}' after match cases")
        if not cases:
            raise self._error(token, "match needs at least one case")
        return Node("match", token, children=[subject, *cases])

    def _pattern(self) -> Any:
        if self._match("NUMBER"):
            token = self._previous()
            return ("literal", float(token.value) if "." in token.value else int(token.value))
        if self._match("STRING"):
            return ("literal", self._previous().value)
        if self._match("TRUE", "FALSE"):
            return ("literal", self._previous().kind == "TRUE")
        if self._match("NOTHING"):
            return ("literal", None)
        if self._match("-"):
            token = self._consume("NUMBER", "expected a number after '-' in pattern")
            value = float(token.value) if "." in token.value else int(token.value)
            return ("literal", -value)
        if self._match("IDENT"):
            name = self._previous().value
            if name == "_":
                return ("wildcard",)
            if self._match("("):
                items = []
                self._skip_newlines()
                if not self._check(")"):
                    while True:
                        items.append(self._pattern())
                        self._skip_newlines()
                        if not self._match(","):
                            break
                        self._skip_newlines()
                self._consume(")", "expected ')' after variant pattern")
                return ("variant", name, tuple(items))
            return ("bind", name)
        if self._match("["):
            token = self._previous()
            items: list[Node] = []
            self._skip_newlines()

            if not self._check("]"):
                while True:
                    items.append(self._expression())
                    self._skip_newlines()
                    if not self._match(","):
                        break
                    self._skip_newlines()

            closing = self._consume("]", "expected ']' after list")
            return Node("list", token, children=items, end_token=closing)

        if self._match("{"):
            token = self._previous()
            entries: list[Node] = []
            self._skip_newlines()

            if not self._check("}"):
                while True:
                    key = self._expression()
                    self._consume(":", "expected ':' between dictionary key and value")
                    value = self._expression()
                    entries.extend((key, value))
                    self._skip_newlines()
                    if not self._match(",", ";"):
                        break
                    self._skip_newlines()

            closing = self._consume("}", "expected '}' after dictionary")
            return Node("map", token, children=entries, end_token=closing)
        raise self._error(self._peek(), "expected an expression")

    def _statement_end(self) -> None:
        if self._match("NEWLINE", ";"):
            while self._match("NEWLINE", ";"):
                pass
            return

        if self._check("}") or self._check("EOF"):
            return
        raise self._error(self._peek(), "expected a new line or ';' after this statement")

    def _skip_newlines(self) -> None:
        while self._match("NEWLINE"):
            pass

    def _match(self, *kinds: str) -> bool:
        if self._peek().kind in kinds:
            self._advance()
            return True
        return False

    def _consume(self, kind: str, message: str) -> Token:
        if self._check(kind):
            return self._advance()
        raise self._error(self._peek(), message)

    def _check(self, kind: str) -> bool:
        return self._peek().kind == kind

    def _advance(self) -> Token:
        if not self._check("EOF"):
            self.current += 1
        return self._previous()

    def _peek(self) -> Token:
        return self.tokens[self.current]

    def _peek_next(self) -> Token:
        return self.tokens[min(self.current + 1, len(self.tokens) - 1)]

    def _previous(self) -> Token:
        return self.tokens[self.current - 1]

    def _error(self, token: Token, message: str) -> ParseError:
        detail = localize_parse_message(token.locale, message)
        found = token.value or token.kind
        language = "ru" if token.locale == "most" else token.locale
        if language == "ru":
            suffix = f"(обнаружено {found})"
        elif language == "uk":
            suffix = f"(виявлено {found})"
        else:
            suffix = f"(found {found})"
        return ParseError(
            f"{self.filename}:{token.line}:{token.column}: {detail} {suffix}",
            span=span_for_token(token, self.filename),
            syntax_mode=token.syntax_mode,
            locale=token.locale,
        )


def parse(source: str, filename: str = "<memory>", syntax: str | None = None) -> Node:
    """Parse one source file through its selected surface syntax and shared AST."""
    return Parser(tokenize(source, filename, syntax=syntax), filename).parse()
