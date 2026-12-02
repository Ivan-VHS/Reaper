"""Canonical stack IR lowering for the Reaper AST."""
from __future__ import annotations

from dataclasses import dataclass
from typing import Any

from .parser import Node


@dataclass(frozen=True, slots=True)
class IRInstruction:
    op: str
    argument: Any
    token: Any


@dataclass(frozen=True, slots=True)
class IRFunction:
    name: str
    parameters: tuple[str, ...]
    code: tuple[IRInstruction, ...]


@dataclass(frozen=True, slots=True)
class IRAttempt:
    recover_name: str | None
    body: tuple[IRInstruction, ...]
    recover: tuple[IRInstruction, ...] | None
    final: tuple[IRInstruction, ...] | None


@dataclass(frozen=True, slots=True)
class CanonicalIR:
    code: tuple[IRInstruction, ...]
    source_name: str = "<memory>"


class IRVerificationError(ValueError):
    pass


class _Lowerer:
    def __init__(self) -> None:
        self.code: list[IRInstruction] = []
        self.scope_depth = 0
        self.loop_stack: list[dict[str, Any]] = []

    def emit(self, op: str, argument: Any, token: Any) -> int:
        self.code.append(IRInstruction(op, argument, token))
        return len(self.code) - 1

    def patch(self, index: int, argument: Any) -> None:
        old = self.code[index]
        self.code[index] = IRInstruction(old.op, argument, old.token)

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
        if node.kind in {"match", "let_else", "coalesce_change"}:
            self.emit("EXEC_AST", node, node.token)
        elif node.kind == "declare":
            self.expression(children[0])
            self.emit("DEFINE", node.value, node.token)
        elif node.kind == "change":
            self.expression(children[0])
            self.emit("ASSIGN", node.value, node.token)
        elif node.kind == "emit":
            self.expression(children[0])
            self.emit("EMIT", None, node.token)
        elif node.kind == "yield":
            if children:
                self.expression(children[0])
            else:
                self.emit("CONST", None, node.token)
            self.emit("RETURN", None, node.token)
        elif node.kind == "throw":
            self.expression(children[0])
            self.emit("THROW", None, node.token)
        elif node.kind == "function":
            name, parameters = node.value
            nested = _Lowerer()
            nested.statements(children[0].children)
            nested.emit("CONST", None, node.token)
            nested.emit("RETURN", None, node.token)
            function = IRFunction(name, tuple(parameters), tuple(nested.code))
            self.emit("MAKE_FUNCTION", function, node.token)
            self.emit("DEFINE", (name, False), node.token)
        elif node.kind == "attempt":
            recover_name, has_recover, has_final = node.value
            cursor = 1
            body_lowerer = _Lowerer()
            body_lowerer.scoped_block(children[0])
            recover_code = None
            if has_recover:
                recover_lowerer = _Lowerer()
                recover_lowerer.scoped_block(children[cursor])
                recover_code = tuple(recover_lowerer.code)
                cursor += 1
            final_code = None
            if has_final:
                final_lowerer = _Lowerer()
                final_lowerer.scoped_block(children[cursor])
                final_code = tuple(final_lowerer.code)
            self.emit(
                "ATTEMPT",
                IRAttempt(recover_name, tuple(body_lowerer.code), recover_code, final_code),
                node.token,
            )
        elif node.kind == "when":
            self.expression(children[0])
            no_jump = self.emit("JUMP_IF_FALSE", None, node.token)
            self.scoped_block(children[1])
            if len(children) == 3:
                end_jump = self.emit("JUMP", None, node.token)
                self.patch(no_jump, len(self.code))
                self.scoped_block(children[2])
                self.patch(end_jump, len(self.code))
            else:
                self.patch(no_jump, len(self.code))
        elif node.kind == "each":
            self.expression(children[0])
            self.emit("ITER_INIT", node.value, node.token)
            loop_start = len(self.code)
            next_index = self.emit("ITER_NEXT", (node.value, None), node.token)
            loop = {"scope_depth": self.scope_depth, "continue_target": loop_start, "breaks": []}
            self.loop_stack.append(loop)
            self.scope_depth += 1  # ITER_NEXT creates the per-iteration scope.
            self.statements(children[1].children)
            self.scope_depth -= 1
            self.loop_stack.pop()
            self.emit("EXIT_SCOPE", None, node.token)
            self.emit("JUMP", loop_start, node.token)
            break_target = len(self.code)
            self.patch(next_index, (node.value, break_target))
            for jump in loop["breaks"]:
                self.patch(jump, break_target)
            self.emit("ITER_END", None, node.token)
        elif node.kind == "while":
            loop_start = len(self.code)
            self.expression(children[0])
            exit_jump = self.emit("JUMP_IF_FALSE", None, node.token)
            loop = {"scope_depth": self.scope_depth, "continue_target": loop_start, "breaks": []}
            self.loop_stack.append(loop)
            self.scoped_block(children[1])
            self.loop_stack.pop()
            self.emit("JUMP", loop_start, node.token)
            end_target = len(self.code)
            self.patch(exit_jump, end_target)
            for jump in loop["breaks"]:
                self.patch(jump, end_target)
        elif node.kind == "expression":
            self.expression(children[0])
            self.emit("POP", None, node.token)
        elif node.kind == "block":
            self.scoped_block(node)
        elif node.kind == "import":
            self.emit("IMPORT", node.value, node.token)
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
            self.emit("EXPORT", name, node.token)
        else:
            raise IRVerificationError(f"cannot lower statement kind: {node.kind}")

    def expression(self, node: Node) -> None:
        children = node.children or []
        if node.kind in {"conditional", "map", "comprehension", "optional_property", "optional_index"} or (node.kind == "binary" and node.value == "??"):
            self.emit("EVAL_AST", node, node.token)
        elif node.kind == "literal":
            self.emit("CONST", node.value, node.token)
        elif node.kind == "name":
            self.emit("LOAD", node.value, node.token)
        elif node.kind == "list":
            for item in children:
                self.expression(item)
            self.emit("BUILD_LIST", len(children), node.token)
        elif node.kind == "map":
            for item in children:
                self.expression(item)
            self.emit("BUILD_MAP", len(children) // 2, node.token)
        elif node.kind == "member":
            self.expression(children[0])
            self.emit("GET_MEMBER", node.value, node.token)
        elif node.kind == "index":
            self.expression(children[0])
            self.expression(children[1])
            self.emit("INDEX", None, node.token)
        elif node.kind == "unary":
            self.expression(children[0])
            self.emit("UNARY", node.value, node.token)
        elif node.kind == "call":
            self.expression(children[0])
            for argument in children[1:]:
                self.expression(argument)
            self.emit("CALL", len(children) - 1, node.token)
        elif node.kind == "binary":
            operator = node.value
            if operator == "AND":
                self.expression(children[0])
                index = self.emit("AND_JUMP", None, node.token)
                self.expression(children[1])
                self.patch(index, len(self.code))
            elif operator == "OR":
                self.expression(children[0])
                index = self.emit("OR_JUMP", None, node.token)
                self.expression(children[1])
                self.patch(index, len(self.code))
            elif operator == "??":
                self.expression(children[0])
                index = self.emit("COALESCE_JUMP", None, node.token)
                self.expression(children[1])
                self.patch(index, len(self.code))
            elif operator == "::":
                self.expression(children[0])
                right = children[1]
                if right.kind == "call":
                    self.expression(right.children[0])
                    for argument in right.children[1:]:
                        self.expression(argument)
                    self.emit("PIPE_CALL", len(right.children) - 1, node.token)
                else:
                    self.expression(right)
                    self.emit("PIPE_CALL", 0, node.token)
            else:
                self.expression(children[0])
                self.expression(children[1])
                self.emit("BINARY", operator, node.token)
        else:
            raise IRVerificationError(f"cannot lower expression kind: {node.kind}")


_ALLOWED = {
    "CONST", "LOAD", "DEFINE", "ASSIGN", "EMIT", "RETURN", "MAKE_FUNCTION",
    "JUMP_IF_FALSE", "JUMP", "ENTER_SCOPE", "EXIT_SCOPE", "ITER_INIT",
    "ITER_NEXT", "ITER_END", "POP", "BUILD_LIST", "INDEX", "UNARY",
    "CALL", "PIPE_CALL", "BINARY", "AND_JUMP", "OR_JUMP", "IMPORT", "EXPORT",
    "ATTEMPT", "THROW",
}


def lower(tree: Node, source_name: str = "<memory>") -> CanonicalIR:
    compiler = _Lowerer()
    compiler.statements(tree.children)
    module = CanonicalIR(tuple(compiler.code), source_name)
    verify(module)
    return module


def verify(module: CanonicalIR) -> None:
    if not isinstance(module, CanonicalIR):
        raise IRVerificationError("expected a CanonicalIR module")

    def check(code: tuple[IRInstruction, ...], label: str) -> None:
        for index, instruction in enumerate(code):
            if instruction.op not in _ALLOWED:
                raise IRVerificationError(f"{label}: unknown IR operation at {index}: {instruction.op}")
            if instruction.op in {"JUMP", "JUMP_IF_FALSE", "AND_JUMP", "OR_JUMP", "COALESCE_JUMP"}:
                target = instruction.argument
                if not isinstance(target, int) or target < 0 or target > len(code):
                    raise IRVerificationError(f"{label}: invalid jump target at {index}")
            if instruction.op in {"EVAL_AST", "EXEC_AST"} and not isinstance(instruction.argument, Node):
                raise IRVerificationError(f"{label}: {instruction.op} requires a validated AST node")
            if instruction.op == "MAKE_FUNCTION":
                if not isinstance(instruction.argument, IRFunction):
                    raise IRVerificationError(f"{label}: MAKE_FUNCTION requires an IRFunction")
                check(instruction.argument.code, instruction.argument.name)
            if instruction.op == "ATTEMPT":
                if not isinstance(instruction.argument, IRAttempt):
                    raise IRVerificationError(f"{label}: ATTEMPT requires an IRAttempt")
                check(instruction.argument.body, f"{label}:attempt")
                if instruction.argument.recover is not None:
                    check(instruction.argument.recover, f"{label}:recover")
                if instruction.argument.final is not None:
                    check(instruction.argument.final, f"{label}:finally")

    check(module.code, module.source_name)
