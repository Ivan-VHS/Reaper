"""Canonical stack IR lowering for the Reaper AST."""
from __future__ import annotations

import json
import math
from dataclasses import dataclass, field
from typing import Any

from .lexer import Span
from .fixed_width import is_fixed_integer_type
from .parser import Node
from .source import SourceSpan, span_to_data
from .mood import build_mood_profile


@dataclass(frozen=True, slots=True)
class IRInstruction:
    op: str
    argument: Any
    token: Any
    span: SourceSpan | None = field(default=None)
    origin_span: SourceSpan | None = field(default=None)
    expanded_from: tuple[SourceSpan, ...] = field(default=())
    syntax_mode: str = "classic"
    locale: str = "en"


@dataclass(frozen=True, slots=True)
class SourceMapEntry:
    """Stable source location for one instruction in a module or nested function."""

    scope: str
    instruction_index: int
    operation: str
    line: int
    column: int


@dataclass(frozen=True, slots=True)
class IRFunction:
    name: str
    parameters: tuple[str, ...]
    code: tuple[IRInstruction, ...]
    span: SourceSpan | None = field(default=None)
    mood_modifiers: tuple[str, ...] = ()


@dataclass(frozen=True, slots=True)
class CanonicalIR:
    code: tuple[IRInstruction, ...]
    source_name: str = "<memory>"
    schema_version: int = 1
    source_map: tuple[SourceMapEntry, ...] = ()
    syntax_mode: str = "classic"

    def as_dict(self) -> dict[str, Any]:
        """Return a deterministic, versioned IR projection with its source map."""
        verify(self)
        return {
            "schema": "reaper.canonical-ir/v1",
            "version": self.schema_version,
            "source_name": self.source_name,
            "code": [_instruction_data(item, index) for index, item in enumerate(self.code)],
            "source_map": _source_map(self.code),
        }

    def to_json(self, *, indent: int | None = 2) -> str:
        """Serialize the IR and source map without timestamps or host-dependent data."""
        return json.dumps(
            self.as_dict(), ensure_ascii=False, sort_keys=True,
            indent=indent, allow_nan=False,
            separators=None if indent is not None else (",", ":"),
        )


class IRVerificationError(ValueError):
    pass


