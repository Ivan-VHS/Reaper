"""Recursive-descent parser for the OPL v1 grammar."""
from __future__ import annotations

from .diagnostics import OplDiagnostic, SourceSpan
from .lexer import MAX_INTEGER_MAGNITUDE, Token, tokenize
from .syntax import (
    ArrayExpr,
    BinaryExpr,
    ConfigValueExpr,
    Expr,
    FieldExpr,
    InspectStmt,
    LiteralExpr,
    PolicyDecl,
    Program,
    ReportStmt,
    RequireStmt,
    UnaryExpr,
    WorkspaceDecl,
)

MAX_STATEMENTS = 1024
MAX_EXPRESSION_DEPTH = 128
_BINARY_PRECEDENCE = {
    "OR": 1,
    "AND": 2,
    "EQ": 3,
    "NE": 3,
    "LT": 3,
    "LE": 3,
    "GT": 3,
    "GE": 3,
    "IN": 3,
}
_ARTIFACT_KINDS = {"INF", "UDRV", "PE", "DRIVER", "DLL", "CONFIG"}


class Parser:
    def __init__(self, source: str) -> None:
        self.tokens = tokenize(source)
        self.position = 0
        self.nesting = 0

    @property
    def current(self) -> Token:
        return self.tokens[self.position]

    def _advance(self) -> Token:
        token = self.current
        if token.kind != "EOF":
            self.position += 1
        return token

    def _accept(self, kind: str) -> Token | None:
        if self.current.kind == kind:
            return self._advance()
        return None

    def _expect(self, kind: str, message: str | None = None) -> Token:
        if self.current.kind != kind:
            detail = message or f"expected {kind.lower()}, found {self.current.kind.lower()}"
            raise OplDiagnostic("OPL-E101", detail, self.current.span)
        return self._advance()

    def _name(self, label: str) -> Token:
        return self._expect("IDENT", f"expected {label} identifier")

    def parse(self) -> Program:
        start = self._expect("OPLAGUE", "program must begin with 'oplague'")
        version = self._expect("INTEGER", "expected OPL language version")
        self._expect("SEMICOLON")
        if version.value != 1:
            raise OplDiagnostic("OPL-E102", f"unsupported OPL version {version.value}; expected 1", version.span)

        workspace = None
        policy = None
        statements = []
        report_seen = False
        while self.current.kind != "EOF":
            if self.current.kind == "WORKSPACE":
                if workspace is not None:
                    raise OplDiagnostic("OPL-E103", "duplicate workspace declaration", self.current.span)
                workspace = self._workspace()
            elif self.current.kind == "POLICY":
                if policy is not None:
                    raise OplDiagnostic("OPL-E104", "duplicate policy declaration", self.current.span)
                policy = self._policy()
            elif self.current.kind == "INSPECT":
                statements.append(self._inspect())
            elif self.current.kind == "REQUIRE":
                statements.append(self._require())
            elif self.current.kind == "REPORT":
                if report_seen:
                    raise OplDiagnostic("OPL-E105", "duplicate report declaration", self.current.span)
                statements.append(self._report())
                report_seen = True
            else:
                raise OplDiagnostic("OPL-E106", f"unexpected declaration {self.current.lexeme!r}", self.current.span)
            if len(statements) > MAX_STATEMENTS:
                raise OplDiagnostic("OPL-E107", f"program exceeds {MAX_STATEMENTS} statements", self.current.span)

        end = self.current.span
        span = SourceSpan(start.span.offset, end.offset - start.span.offset, start.span.line, start.span.column)
        return Program(1, workspace, policy, tuple(statements), span)

    def _workspace(self) -> WorkspaceDecl:
        start = self._advance()
        name = self._expect("STRING", "workspace requires a quoted name")
        self._expect("LBRACE")
        values: dict[str, object] = {"root": ".", "max_files": 128, "max_file_bytes": 512 * 1024 * 1024}
        seen: set[str] = set()
        keys = {"ROOT": "root", "MAX_FILES": "max_files", "MAX_FILE_BYTES": "max_file_bytes"}
        while self.current.kind != "RBRACE":
            token = self.current
            key = keys.get(token.kind)
            if key is None:
                raise OplDiagnostic("OPL-E108", "unknown workspace setting", token.span)
            self._advance()
            if key in seen:
                raise OplDiagnostic("OPL-E109", f"duplicate workspace key {key}", token.span)
            seen.add(key)
            if key == "root":
                value = self._expect("STRING", "workspace root must be a quoted relative path").value
            else:
                value = self._expect("INTEGER", f"{key} must be an integer").value
            self._expect("SEMICOLON")
            values[key] = value
        self._advance()
        if not isinstance(values["root"], str) or not values["root"]:
            raise OplDiagnostic("OPL-E110", "workspace root must not be empty", name.span)
        if not 1 <= int(values["max_files"]) <= 128:
            raise OplDiagnostic("OPL-E111", "max_files must be between 1 and 128", name.span)
        if not 1 <= int(values["max_file_bytes"]) <= 512 * 1024 * 1024:
            raise OplDiagnostic("OPL-E112", "max_file_bytes must be between 1 and 536870912", name.span)
        end = self.tokens[self.position - 1].span
        span = SourceSpan(start.span.offset, end.offset + end.length - start.span.offset, start.span.line, start.span.column)
        return WorkspaceDecl(str(name.value), str(values["root"]), int(values["max_files"]), int(values["max_file_bytes"]), span)

    def _policy(self) -> PolicyDecl:
        start = self._advance()
        name = self._expect("STRING", "policy requires a quoted name")
        self._expect("LBRACE")
        mode = "read_only"
        architectures: tuple[str, ...] = ()
        require_signature = False
        seen: set[str] = set()
        keys = {
            "MODE": "mode",
            "ALLOWED_ARCHITECTURES": "allowed_architectures",
            "REQUIRE_SIGNATURE": "require_signature",
        }
        while self.current.kind != "RBRACE":
            token = self.current
            key = keys.get(token.kind)
            if key is None:
                raise OplDiagnostic("OPL-E113", "unknown policy setting", token.span)
            self._advance()
            if key in seen:
                raise OplDiagnostic("OPL-E114", f"duplicate policy key {key}", token.span)
            seen.add(key)
            if key == "mode":
                value = self._expect("READ_ONLY", "OPL v1 supports only mode read_only").value
                mode = str(value)
            elif key == "require_signature":
                value_token = self.current
                if value_token.kind not in {"TRUE", "FALSE"}:
                    raise OplDiagnostic("OPL-E115", "require_signature must be boolean", value_token.span)
                self._advance()
                require_signature = value_token.kind == "TRUE"
            else:
                self._expect("LBRACKET", "allowed_architectures must be a string array")
                items = []
                if self.current.kind != "RBRACKET":
                    while True:
                        item = self._expect("STRING", "architecture entries must be strings")
                        if not item.value or len(item.value) > 64:
                            raise OplDiagnostic("OPL-E116", "architecture names must contain 1..64 characters", item.span)
                        items.append(str(item.value))
                        if self._accept("COMMA") is None:
                            break
                self._expect("RBRACKET")
                if len(set(value.casefold() for value in items)) != len(items):
                    raise OplDiagnostic("OPL-E117", "allowed_architectures contains duplicates", token.span)
                architectures = tuple(items)
            self._expect("SEMICOLON")
        self._advance()
        end = self.tokens[self.position - 1].span
        span = SourceSpan(start.span.offset, end.offset + end.length - start.span.offset, start.span.line, start.span.column)
        return PolicyDecl(str(name.value), mode, architectures, require_signature, span)

    def _inspect(self) -> InspectStmt:
        start = self._advance()
        kind_token = self.current
        if kind_token.kind not in _ARTIFACT_KINDS:
            raise OplDiagnostic("OPL-E118", "inspect requires inf, udrv, pe, driver, dll or config", kind_token.span)
        kind = str(self._advance().value)
        path = self._expect("STRING", "inspect requires a quoted relative artifact path")
        self._expect("AS")
        alias = self._name("artifact alias")
        end = self._expect("SEMICOLON")
        span = SourceSpan(start.span.offset, end.span.offset + end.span.length - start.span.offset, start.span.line, start.span.column)
        return InspectStmt(kind, str(path.value), str(alias.value), span)

    def _require(self) -> RequireStmt:
        start = self._advance()
        expression = self._expression()
        message = None
        if self.current.kind == "STRING":
            message = str(self._advance().value)
        end = self._expect("SEMICOLON")
        span = SourceSpan(start.span.offset, end.span.offset + end.span.length - start.span.offset, start.span.line, start.span.column)
        return RequireStmt(expression, message, span)

    def _report(self) -> ReportStmt:
        start = self._advance()
        token = self._expect("JSON", "OPL v1 supports report json only")
        end = self._expect("SEMICOLON")
        span = SourceSpan(start.span.offset, end.span.offset + end.span.length - start.span.offset, start.span.line, start.span.column)
        return ReportStmt(str(token.value), span)

    def _enter_nesting(self, token: Token) -> None:
        self.nesting += 1
        if self.nesting > MAX_EXPRESSION_DEPTH:
            self.nesting -= 1
            raise OplDiagnostic("OPL-E119", f"expression nesting exceeds {MAX_EXPRESSION_DEPTH}", token.span)

    def _expression(self, minimum: int = 1) -> Expr:
        left = self._prefix()
        while self.current.kind in _BINARY_PRECEDENCE and _BINARY_PRECEDENCE[self.current.kind] >= minimum:
            operator_token = self._advance()
            precedence = _BINARY_PRECEDENCE[operator_token.kind]
            right = self._expression(precedence + 1)
            span = SourceSpan(left.span.offset, right.span.offset + right.span.length - left.span.offset, left.span.line, left.span.column)
            left = BinaryExpr(left, str(operator_token.value), right, span)
        return left

    def _prefix(self) -> Expr:
        token = self.current
        if token.kind == "NOT":
            self._advance()
            self._enter_nesting(token)
            try:
                operand = self._expression(3)
            finally:
                self.nesting -= 1
            span = SourceSpan(token.span.offset, operand.span.offset + operand.span.length - token.span.offset, token.span.line, token.span.column)
            return UnaryExpr("not", operand, span)
        if token.kind == "LPAREN":
            self._advance()
            self._enter_nesting(token)
            try:
                expression = self._expression()
                self._expect("RPAREN")
            finally:
                self.nesting -= 1
            return expression
        if token.kind == "LBRACKET":
            self._advance()
            self._enter_nesting(token)
            try:
                items = []
                if self.current.kind != "RBRACKET":
                    while True:
                        items.append(self._expression())
                        if self._accept("COMMA") is None:
                            break
                end = self._expect("RBRACKET")
            finally:
                self.nesting -= 1
            span = SourceSpan(token.span.offset, end.span.offset + end.span.length - token.span.offset, token.span.line, token.span.column)
            return ArrayExpr(tuple(items), span)
        if token.kind == "STRING":
            self._advance()
            return LiteralExpr(token.value, token.span)
        if token.kind == "MINUS":
            minus = self._advance()
            value = self._expect("INTEGER", "minus must precede an integer literal")
            if value.value > MAX_INTEGER_MAGNITUDE:
                raise OplDiagnostic("OPL-E122", "negative integer literal exceeds signed 64-bit range", value.span)
            span = SourceSpan(minus.span.offset, value.span.offset + value.span.length - minus.span.offset, minus.span.line, minus.span.column)
            return LiteralExpr(-int(value.value), span)
        if token.kind == "INTEGER":
            self._advance()
            if token.value >= MAX_INTEGER_MAGNITUDE:
                raise OplDiagnostic("OPL-E122", "positive integer literal exceeds signed 64-bit range", token.span)
            return LiteralExpr(token.value, token.span)
        if token.kind in {"TRUE", "FALSE"}:
            self._advance()
            return LiteralExpr(token.kind == "TRUE", token.span)
        if token.kind == "IDENT":
            alias = self._advance()
            self._expect("DOT", "artifact field access must use alias.field")
            field = self._name("artifact field or typed config accessor")
            if self._accept("LPAREN") is not None:
                accessor = str(field.value)
                if accessor not in {"string", "integer", "boolean"}:
                    raise OplDiagnostic("OPL-E121", "config accessor must be string, integer or boolean", field.span)
                key = self._expect("STRING", "typed config accessor requires a quoted key path")
                end = self._expect("RPAREN", "typed config accessor requires a closing parenthesis")
                span = SourceSpan(alias.span.offset, end.span.offset + end.span.length - alias.span.offset, alias.span.line, alias.span.column)
                return ConfigValueExpr(str(alias.value), accessor, str(key.value), span)
            span = SourceSpan(alias.span.offset, field.span.offset + field.span.length - alias.span.offset, alias.span.line, alias.span.column)
            return FieldExpr(str(alias.value), str(field.value), span)
        raise OplDiagnostic("OPL-E120", "expected a literal, field reference, array or parenthesized expression", token.span)


def parse(source: str) -> Program:
    """Parse one OPL v1 source unit."""
    return Parser(source).parse()
