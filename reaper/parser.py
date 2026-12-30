"""Recursive-descent statements and Pratt expressions for Reaper."""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any

from .errors import FAILURE_KINDS, ParseError
from .morph import MORPH_ROLES
from .lexer import Token, tokenize
from .source import SourceBuffer, SourceSpan, Span
from .source_profile import localize_parse_message, span_for_token
from .mood import build_mood_profile, is_mood_modifier


# Keep recursive-descent work bounded before Python's own recursion ceiling.
MAX_BLOCK_DEPTH = 256
MAX_EXPRESSION_DEPTH = 256
MAX_PATTERN_DEPTH = 128
MAX_TYPE_DEPTH = 128


@dataclass(slots=True, init=False)
class Node:
    kind: str
    token: Token
    value: Any
    children: list["Node"] | None
    metadata: dict[str, Any] | None
    end_token: Token | None
    start_token: Token | None
    _span_override: SourceSpan | None
    source_buffer: SourceBuffer | None

    def __init__(
        self,
        kind: str,
        token: Token,
        value: Any = None,
        children: list["Node"] | None = None,
        metadata: dict[str, Any] | None = None,
        end_token: Token | None = None,
        start_token: Token | None = None,
        span: SourceSpan | None = None,
        source_buffer: SourceBuffer | None = None,
    ) -> None:
        self.kind = kind
        self.token = token
        self.value = value
        self.children = children
        self.metadata = metadata
        self.end_token = end_token
        self.start_token = start_token
        self._span_override = span
        self.source_buffer = source_buffer

    @property
    def span(self) -> SourceSpan | None:
        if self._span_override is not None:
            return self._span_override
        spans: list[SourceSpan | None] = [
            getattr(self.start_token or self.token, "span", None)
        ]
        if self.children:
            spans.extend(
                child.span for child in self.children
                if isinstance(child, Node)
            )
        spans.append(getattr(self.end_token, "span", None))
        return _cover_spans(*spans)

    @span.setter
    def span(self, value: SourceSpan | None) -> None:
        self._span_override = value


@dataclass(frozen=True, slots=True)
class ParseReport:
    """A partial program plus all syntax diagnostics collected during recovery."""

    tree: Node
    diagnostics: tuple[ParseError, ...]
    diagnostics_dropped: int = 0

    @property
    def ok(self) -> bool:
        return not self.diagnostics and self.diagnostics_dropped == 0


def _cover_spans(*spans: SourceSpan | None) -> SourceSpan | None:
    """Return a half-open source span covering the supplied source locations."""
    present = [span for span in spans if span is not None]
    if not present:
        return None
    first = present[0]
    last = present[-1]
    if any(span.source_id != first.source_id for span in present):
        return first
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

_PRECEDENCE = {
    "::": 1, "->": 1,
    "??": 2, "=+": 2, "=$=": 2,
    "OR": 3,
    "AND": 4,
    "==": 5, "!=": 5, "<": 5, "<=": 5, ">": 5, ">=": 5, "IN": 5,
    "..": 6, "..=": 6, "..<": 6,
    "++": 7,
    "+": 8, "-": 8, "+-": 8,
    "*": 9, "/": 9, "//": 9, "%": 9,
    "**": 10,
}

_EXPRESSIVE_V2_PRECEDENCE = {
    "::": 1, "??": 2, "=+": 2, "=$=": 2,
    "OR": 3, "AND": 4,
    "==": 5, "!=": 5, "<": 6, "<=": 6, ">": 6, ">=": 6,
    "..": 7, "..<": 7, "..=": 7,
    "++": 8,
    "+": 9, "-": 9, "+-": 9, "--": 9,
    "*": 10, "/": 10, "//": 10, "%": 10,
    "**": 11,
}