class _Lowerer:
    def __init__(self, source_name: str = "<memory>") -> None:
        self.source_name = source_name
        self.code: list[IRInstruction] = []
        self.scope_depth = 0
        self.loop_stack: list[tuple[int, int, list[int]]] = []

    def emit(self, op: str, argument: Any, token: Any) -> int:
        span = getattr(token, "span", None)
        self.code.append(IRInstruction(
            op,
            argument,
            token,
            span=span,
            origin_span=span,
            syntax_mode=getattr(token, "syntax_mode", "classic"),
            locale=getattr(token, "locale", "en"),
        ))
        return len(self.code) - 1

    def patch(self, index: int, argument: Any) -> None:
        old = self.code[index]
        self.code[index] = IRInstruction(
            old.op,
            argument,
            old.token,
            old.span,
            old.origin_span,
            old.expanded_from,
            old.syntax_mode,
            old.locale,
        )

    def statements(self, nodes: list[Node] | None) -> None:
        for node in nodes or []:
            self.statement(node)

    def scoped_block(self, block: Node) -> None:
        self.emit("ENTER_SCOPE", None, block.token)
        self.scope_depth += 1
        self.statements(block.children)
        self.scope_depth -= 1
        self.emit("EXIT_SCOPE", None, block.token)

    def statement(self, node: Node) -> None:
        children = node.children or []
        if node.kind in {"match", "let_else", "coalesce_change", "attempt", "throw"}:
            self.emit("EXEC_AST", node, node.token)
        elif node.kind == "declare":
            self.expression(children[0])
            self.emit("DEFINE", node.value, node.token)
        elif node.kind == "register":
            self.expression(children[0])
            self.emit("DEFINE_REGISTER", node.value, node.token)
        elif node.kind == "change":
            self.expression(children[0])
            self.emit("ASSIGN", node.value, node)
        elif node.kind == "emit":
            self.expression(children[0])
            self.emit("EMIT", None, node)
        elif node.kind == "yield":
            if children:
                self.expression(children[0])
            else:
                self.emit("CONST", None, node)
            self.emit("RETURN", None, node)
        elif node.kind == "throw":
            self.expression(children[0])
            self.emit("THROW", None, node)
        elif node.kind == "function":
            name, parameters = node.value
            nested = _Lowerer(self.source_name)
            nested.statements(children[0].children)
            nested.emit("CONST", None, node.token)
            nested.emit("RETURN", None, node.token)
            metadata = node.metadata or {}
            mood_modifiers = tuple(metadata.get("mood_modifiers") or ())
            function = IRFunction(
                name, tuple(parameters), tuple(nested.code),
                span=getattr(node.token, "span", None),
                mood_modifiers=mood_modifiers,
            )
            self.emit("MAKE_FUNCTION", function, node.token)
            self.emit("DEFINE", (name, False), node.token)
        elif node.kind == "attempt":
            handler_specs, has_final = node.value

            def lower_block(block: Node, name: str) -> IRFunction:
                nested = _Lowerer(self.source_name)
                nested.scoped_block(block)
                return IRFunction(name, (), tuple(nested.code), span=block.span)

            body_code = lower_block(children[0], "__attempt_body__")
            cursor = 1
            handler_code = []
            for index, (kind, name) in enumerate(handler_specs):
                handler_block = lower_block(children[cursor], f"__recover_{kind or 'all'}_{index}__")
                handler_code.append((kind, name, handler_block))
                cursor += 1
            final_code = lower_block(children[cursor], "__attempt_finally__") if has_final else None
            self.emit("ATTEMPT", (body_code, tuple(handler_code), final_code), node)
        elif node.kind == "when":
            self.expression(children[0])
            no_jump = self.emit("JUMP_IF_FALSE", None, node)
            self.scoped_block(children[1])
            if len(children) == 3:
                end_jump = self.emit("JUMP", None, node)
                self.patch(no_jump, len(self.code))
                self.scoped_block(children[2])
                self.patch(end_jump, len(self.code))
            else:
                self.patch(no_jump, len(self.code))
        elif node.kind == "each":
            self.expression(children[0])
            self.emit("ITER_INIT", node.value, node)
            loop_start = len(self.code)
            next_index = self.emit("ITER_NEXT", (node.value, None), node.token)
            base_scope_depth = self.scope_depth
            break_jumps: list[int] = []
            self.scope_depth += 1
            self.loop_stack.append((loop_start, base_scope_depth, break_jumps))
            self.statements(children[1].children)
            self.loop_stack.pop()
            self.scope_depth -= 1
            self.emit("EXIT_SCOPE", None, node.token)
            self.emit("JUMP", loop_start, node.token)
            self.patch(next_index, (node.value, len(self.code)))
            break_target = len(self.code)
            for jump_index in break_jumps:
                self.patch(jump_index, break_target)
            self.emit("ITER_END", None, node)
        elif node.kind == "while":
            loop_start = len(self.code)
            self.expression(children[0])
            exit_jump = self.emit("JUMP_IF_FALSE", None, node.token)
            break_jumps: list[int] = []
            self.loop_stack.append((loop_start, self.scope_depth, break_jumps))
            self.scoped_block(children[1])
            self.loop_stack.pop()
            self.emit("JUMP", loop_start, node.token)
            self.patch(exit_jump, len(self.code))
            break_target = len(self.code)
            for jump_index in break_jumps:
                self.patch(jump_index, break_target)
        elif node.kind == "continue":
            if not self.loop_stack:
                raise IRVerificationError("'continue' has no enclosing loop")
            target, base_scope_depth, _break_jumps = self.loop_stack[-1]
            for _ in range(self.scope_depth - base_scope_depth):
                self.emit("EXIT_SCOPE", None, node.token)
            self.emit("JUMP", target, node.token)
        elif node.kind == "throw":
            if len(children) != 1:
                raise IRVerificationError("THROW requires exactly one value expression")
            self.expression(children[0])
            self.emit("THROW", None, node)
        elif node.kind == "attempt":
            recover_name, has_recover, has_final = node.value
            cursor = 1
            recover_block = children[cursor] if has_recover else None
            if has_recover:
                cursor += 1
            final_block = children[cursor] if has_final else None

            def lower_attempt_block(block: Node | None, label: str) -> IRFunction | None:
                if block is None:
                    return None
                nested = _Lowerer(self.source_name)
                nested.statements(block.children)
                return IRFunction(
                    label,
                    (),
                    tuple(nested.code),
                    span=getattr(block, "span", None),
                )

            body_code = lower_attempt_block(children[0], "attempt_body")
            recover_code = lower_attempt_block(recover_block, "attempt_recover")
            final_code = lower_attempt_block(final_block, "attempt_finally")
            self.emit(
                "ATTEMPT",
                (recover_name, body_code, recover_code, final_code),
                node,
            )
        elif node.kind == "expression":
            self.expression(children[0])
            self.emit("POP", None, node)
        elif node.kind == "block":
            self.scoped_block(node)
        elif node.kind == "import":
            self.emit("IMPORT", node.value, node.token)
        elif node.kind == "maza":
            self.emit("MAZA", node.value, node.token)
        elif node.kind == "export":
            if children:
                child = children[0]
                self.statement(child)
                if child.kind == "declare":
                    name = child.value[0]
                elif child.kind == "function":
                    name = child.value[0]
                else:
                    raise IRVerificationError("only declarations and functions can be exported inline")
            else:
                name = node.value
            self.emit("EXPORT", name, node)
        else:
            raise IRVerificationError(f"cannot lower statement kind: {node.kind}")

    def expression(self, node: Node) -> None:
        children = node.children or []
        if node.kind == "literal":
            self.emit("CONST", node.value, node)
        elif node.kind == "name":
            self.emit("LOAD", node.value, node)
        elif node.kind == "list":
            for item in children:
                self.expression(item)
            self.emit("BUILD_LIST", len(children), node)
        elif node.kind == "map":
            if len(children) % 2:
                raise IRVerificationError("map AST must contain key/value pairs")
            for item in children:
                self.expression(item)
            self.emit("BUILD_MAP", len(children) // 2, node)
        elif node.kind == "index":
            self.expression(children[0])
            self.expression(children[1])
            self.emit("INDEX", None, node)
        elif node.kind == "member":
            self.expression(children[0])
            self.emit("MEMBER", node.value, node)
        elif node.kind == "unary":
            self.expression(children[0])
            self.emit("UNARY", node.value, node)
        elif node.kind == "call":
            self.expression(children[0])
            for argument in children[1:]:
                self.expression(argument)
            self.emit("CALL", len(children) - 1, node)
        elif node.kind == "binary":
            operator = node.value
            if operator == "??":
                # Fallback is lazy and tests only for nothing, not truthiness.
                self.emit("EVAL_AST", node, node)
            elif operator == "AND":
                self.expression(children[0])
                index = self.emit("AND_JUMP", None, node)
                self.expression(children[1])
                self.patch(index, len(self.code))
            elif operator == "OR":
                self.expression(children[0])
                index = self.emit("OR_JUMP", None, node)
                self.expression(children[1])
                self.patch(index, len(self.code))
            elif operator == "??":
                self.expression(children[0])
                index = self.emit("COALESCE_JUMP", None, node)
                self.expression(children[1])
                self.patch(index, len(self.code))
            elif operator == "::":
                self.expression(children[0])
                right = children[1]
                if right.kind == "call":
                    self.expression(right.children[0])
                    for argument in right.children[1:]:
                        self.expression(argument)
                    self.emit("PIPE_CALL", len(right.children) - 1, node)
                else:
                    self.expression(right)
                    self.emit("PIPE_CALL", 0, node)
            else:
                self.expression(children[0])
                self.expression(children[1])
                self.emit("BINARY", operator, node)
        else:
            raise IRVerificationError(f"cannot lower expression kind: {node.kind}")



def _argument_data(value: Any) -> Any:
    """Convert IR operands to JSON data without repr()-based unstable fallbacks."""
    if isinstance(value, Node):
        token = value.token
        return {
            "kind": "ast",
            "node_kind": value.kind,
            "value": _argument_data(value.value),
            "metadata": _argument_data(value.metadata or {}),
            "children": [_argument_data(child) for child in (value.children or [])],
            "token": {
                "kind": token.kind,
                "value": token.value,
                "line": token.line,
                "column": token.column,
                "locale": token.locale,
                "syntax_mode": token.syntax_mode,
                "span": span_to_data(getattr(token, "span", None)),
            },
            "end_span": span_to_data(
                getattr(value.end_token, "span", None)
            ),
        }
    if isinstance(value, IRFunction):
        return {
            "kind": "function",
            "name": value.name,
            "parameters": list(value.parameters),
            "span": span_to_data(value.span),
            "mood_modifiers": list(value.mood_modifiers),
            "code": [_instruction_data(item, index) for index, item in enumerate(value.code)],
        }
    if value is None or type(value) in {str, bool, int}:
        return value
    if type(value) is float:
        if not math.isfinite(value):
            raise IRVerificationError("IR cannot serialize a non-finite floating-point operand")
        return value
    if isinstance(value, tuple):
        return [_argument_data(item) for item in value]
    if isinstance(value, list):
        return [_argument_data(item) for item in value]
    if isinstance(value, dict):
        if any(not isinstance(key, str) for key in value):
            raise IRVerificationError("IR JSON object keys must be strings")
        return {key: _argument_data(item) for key, item in value.items()}
    raise IRVerificationError(f"IR operand is not JSON-serializable: {type(value).__name__}")


def _instruction_data(instruction: IRInstruction, index: int) -> dict[str, Any]:
    return {
        "index": index,
        "op": instruction.op,
        "argument": _argument_data(instruction.argument),
        "span": span_to_data(instruction.span),
        "origin_span": span_to_data(instruction.origin_span),
        "expanded_from": [item.to_dict() for item in instruction.expanded_from],
    }


def _source_map(code: tuple[IRInstruction, ...]) -> list[dict[str, Any]]:
    entries = []
    for index, instruction in enumerate(code):
        if instruction.span is None and instruction.origin_span is None and not instruction.expanded_from:
            continue
        entries.append({
            "instruction": index,
            "span": span_to_data(instruction.span),
            "origin_span": span_to_data(instruction.origin_span),
            "expanded_from": [item.to_dict() for item in instruction.expanded_from],
        })
    return entries


_ALLOWED = {
    "CONST", "LOAD", "DEFINE", "DEFINE_REGISTER", "ASSIGN", "EMIT", "RETURN", "MAKE_FUNCTION",
    "JUMP_IF_FALSE", "JUMP", "ENTER_SCOPE", "EXIT_SCOPE", "ITER_INIT",
    "ITER_NEXT", "ITER_END", "POP", "BUILD_LIST", "INDEX", "UNARY",
    "CALL", "PIPE_CALL", "BINARY", "AND_JUMP", "OR_JUMP", "IMPORT", "MAZA", "EXPORT", "ATTEMPT", "THROW",
}


def lower(tree: Node, source_name: str = "<memory>") -> CanonicalIR:
    compiler = _Lowerer(source_name)
    compiler.statements(tree.children)
    code = tuple(compiler.code)
    source_map: list[SourceMapEntry] = []

    def map_code(instructions: tuple[IRInstruction, ...], scope: str) -> None:
        for index, instruction in enumerate(instructions):
            token = instruction.token
            source_line = getattr(token, "line", 1)
            source_column = getattr(token, "column", 1)
            source_map.append(SourceMapEntry(
                scope, index, instruction.op, source_line, source_column
            ))
            if instruction.op == "MAKE_FUNCTION":
                function = instruction.argument
                map_code(function.code, function.name)
            elif instruction.op == "ATTEMPT":
                body_code, handlers, final_code = instruction.argument
                map_code(body_code.code, f"{scope}::<attempt-body>")
                for kind, name, handler_code in handlers:
                    map_code(handler_code.code, f"{scope}::<recover:{kind or 'all'}:{name}>")
                if final_code is not None:
                    map_code(final_code.code, f"{scope}::<attempt-finally>")

    map_code(code, "<module>")
    module = CanonicalIR(
        code,
        source_name,
        source_map=tuple(source_map),
        syntax_mode=getattr(tree.token, "syntax_mode", "classic"),
    )
    verify(module)
    return module


def verify(module: CanonicalIR) -> None:
    if not isinstance(module, CanonicalIR):
        raise IRVerificationError("expected a CanonicalIR module")
    if not isinstance(module.code, tuple):
        raise IRVerificationError("module code must be an immutable instruction tuple")
    if not isinstance(module.source_name, str) or not module.source_name:
        raise IRVerificationError("module source_name must be non-empty text")
    if module.syntax_mode not in {"classic", "flow"}:
        raise IRVerificationError("unsupported module syntax profile metadata")
    if type(module.schema_version) is not int or module.schema_version != 1:
        raise IRVerificationError("unsupported canonical IR schema version")

    def validate_span(span: Any, where: str) -> None:
        if span is not None and not isinstance(span, SourceSpan):
            raise IRVerificationError(f"{where}: source coordinates must use SourceSpan")

    binary_operators = {
        "==", "!=", "<", "<=", ">", ">=", "++",
        "+", "-", "*", "/", "//", "%", "**", "..", "+-", "--", "=+", "=$=",
    }

    def require_name(value: Any, label: str) -> None:
        if not isinstance(value, str) or not value:
            raise IRVerificationError(f"{label}: expected a non-empty name")

    def check(code: tuple[IRInstruction, ...], label: str) -> None:
        for index, instruction in enumerate(code):
            where = f"{label}: instruction {index}"
            if not isinstance(instruction, IRInstruction):
                raise IRVerificationError(f"{where}: expected an IRInstruction")
            if not isinstance(instruction.op, str) or instruction.op not in _ALLOWED:
                raise IRVerificationError(f"{where}: unknown IR operation: {instruction.op!r}")

            validate_span(instruction.span, where)
            validate_span(instruction.origin_span, where)
            if not isinstance(instruction.expanded_from, tuple):
                raise IRVerificationError(f"{where}: expanded_from must be an immutable span tuple")
            for provenance in instruction.expanded_from:
                validate_span(provenance, where)
            token_span = getattr(instruction.token, "span", None)
            if token_span is not None and instruction.span != token_span:
                raise IRVerificationError(f"{where}: instruction span differs from its source token")

            op = instruction.op
            argument = instruction.argument

            if instruction.span is not None:
                if not isinstance(instruction.span, SourceSpan):
                    raise IRVerificationError(f"{where}: invalid source span metadata")
                span = instruction.span
                if (
                    not isinstance(span.source_id, str)
                    or not span.source_id
                    or type(span.line) is not int
                    or type(span.column) is not int
                    or type(span.start) is not int
                    or type(span.end) is not int
                    or span.line < 1
                    or span.column < 1
                    or span.start < 0
                    or span.end < span.start
                ):
                    raise IRVerificationError(f"{where}: malformed source span metadata")
                if (
                    not isinstance(instruction.syntax_mode, str)
                    or instruction.syntax_mode not in {"classic", "flow"}
                ):
                    raise IRVerificationError(f"{where}: unsupported syntax profile metadata")
                if (
                    not isinstance(instruction.locale, str)
                    or instruction.locale not in {"en", "ru", "uk", "most"}
                ):
                    raise IRVerificationError(f"{where}: unsupported locale metadata")

            if op in {"JUMP", "JUMP_IF_FALSE", "AND_JUMP", "OR_JUMP", "COALESCE_JUMP"}:
                if type(argument) is not int or argument < 0 or argument > len(code):
                    raise IRVerificationError(f"{where}: invalid jump target")

            elif op in {"CALL", "PIPE_CALL", "BUILD_LIST", "BUILD_MAP"}:
                if type(argument) is not int or argument < 0:
                    raise IRVerificationError(f"{where}: argument count must be a non-negative integer")

            elif op == "DEFINE":
                if not isinstance(argument, tuple) or len(argument) not in {2, 3}:
                    raise IRVerificationError(f"{where}: DEFINE requires (name, mutable[, fixed_type])")
                require_name(argument[0], where)
                if type(argument[1]) is not bool:
                    raise IRVerificationError(f"{where}: DEFINE mutable flag must be boolean")
                if len(argument) == 3 and argument[2] is not None and not is_fixed_integer_type(argument[2]):
                    raise IRVerificationError(f"{where}: DEFINE fixed type must be a supported integer type")

            elif op == "DEFINE_REGISTER":
                require_name(argument, where)

            elif op in {"LOAD", "ASSIGN", "EXPORT", "ITER_INIT", "MEMBER"}:
                require_name(argument, where)

            elif op == "ITER_NEXT":
                if not isinstance(argument, tuple) or len(argument) != 2:
                    raise IRVerificationError(f"{where}: ITER_NEXT requires (name, target)")
                require_name(argument[0], where)
                target = argument[1]
                if type(target) is not int or target < 0 or target > len(code):
                    raise IRVerificationError(f"{where}: invalid iterator exit target")

            elif op == "MAKE_FUNCTION":
                function = argument
                if not isinstance(function, IRFunction):
                    raise IRVerificationError(f"{where}: MAKE_FUNCTION requires an IRFunction")
                validate_span(function.span, where)
                require_name(function.name, where)
                if not isinstance(function.mood_modifiers, tuple):
                    raise IRVerificationError(f"{where}: mood modifiers must be an immutable tuple")
                try:
                    build_mood_profile(function.mood_modifiers)
                except ValueError as error:
                    raise IRVerificationError(f"{where}: invalid mood modifiers: {error}") from error
                if not isinstance(function.parameters, tuple):
                    raise IRVerificationError(f"{where}: function parameters must be a tuple")
                for parameter in function.parameters:
                    require_name(parameter, where)
                if len(set(function.parameters)) != len(function.parameters):
                    raise IRVerificationError(f"{where}: function parameter names must be unique")
                check(function.code, function.name)

            elif op == "ATTEMPT":
                if not isinstance(argument, tuple) or len(argument) != 3:
                    raise IRVerificationError(f"{where}: ATTEMPT requires (body, handlers, finally)")
                body_code, handlers, final_code = argument

                def check_attempt_block(block: Any, block_label: str) -> None:
                    if not isinstance(block, IRFunction):
                        raise IRVerificationError(f"{where}: {block_label} must be an IRFunction block")
                    if block.parameters:
                        raise IRVerificationError(f"{where}: {block_label} cannot have parameters")
                    validate_span(block.span, where)
                    check(block.code, block_label)

                check_attempt_block(body_code, f"{label}::<attempt-body>")
                if not isinstance(handlers, tuple):
                    raise IRVerificationError(f"{where}: recovery handlers must be an immutable tuple")
                for handler_index, handler in enumerate(handlers):
                    if not isinstance(handler, tuple) or len(handler) != 3:
                        raise IRVerificationError(f"{where}: recovery handler {handler_index} is malformed")
                    kind, name, handler_block = handler
                    if kind is not None and (not isinstance(kind, str) or not kind):
                        raise IRVerificationError(f"{where}: recovery kind must be text or null")
                    require_name(name, where)
                    check_attempt_block(handler_block, f"{label}::<recover:{kind or 'all'}:{name}>")
                if final_code is not None:
                    check_attempt_block(final_code, f"{label}::<attempt-finally>")

            elif op == "IMPORT":
                if not isinstance(argument, tuple) or len(argument) != 2:
                    raise IRVerificationError(f"{where}: IMPORT requires (specifier, alias)")
                require_name(argument[0], where)
                if argument[1] is not None:
                    require_name(argument[1], where)

            elif op == "MAZA":
                if not isinstance(argument, tuple) or len(argument) != 2:
                    raise IRVerificationError(f"{where}: MAZA requires (specifier, alias)")
                require_name(argument[0], where)
                require_name(argument[1], where)

            elif op in {"EVAL_AST", "EXEC_AST"}:
                if not isinstance(argument, Node):
                    raise IRVerificationError(f"{where}: {op} requires a source AST node")

            elif op == "UNARY":
                if not isinstance(argument, str) or argument not in {"NOT", "-"}:
                    raise IRVerificationError(f"{where}: unsupported unary operator {argument!r}")

            elif op == "BINARY":
                if not isinstance(argument, str) or argument not in binary_operators:
                    raise IRVerificationError(f"{where}: unsupported binary operator {argument!r}")

    check(module.code, module.source_name)
    if not isinstance(module.source_map, tuple):
        raise IRVerificationError("source map must be an immutable tuple")
    for entry in module.source_map:
        if not isinstance(entry, SourceMapEntry):
            raise IRVerificationError("source map entries must be SourceMapEntry records")
        if not isinstance(entry.scope, str) or not entry.scope:
            raise IRVerificationError("source map scope must be non-empty text")
        if type(entry.instruction_index) is not int or entry.instruction_index < 0:
            raise IRVerificationError("source map instruction index must be non-negative")
        if not isinstance(entry.operation, str) or not entry.operation:
            raise IRVerificationError("source map operation must be non-empty text")
        if type(entry.line) is not int or entry.line < 1 or type(entry.column) is not int or entry.column < 1:
            raise IRVerificationError("source map locations must be one-based positive integers")