class Parser:
    def __init__(
        self,
        tokens: list[Token],
        filename: str = "<memory>",
        *,
        source_buffer: Any | None = None,
    ) -> None:
        if not tokens or tokens[-1].kind != "EOF":
            raise ParseError(f"{filename}: parser requires a token stream ending in EOF")
        if any(token.kind == "EOF" for token in tokens[:-1]):
            raise ParseError(f"{filename}: EOF may only appear as the final token")
        self.tokens = tokens
        self.filename = filename
        self.grammar_id = tokens[0].grammar_id if tokens else "reaper-core-v1"
        self.source_buffer = source_buffer
        self.current = 0
        self._expression_depth = 0
        self._block_depth = 0
        self._pattern_depth = 0
        self._type_depth = 0
        self.loop_depth = 0
        self._recovering = False
        self._recovery_limit = 64
        self._recovery_diagnostics: list[ParseError] = []
        self._recovery_dropped = 0

    def parse(self) -> Node:
        statements = self._parse_statements("EOF")
        eof = self._peek()
        return Node(
            "program",
            eof,
            children=statements,
            end_token=eof,
            source_buffer=self.source_buffer,
        )

    def parse_recovering(self, max_diagnostics: int = 64) -> ParseReport:
        """Parse as much as possible, retaining valid statements and diagnostics.

        Unlike :meth:`parse`, this mode synchronizes at statement boundaries
        and continues inside nested blocks when delimiter structure is sound.
        Lexical errors are still raised by the lexer before this method runs.
        """
        if self.current != 0:
            raise RuntimeError("parse_recovering() must be called before parsing starts")
        if max_diagnostics < 0:
            raise ValueError("max_diagnostics cannot be negative")
        self._recovering = True
        self._recovery_limit = 64 if max_diagnostics == 0 else min(max_diagnostics, 256)
        self._recovery_diagnostics.clear()
        self._recovery_dropped = 0
        tree = self.parse()
        return ParseReport(
            tree=tree,
            diagnostics=tuple(self._recovery_diagnostics),
            diagnostics_dropped=self._recovery_dropped,
        )

    def _parse_statements(self, terminator: str) -> list[Node]:
        statements: list[Node] = []
        self._skip_newlines()
        while not self._check(terminator) and not self._check("EOF"):
            statement_start = self.current
            try:
                if self._check("PIPE"):
                    raise self._error(
                        self._peek(),
                        "flow step requires a preceding expression",
                    )
                statement = self._statement()
                statement.end_token = self._previous()
                self._attach_flow_continuations(statement)
                self._statement_end()
                statements.append(statement)
            except ParseError as error:
                if not self._recovering:
                    raise
                self._record_recovery_error(error)
                self._synchronize_statement(statement_start, terminator)
        return statements

    def _record_recovery_error(self, error: ParseError) -> None:
        if len(self._recovery_diagnostics) >= self._recovery_limit:
            self._recovery_dropped += 1
            return
        if getattr(error, "code", None) is None:
            error.code = "RPR-E0013"
        if getattr(error, "stage", None) is None:
            error.stage = "parse"
        self._recovery_diagnostics.append(error)

    def _synchronize_statement(self, statement_start: int, terminator: str) -> None:
        """Skip one malformed statement without crossing its enclosing block.

        Delimiter state is reconstructed from the already-consumed part of the
        statement. This matters when the error is raised after an opening
        parenthesis, bracket, or brace has already been consumed.
        """
        opening_to_closing = {"(": ")", "[": "]", "{": "}"}
        closing_to_opening = {value: key for key, value in opening_to_closing.items()}
        stack: list[str] = []

        for token in self.tokens[statement_start:self.current]:
            kind = token.kind
            if kind in opening_to_closing:
                stack.append(kind)
            elif kind in closing_to_opening and stack and stack[-1] == closing_to_opening[kind]:
                stack.pop()

        start = self.current
        while not self._check("EOF"):
            kind = self._peek().kind
            if not stack:
                if kind == terminator:
                    return
                if kind in {"NEWLINE", ";"}:
                    while self._match("NEWLINE", ";"):
                        pass
                    return
                if kind in closing_to_opening:
                    # Leave the current block's closing brace for its owner.
                    if kind == "}" and terminator == "}":
                        return
                    self._advance()
                    return

            token = self._advance()
            kind = token.kind
            if kind in opening_to_closing:
                stack.append(kind)
            elif kind in closing_to_opening and stack and stack[-1] == closing_to_opening[kind]:
                stack.pop()

        # A malformed statement must never trap the recovery loop in place.
        if self.current == start and not self._check(terminator) and not self._check("EOF"):
            self._advance()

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

    def _mood_modifier_at(self, index: int) -> tuple[str, int] | None:
        if index >= len(self.tokens) or self.tokens[index].kind != "IDENT":
            return None

        word = self.tokens[index].value
        if is_mood_modifier(word):
            return word, index + 1

        if (
            index + 2 < len(self.tokens)
            and self.tokens[index + 1].kind == "-"
            and self.tokens[index + 2].kind == "IDENT"
        ):
            hyphenated = word + "-" + self.tokens[index + 2].value
            if is_mood_modifier(hyphenated):
                return hyphenated, index + 3
        return None

    def _mood_modifier_declaration_start(self) -> bool:
        index = self.current
        found_modifier = False
        while True:
            modifier = self._mood_modifier_at(index)
            if modifier is None:
                break
            found_modifier = True
            _word, index = modifier
        return (
            found_modifier
            and index < len(self.tokens)
            and self.tokens[index].kind in {"CRAFT", "SCENARIO"}
        )

    def _statement(self) -> Node:
        if self._match("MORPH"):
            return self._morph_declaration(self._previous())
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
                alias = self._consume("IDENT", "expected an import alias after 'as'").value
            return Node("import", token, value=(specifier.value, alias))

        if self._match("EXPORT"):
            token = self._previous()

            if (
                self._check("MAKE") or self._check("VARY") or self._check("CRAFT")
                or self._mood_modifier_declaration_start()
            ):
                declaration = self._statement()
                if declaration.kind not in {"declare", "function"}:
                    raise self._error(token, "inline export must declare a name or craft")
                return Node("export", token, children=[declaration])
            name = self._consume("IDENT", "expected a name after 'export'")
            return Node("export", token, value=name.value)

        if self._match("MAKE", "VARY"):
            declaration = self._previous()
            name = self._consume("IDENT", "expected a name after declaration")
            declared_type = self._type_expression() if self._match(":") else None
            self._consume(":=", "expected ':=' after the name or type annotation")
            value = self._expression()
            return Node(
                "declare",
                declaration,
                value=(name.value, declaration.kind == "VARY", declared_type),
                children=[value],
            )
        if self._match("REG"):
            declaration = self._previous()
            name = self._consume("IDENT", "expected a register name after 'reg'")
            self._consume(":=", "expected ':=' after the register name")
            return Node("register", declaration, value=name.value, children=[self._expression()])
        if self._match("CHANGE"):
            token = self._previous()
            name = self._consume("IDENT", "expected a mutable name after 'change'")
            self._consume(":=", "expected ':=' after the name")
            return Node("change", token, value=name.value, children=[self._expression()])

        if self._match("EMIT"):
            token = self._previous()
            return Node("emit", token, children=[self._expression()])
        if self._match("YIELD"):
            token = self._previous()
            if self._check("NEWLINE") or self._check(";") or self._check("}") or self._check("EOF"):
                return Node("yield", token)
            return Node("yield", token, children=[self._expression()])
        if self._match("THROW"):
            token = self._previous()
            if self._check("NEWLINE") or self._check(";") or self._check("}") or self._check("EOF"):
                raise self._error(token, "expected a value after 'throw'")
            return Node("throw", token, children=[self._expression()])
        if self._match("CRAFT", "SCENARIO"):
            return self._function_declaration(self._previous())
        if self._match("BREAK"):
            token = self._previous()
            if self.loop_depth == 0:
                raise self._error(token, "'break' can only be used inside a loop")
            return Node("break", token)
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
        if self._match("MATCH"):
            return self._match_statement(self._previous())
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
            guard = self._expression() if self._match("IF", "WHEN") else None
            body = self._block()
            cases.append(Node("match_case", case_token, value=pattern,
                              children=[guard, body] if guard is not None else [body]))
            self._skip_newlines()
        self._consume("}", "expected '}' after match cases")
        if not cases:
            raise self._error(token, "match needs at least one case")
        return Node("match", token, children=[subject, *cases])

    def _pattern(self) -> Any:
        if self._pattern_depth >= MAX_PATTERN_DEPTH:
            raise self._error(
                self._peek(), f"pattern nesting limit ({MAX_PATTERN_DEPTH}) exceeded"
            )
        self._pattern_depth += 1
        try:
            pattern = self._pattern_inner()
            names = self._pattern_names(pattern)
            if len(names) != len(set(names)):
                raise self._error(self._previous(), "pattern binding names must be unique")
            return pattern
        finally:
            self._pattern_depth -= 1

    def _pattern_names(self, pattern: Any) -> list[str]:
        if not isinstance(pattern, tuple) or not pattern:
            return []
        if pattern[0] == "bind":
            return [pattern[1]]
        if pattern[0] in {"list", "variant"}:
            values = pattern[1] if pattern[0] == "list" else pattern[2]
            return [name for item in values for name in self._pattern_names(item)]
        if pattern[0] == "map":
            return [name for _key, item in pattern[1] for name in self._pattern_names(item)]
        return []

    def _pattern_inner(self) -> Any:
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
            if name == "None":
                return ("variant", "None", ())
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
                        if self._check(")"):
                            break
                self._consume(")", "expected ')' after variant pattern")
                return ("variant", name, tuple(items))
            return ("bind", name)
        if self._match("["):
            items = []
            self._skip_newlines()
            if not self._check("]"):
                while True:
                    items.append(self._pattern())
                    self._skip_newlines()
                    if not self._match(","):
                        break
                    self._skip_newlines()
                    if self._check("]"):
                        break
            self._consume("]", "expected ']' after list pattern")
            return ("list", tuple(items))
        if self._match("{"):
            items = []
            self._skip_newlines()
            if not self._check("}"):
                while True:
                    key_token = self._advance()
                    if key_token.kind not in {"IDENT", "STRING"}:
                        raise self._error(key_token, "map pattern keys must be names or text literals")
                    self._consume(":", "expected ':' after map pattern key")
                    items.append((key_token.value, self._pattern()))
                    self._skip_newlines()
                    if not self._match(","):
                        break
                    self._skip_newlines()
                    if self._check("}"):
                        break
            self._consume("}", "expected '}' after map pattern")
            return ("map", tuple(items))
        raise self._error(self._peek(), "expected a literal, binding, list, map or variant pattern")

    def _function_declaration(
        self, token: Token, mood_modifiers: list[str] | None = None
    ) -> Node:
        selected_modifiers = tuple(mood_modifiers or ())
        try:
            mood_profile = build_mood_profile(selected_modifiers)
        except ValueError as error:
            raise self._error(token, f"invalid mood modifiers: {error}") from error

        name = self._consume("IDENT", "expected a function name after 'craft'")

        type_parameters: list[str] = []
        trait_bounds: dict[str, tuple[str, ...]] = {}
        if self._match("<"):
            while True:
                parameter = self._consume("IDENT", "expected a generic type parameter")
                if parameter.value in type_parameters:
                    raise self._error(parameter, f"duplicate generic type parameter '{parameter.value}'")
                type_parameters.append(parameter.value)
                bounds: list[str] = []
                if self._match(":"):
                    bounds.append(self._consume("IDENT", "expected a trait bound").value)
                    while self._match("+"):
                        bounds.append(self._consume("IDENT", "expected a trait bound after '+'").value)
                trait_bounds[parameter.value] = tuple(bounds)
                if not self._match(","):
                    break
                if self._check(">"):
                    break
            self._consume(">", "expected '>' after generic type parameters")

        self._consume("(", "expected '(' after function name")

        params: list[str] = []
        parameter_types: list[str | None] = []
        self._skip_newlines()

        if not self._check(")"):
            while True:
                parameter = self._consume("IDENT", "expected a parameter name")
                if parameter.value in params:
                    raise self._error(parameter, f"duplicate parameter '{parameter.value}'")
                params.append(parameter.value)
                parameter_types.append(self._type_expression() if self._match(":") else None)
                self._skip_newlines()

                if not self._match(","):
                    break

                self._skip_newlines()
                if self._check(")"):
                    break

        self._consume(")", "expected ')' after parameters")

        return_type = self._type_expression() if self._match("::", "->") else None
        effects: tuple[str, ...] | None = None
        if self._check("IDENT") and self._peek().value == "effects":
            self._advance()
            self._consume("(", "expected '(' after effects")
            declared_effects: list[str] = []
            self._skip_newlines()
            if not self._check(")"):
                while True:
                    effect = self._consume("IDENT", "expected an effect name")
                    if effect.value in declared_effects:
                        raise self._error(effect, f"duplicate effect '{effect.value}'")
                    declared_effects.append(effect.value)
                    self._skip_newlines()
                    if not self._match(","):
                        break
                    self._skip_newlines()
                    if self._check(")"):
                        break
            self._consume(")", "expected ')' after effects")
            effects = tuple(declared_effects)

        body = self._block()
        metadata = {
            "type_parameters": tuple(type_parameters),
            "trait_bounds": trait_bounds,
            "parameter_types": tuple(parameter_types),
            "return_type": return_type,
            "effects": effects,
        }
        return Node("function", token, value=(name.value, params), children=[body], metadata=metadata)

    def _type_expression(self) -> str:
        """Parse a bounded type expression, including generic and reference types."""
        if self._type_depth >= MAX_TYPE_DEPTH:
            raise self._error(self._peek(), f"type nesting exceeds maximum depth ({MAX_TYPE_DEPTH})")
        self._type_depth += 1
        try:
            return self._type_expression_inner()
        finally:
            self._type_depth -= 1

    def _type_expression_inner(self) -> str:
        """Parse one type-expression level; recursion goes through the bounded wrapper."""
        borrowed = self._match("&")
        mutable_borrow = False
        if borrowed and self._check("IDENT") and self._peek().value == "mut":
            self._advance()
            mutable_borrow = True
        name = self._consume("IDENT", "expected a type name")
        type_name = name.value
        if self._match("<"):
            arguments: list[str] = []
            self._skip_newlines()
            if self._check(">"):
                raise self._error(self._peek(), "generic type arguments cannot be empty")
            while True:
                arguments.append(self._type_expression())
                self._skip_newlines()
                if not self._match(","):
                    break
                self._skip_newlines()
                if self._check(">"):
                    break
            self._consume(">", "expected '>' after generic type arguments")
            type_name = f"{type_name}<{', '.join(arguments)}>"
        if borrowed:
            prefix = "mut " if mutable_borrow else ""
            return f"&{prefix}{type_name}"
        return type_name

    def _morph_error(self, token: Token, code: str, message: str) -> ParseError:
        error = self._error(token, message)
        error.code = code
        error.stage = "parse"
        return error

    def _morph_declaration(self, token: Token) -> Node:
        """Parse a module-level concept with explicitly declared grammatical roles."""
        if self._block_depth:
            raise self._error(token, "'morph' declarations are only allowed at module scope")
        name = self._consume("IDENT", "expected a concept name after 'morph'")
        opening = self._consume("{", "expected '{' after morph concept name")
        roles: list[Node] = []
        seen: set[str] = set()
        self._skip_newlines()
        while not self._check("}") and not self._check("EOF"):
            role_token = self._consume("IDENT", "expected a grammatical role name")
            role_name = role_token.value
            if role_name not in MORPH_ROLES:
                supported = ", ".join(sorted(MORPH_ROLES))
                raise self._morph_error(role_token, "RPR-M001", f"unknown morph role '{role_name}'; supported roles: {supported}")
            if role_name in seen:
                raise self._morph_error(role_token, "RPR-M002", f"duplicate morph role '{role_name}'")
            seen.add(role_name)
            if self._match(":="):
                value = self._expression()
                roles.append(Node("morph_role", role_token, value=role_name, children=[value], metadata={
                    "role_kind": "value", "parameters": (), "parameter_types": (),
                    "return_type": None, "effects": None,
                }))
            else:
                self._consume("(", f"expected ':=' or '(' after morph role '{role_name}'")
                parameters: list[str] = []
                parameter_types: list[str | None] = []
                self._skip_newlines()
                if not self._check(")"):
                    while True:
                        parameter = self._consume("IDENT", "expected a morph role parameter")
                        if parameter.value in parameters:
                            raise self._error(parameter, f"duplicate parameter '{parameter.value}' in morph role '{role_name}'")
                        parameters.append(parameter.value)
                        parameter_types.append(self._type_expression() if self._match(":") else None)
                        self._skip_newlines()
                        if not self._match(","):
                            break
                        self._skip_newlines()
                self._consume(")", "expected ')' after morph role parameters")
                return_type = self._type_expression() if self._match("->", "::") else None
                effects: tuple[str, ...] | None = None
                if self._check("IDENT") and self._peek().value == "effects":
                    self._advance()
                    self._consume("(", "expected '(' after effects")
                    declared_effects: list[str] = []
                    self._skip_newlines()
                    if not self._check(")"):
                        while True:
                            effect = self._consume("IDENT", "expected an effect name")
                            if effect.value in declared_effects:
                                raise self._error(effect, f"duplicate effect '{effect.value}'")
                            declared_effects.append(effect.value)
                            self._skip_newlines()
                            if not self._match(","):
                                break
                            self._skip_newlines()
                    self._consume(")", "expected ')' after effects")
                    effects = tuple(declared_effects)
                body = self._block()
                roles.append(Node("morph_role", role_token, value=role_name, children=[body], metadata={
                    "role_kind": "function", "parameters": tuple(parameters),
                    "parameter_types": tuple(parameter_types), "return_type": return_type,
                    "effects": effects,
                }))
            self._skip_newlines()
            self._match(";")
            self._skip_newlines()
        closing = self._consume("}", "expected '}' after morph concept")
        if not roles:
            raise self._morph_error(closing, "RPR-M001", "a morph concept must declare at least one role")
        return Node("morph", token, value=name.value, children=roles,
                    metadata={"role_names": tuple(sorted(seen))}, start_token=token, end_token=closing)
    def _when(self, token: Token) -> Node:
        condition = self._expression()
        then_branch = self._block()

        newline_position = self.current
        self._skip_newlines()
        else_branch = None

        if self._match("OTHERWISE"):
            else_branch = self._block()
        else:
            self.current = newline_position

        branches = [condition, then_branch]
        if else_branch is not None:
            branches.append(else_branch)

        return Node("when", token, children=branches)

    def _each(self, token: Token) -> Node:
        name = self._consume("IDENT", "expected an iteration variable after 'each'")
        self._consume("IN", "expected 'in' after iteration variable")

        iterable = self._expression()
        self.loop_depth += 1
        try:
            body = self._block()
        finally:
            self.loop_depth -= 1
        return Node("each", token, value=name.value, children=[iterable, body])

    def _attempt(self, token: Token) -> Node:
        body = self._block()
        handlers: list[tuple[str | None, str, Node]] = []
        boundary = self.current
        catch_all_seen = False

        while True:
            self._skip_newlines()
            if not self._match("RECOVER"):
                self.current = boundary
                break

            recover_token = self._previous()
            if catch_all_seen:
                raise self._error(
                    recover_token, "a catch-all recover clause must be last"
                )

            selector = self._consume(
                "IDENT", "expected a failure kind or error binding after 'recover'"
            )
            kind: str | None = None
            if self._match("AS"):
                kind = selector.value.casefold()
                recover_name = self._consume(
                    "IDENT", "expected an error binding after 'as'"
                )
            elif self._check("IDENT"):
                kind = selector.value.casefold()
                recover_name = self._advance()
            else:
                recover_name = selector
                catch_all_seen = True

            if kind is not None and kind not in FAILURE_KINDS:
                raise self._error(
                    selector, f"unknown recover failure kind '{selector.value}'"
                )

            recover_block = self._block()
            handlers.append((kind, recover_name.value, recover_block))
            boundary = self.current

        self._skip_newlines()
        final_block: Node | None = None
        if self._match("FINALLY"):
            final_block = self._block()
        else:
            self.current = boundary

        if not handlers and final_block is None:
            raise self._error(
                self._peek(), "an attempt block needs a 'recover' or 'finally' clause"
            )

        children = [body, *(block for _kind, _name, block in handlers)]
        if final_block is not None:
            children.append(final_block)
        return Node(
            "attempt",
            token,
            value=(tuple((kind, name) for kind, name, _block in handlers), final_block is not None),
            children=children,
        )

    def _block(self) -> Node:
        """Parse a nested block while tracking declaration scope depth."""
        self._block_depth += 1
        try:
            return self._block_inner()
        finally:
            self._block_depth -= 1

    def _block_inner(self) -> Node:
        opening = self._consume("{", "expected '{' to start a block")
        statements = self._parse_statements("}")
        closing = self._consume("}", "expected '}' after block")
        return Node(
            "block", closing, children=statements,
            end_token=closing, start_token=opening,
        )

    def _expression(self, minimum: int = 1) -> Node:
        if self._expression_depth >= MAX_EXPRESSION_DEPTH:
            raise self._error(
                self._peek(), f"expression nesting limit ({MAX_EXPRESSION_DEPTH}) exceeded"
            )
        self._expression_depth += 1
        try:
            return self._expression_inner(minimum)
        finally:
            self._expression_depth -= 1

    def _expression_inner(self, minimum: int = 1) -> Node:
        left = self._prefix()

        while True:
            # Newlines may separate flow stages, but remain statement
            # boundaries when they are not followed by a pipe operator.
            if self._check("NEWLINE"):
                newline_position = self.current
                self._skip_newlines()
                if not self._check("::"):
                    self.current = newline_position
                    break
            if self._match("("):
                left = self._call(left, self._previous())
                continue

            if self._match("["):
                token = self._previous()
                index = self._expression()
                closing = self._consume("]", "expected ']' after index")
                left = Node(
                    "index", token, children=[left, index],
                    _span_override=SourceSpan.cover(left.span, token.span, closing.span),
                )
                continue

            if self._match("."):
                token = self._previous()
                member = self._consume("IDENT", "expected a member name after '.'")
                left = Node(
                    "member", token, value=member.value, children=[left],
                    span=SourceSpan.cover(left.span, token.span, member.span),
                    start_token=left.start_token or left.token,
                    end_token=member,
                )
                continue

            if self._match("?."):
                token = self._previous()
                if self._match("["):
                    index_open = self._previous()
                    index = self._expression()
                    closing = self._consume("]", "expected ']' after optional index")
                    left = Node(
                        "safe_index", token, children=[left, index],
                        span=SourceSpan.cover(left.span, token.span, index_open.span, index.span, closing.span),
                        start_token=left.start_token or left.token,
                        end_token=closing,
                    )
                else:
                    member = self._consume("IDENT", "expected a member name after '?.'")
                    left = Node(
                        "safe_member", token, value=member.value, children=[left],
                        span=SourceSpan.cover(left.span, token.span, member.span),
                        start_token=left.start_token or left.token,
                        end_token=member,
                    )
                continue

            if self._check("RESERVED_OPERATOR"):
                token = self._peek()
                raise self._error(
                    token,
                    f"reserved operator '{token.value}' has no executable semantics",
                )
            if self._check("META_TAG") or self._check("DOMAIN_TAG"):
                token = self._peek()
                raise self._error(
                    token,
                    f"directive tag '{token.value}' has no registered grammar context",
                )

            if self._check("CATALOG_OPERATOR"):
                raise self._error(
                    self._peek(),
                    "catalogue operator is reserved; executable semantics are not registered",
                )

            operator = self._peek().kind
            if operator in {"??", "..<", "..="} and self.grammar_id != "reaper-expressive-v2":
                raise self._error(
                    self._peek(),
                    f"operator '{operator}' requires the reaper-expressive-v2 syntax profile",
                )
            if (
                self.grammar_id == "reaper-expressive-v2"
                and operator in {"..", "..<", "..="}
                and left.kind == "binary"
                and left.value in {"..", "..<", "..="}
            ):
                raise self._error(
                    self._peek(),
                    "range operators cannot be chained; bind the intermediate range",
                )
            precedence_table = (
                _EXPRESSIVE_V2_PRECEDENCE
                if self.grammar_id == "reaper-expressive-v2"
                else _PRECEDENCE
            )
            precedence = precedence_table.get(operator, 0)

            if precedence < minimum:
                break

            if operator in {"..", "..=", "..<"} and (
                left.kind == "binary" and left.value in {"..", "..=", "..<"}
            ):
                raise self._error(
                    self._peek(),
                    "range operators are non-associative; use parentheses",
                )
            token = self._advance()
            self._skip_newlines()
            next_minimum = precedence if operator in {"**", "??", "=+", "=$="} else precedence + 1
            right = self._expression(next_minimum)
            left = Node(
                "binary", token, value=operator, children=[left, right],
                end_token=right.end_token or right.token,
            )
        left.end_token = self._previous()
        return left

    def _call(self, callee: Node, token: Token) -> Node:
        arguments: list[Node] = []
        self._skip_newlines()

        if not self._check(")"):
            while True:
                arguments.append(self._expression())
                self._skip_newlines()
                if not self._match(",", ";"):
                    break

                self._skip_newlines()
                if self._check(")"):
                    break
        closing = self._consume(")", "expected ')' after arguments")
        return Node(
            "call", token, children=[callee, *arguments],
            _span_override=SourceSpan.cover(callee.span, token.span, closing.span),
        )

    def _prefix(self) -> Node:
        if self._check("RESERVED_OPERATOR"):
            token = self._peek()
            raise self._error(
                token,
                f"reserved operator '{token.value}' has no executable semantics",
            )
        if self._check("META_TAG") or self._check("DOMAIN_TAG"):
            token = self._peek()
            raise self._error(
                token,
                f"directive tag '{token.value}' has no registered grammar context",
            )
        if self._check("CATALOG_OPERATOR"):
            raise self._error(
                self._peek(),
                "catalogue operator is reserved; executable semantics are not registered",
            )

        if self._match("NUMBER"):
            token = self._previous()
            value = float(token.value) if "." in token.value else int(token.value)
            return Node("literal", token, value=value)

        if self._match("STRING"):
            token = self._previous()
            return Node("literal", token, value=token.value)

        if self._match("TRUE", "FALSE", "NOT", "-", "("):
            token = self._previous()

            if token.kind == "(":
                expression = self._expression()
                closing = self._consume(")", "expected ')' after expression")
                expression.span = SourceSpan.cover(token.span, expression.span, closing.span)
                return expression

            if token.kind in {"TRUE", "FALSE"}:
                return Node("literal", token, value=token.kind == "TRUE")

            unary_minimum = 11 if self.grammar_id == "reaper-expressive-v2" else 9
            return Node(
                "unary", token, value=token.kind, children=[self._expression(unary_minimum)]
            )

        if self._match("NOTHING"):
            token = self._previous()
            return Node("literal", token, value=None)

        if self._match("IDENT"):
            token = self._previous()
            return Node("name", token, value=token.value)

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
                    if self._check("]"):
                        break
            closing = self._consume("]", "expected ']' after list")
            return Node(
                "list",
                token,
                children=items,
                _span_override=SourceSpan.cover(token.span, *(item.span for item in items), closing.span),
                end_token=closing,
                start_token=token,
            )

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
                    if self._check("}"):
                        break
            closing = self._consume("}", "expected '}' after dictionary")
            return Node(
                "map",
                token,
                children=entries,
                _span_override=SourceSpan.cover(token.span, *(item.span for item in entries), closing.span),
                end_token=closing,
                start_token=token,
            )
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
    buffer = SourceBuffer.from_text(source, filename)
    return Parser(
        tokenize(source, filename, syntax=syntax),
        filename,
        source_buffer=buffer,
    ).parse()


def parse_recovering(
    source: str,
    filename: str = "<memory>",
    syntax: str | None = None,
    *,
    max_diagnostics: int = 64,
) -> ParseReport:
    """Return a partial AST and bounded syntax diagnostics for editor workflows.

    The strict :func:`parse` API remains unchanged and still raises on the first
    syntax error. This entry point is intended for IDEs, formatters and source
    inspection tools that benefit from retaining later valid statements.
    """
    buffer = SourceBuffer.from_text(source, filename)
    parser = Parser(
        tokenize(source, filename, syntax=syntax),
        filename,
        source_buffer=buffer,
    )
    return parser.parse_recovering(max_diagnostics=max_diagnostics)
