"""Bytecode assembler and stack virtual machine over Canonical IR."""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any

from .debugger import DebuggerStopped
from .errors import ExecutionLimitError, FailureContext, ReaperRuntimeError
from .ir import CanonicalIR, IRFunction, IRInstruction, verify
from .runtime import (
    Builtin, Environment, _BreakSignal, _ContinueSignal, _ReturnSignal,
    _is_register_number,
)
from .lexer import Token
from .source import SourceSpan
from .zdmo import member_value as zdmo_member
from .ir import SourceMapEntry
from .mood import build_mood_profile


_OPCODES = {
    name: index for index, name in enumerate((
        "CONST", "LOAD", "DEFINE", "DEFINE_REGISTER", "ASSIGN", "EMIT", "RETURN", "MAKE_FUNCTION",
        "JUMP_IF_FALSE", "JUMP", "ENTER_SCOPE", "EXIT_SCOPE", "ITER_INIT",
        "ITER_NEXT", "ITER_END", "POP", "BUILD_LIST", "INDEX", "UNARY",
        "CALL", "PIPE_CALL", "BINARY", "BUILD_MAP", "AND_JUMP", "OR_JUMP", "COALESCE_JUMP", "IMPORT", "EXPORT", "MAZA", "ATTEMPT", "THROW",
    ), start=1)
}
_OPCODE_NAMES = {value: key for key, value in _OPCODES.items()}


class _VMReturn(Exception):
    """Internal return signal raised by bytecode RETURN instructions."""

    def __init__(self, value: Any) -> None:
        self.value = value


@dataclass(frozen=True, slots=True)
class BytecodeInstruction:
    opcode: int
    argument: Any
    token: Token
    span: SourceSpan | None = None


@dataclass(frozen=True, slots=True)
class BytecodeProgram:
    code: tuple[BytecodeInstruction, ...]
    source_name: str
    source_map: tuple[SourceMapEntry, ...] = ()
    syntax_mode: str = "classic"


class _VMReturn(Exception):
    """Internal function-return value propagated by the bytecode engine."""

    def __init__(self, value: Any) -> None:
        self.value = value


@dataclass(slots=True)
class BytecodeFunction:
    __reaper_bytecode__ = True
    name: str
    parameters: tuple[str, ...]
    code: tuple[BytecodeInstruction, ...]
    closure: Environment
    mood: dict[str, Any] = field(default_factory=dict)


def assemble(module: CanonicalIR) -> BytecodeProgram:
    verify(module)

    def encode(code: tuple[IRInstruction, ...]) -> tuple[BytecodeInstruction, ...]:
        result = []
        for instruction in code:
            argument = instruction.argument
            if instruction.op == "MAKE_FUNCTION":
                function = argument
                argument = (function.name, function.parameters, encode(function.code))
            elif instruction.op == "ATTEMPT":
                body_code, handlers, final_code = argument
                argument = (
                    encode(body_code.code),
                    tuple((kind, name, encode(handler.code)) for kind, name, handler in handlers),
                    encode(final_code.code) if final_code is not None else None,
                )
            result.append(BytecodeInstruction(
                _OPCODES[instruction.op], argument, instruction.token, instruction.span
            ))
        return tuple(result)

    return BytecodeProgram(
        encode(module.code),
        module.source_name,
        module.source_map,
        module.syntax_mode,
    )


class VirtualMachine:
    def __init__(self, interpreter: Any, program: BytecodeProgram) -> None:
        self.interpreter = interpreter
        self.program = program
        self.iteration_stack: list[Any] = []
        self.interpreter.source_map = program.source_map
        self.interpreter.syntax_mode = program.syntax_mode

    def run(self) -> Any:
        return self._execute(self.program.code, self.interpreter.globals, allow_return=False)

    def call_function(self, function: BytecodeFunction, arguments: list[Any], token: Token) -> Any:
        if len(arguments) != len(function.parameters):
            raise self.interpreter._error(
                token, f"{function.name}() expects {len(function.parameters)} arguments, got {len(arguments)}"
            )
        if self.interpreter.call_depth >= self.interpreter.max_call_depth:
            raise self.interpreter._error(token, f"call-depth limit ({self.interpreter.max_call_depth}) exceeded")
        local = Environment(function.closure)
        for name, value in zip(function.parameters, arguments):
            local.define(name, value)
        self.interpreter.call_depth += 1
        self.interpreter.call_stack.append(function.name)
        try:
            try:
                result = self._execute(function.code, local, allow_return=True)
            except _VMReturn as returned:
                result = returned.value
            result = self.interpreter.memory.track(result)
            return self.interpreter._enforce_mood_contract(
                function.name, function.mood, result, token
            )
        finally:
            self.interpreter.call_stack.pop()
            self.interpreter.call_depth -= 1

    def _execute(self, code: tuple[BytecodeInstruction, ...], environment: Environment, allow_return: bool) -> Any:
        stack: list[Any] = []
        scopes: list[Environment] = []
        iterators: list[Any] = []
        ip = 0
        result = None
        while ip < len(code):
            instruction = code[ip]
            ip += 1
            name = _OPCODE_NAMES[instruction.opcode]
            token = instruction.token
            self.interpreter._active_span = instruction.span
            self.interpreter._current_environment = environment
            self.interpreter._tick(token)

            if self.interpreter.debugger is not None and name in {
                "DEFINE", "ASSIGN", "EMIT", "RETURN", "MAKE_FUNCTION", "IMPORT", "MAZA", "EXPORT", "ITER_NEXT",
            }:
                self.interpreter.debugger.before_statement(
                    token, environment, self.interpreter.call_stack, self.interpreter.filename
                )

            if name == "EVAL_AST":
                stack.append(self.interpreter.memory.track(
                    self.interpreter._evaluate(instruction.argument, environment)
                ))
            elif name == "EXEC_AST":
                try:
                    result = self.interpreter._execute(instruction.argument, environment)
                except _ReturnSignal as signal:
                    if not allow_return:
                        raise self.interpreter._error(token, "yield can only be used inside a craft function")
                    return self.interpreter.memory.track(signal.value)
            elif name == "CONST":
                stack.append(instruction.argument)
            elif name == "LOAD":
                stack.append(environment.get(instruction.argument))
            elif name == "DEFINE":
                value = stack.pop()
                variable, mutable = instruction.argument[:2]
                declared_type = instruction.argument[2] if len(instruction.argument) > 2 else None
                if declared_type is not None:
                    value = self.interpreter._fixed_integer(value, declared_type, token)
                environment.define(variable, self.interpreter.memory.track(value), mutable)
            elif name == "DEFINE_REGISTER":
                value = stack.pop()
                if not _is_register_number(value):
                    raise self.interpreter._error(token, "'reg' requires a finite numeric value")
                environment.define(instruction.argument, self.interpreter.memory.track(value), mutable=True, register=True)
            elif name == "ASSIGN":
                environment.change(
                    instruction.argument,
                    self.interpreter.memory.track(stack.pop()),
                    token,
                    self.interpreter.filename,
                )
            elif name == "EMIT":
                result = stack.pop()
                self.interpreter.output(self.interpreter._display(result))
            elif name == "RETURN":
                value = stack.pop()
                if not allow_return:
                    raise self.interpreter._error(token, "yield can only be used inside a craft function")
                raise _VMReturn(self.interpreter.memory.track(value))
            elif name == "THROW":
                value = stack.pop()
                if isinstance(value, FailureContext):
                    raise self.interpreter._error(
                        token,
                        str(value),
                        kind=value.kind,
                        code=value.code,
                        retryable=value.retryable,
                        severity=value.severity,
                        action=value.action,
                    )
                raise self.interpreter._error(token, f"thrown: {self.interpreter._display(value)}")
            elif name == "MAKE_FUNCTION":
                function_name, parameters, function_code, mood_modifiers = instruction.argument
                stack.append(BytecodeFunction(
                    function_name, parameters, function_code, environment,
                    mood=build_mood_profile(mood_modifiers),
                ))
            elif name == "JUMP_IF_FALSE":
                if not self.interpreter._truthy(stack.pop()):
                    ip = instruction.argument
            elif name == "JUMP":
                ip = instruction.argument
            elif name == "ENTER_SCOPE":
                scopes.append(environment)
                environment = Environment(environment)
            elif name == "EXIT_SCOPE":
                if not scopes:
                    raise self.interpreter._error(token, "scope stack underflow")
                environment = scopes.pop()
            elif name == "ITER_INIT":
                iterable = stack.pop()
                if isinstance(iterable, dict):
                    iterable = list(iterable.keys())
                if not isinstance(iterable, (list, tuple, str, range)):
                    raise self.interpreter._error(token, "'for/each' needs a list, map, text, or range")
                self.interpreter._check_collection_size(iterable, token)
                iterators.append(iter(iterable))
            elif name == "ITER_NEXT":
                variable, end_target = instruction.argument
                if not iterators:
                    raise self.interpreter._error(token, "iterator stack underflow")
                try:
                    item = next(iterators[-1])
                except StopIteration:
                    ip = end_target
                else:
                    scopes.append(environment)
                    environment = Environment(environment)
                    environment.define(variable, item)
            elif name == "ITER_END":
                if not iterators:
                    raise self.interpreter._error(token, "iterator stack underflow")
                iterators.pop()
            elif name == "POP":
                if stack:
                    stack.pop()
            elif name == "BUILD_LIST":
                count = instruction.argument
                values = stack[-count:] if count else []
                if count:
                    del stack[-count:]
                stack.append(self.interpreter.memory.track(list(values)))
            elif name == "BUILD_MAP":
                count = instruction.argument
                flattened = stack[-count * 2:] if count else []
                if count:
                    del stack[-count * 2:]
                result = {}
                for index in range(0, len(flattened), 2):
                    result[flattened[index]] = flattened[index + 1]
                stack.append(self.interpreter.memory.track(result))
            elif name == "MEMBER":
                owner = stack.pop()
                try:
                    stack.append(zdmo_member(owner, instruction.argument, self.interpreter.steps))
                except KeyError as error:
                    raise self.interpreter._error(token, f"unknown member '{instruction.argument}'") from error
            elif name == "INDEX":
                index = stack.pop()
                collection = stack.pop()
                try:
                    if isinstance(collection, dict):
                        stack.append(collection[index])
                    else:
                        if isinstance(index, bool) or not isinstance(index, int):
                            raise TypeError("sequence indexes must be whole numbers")
                        stack.append(collection[index])
                except (IndexError, KeyError, TypeError) as error:
                    raise self.interpreter._error(token, f"cannot read this index: {error}") from error
            elif name == "UNARY":
                value = stack.pop()
                stack.append(self.interpreter._unary(instruction.argument, value, token))
            elif name == "CALL":
                count = instruction.argument
                arguments = stack[-count:] if count else []
                if count:
                    del stack[-count:]
                callee = stack.pop()
                stack.append(self._call(callee, arguments, token))
            elif name == "PIPE_CALL":
                count = instruction.argument
                arguments = stack[-count:] if count else []
                if count:
                    del stack[-count:]
                callee = stack.pop()
                piped = stack.pop()
                stack.append(self._call(callee, [piped, *arguments], token))
            elif name == "BINARY":
                right = stack.pop()
                left = stack.pop()
                stack.append(self.interpreter._binary(instruction.argument, left, right, token))
            elif name == "AND_JUMP":
                if not self.interpreter._truthy(stack[-1]):
                    ip = instruction.argument
                else:
                    stack.pop()
            elif name == "OR_JUMP":
                if self.interpreter._truthy(stack[-1]):
                    ip = instruction.argument
                else:
                    stack.pop()
            elif name == "COALESCE_JUMP":
                if stack[-1] is not None:
                    ip = instruction.argument
                else:
                    stack.pop()
            elif name == "ATTEMPT":
                body_code, handlers, final_code = instruction.argument
                try:
                    try:
                        self._execute(body_code, environment, allow_return)
                    except ExecutionLimitError:
                        raise
                    except ReaperRuntimeError as error:
                        selected = next(
                            (item for item in handlers if item[0] is None or item[0] == error.kind),
                            None,
                        )
                        if selected is None:
                            raise
                        _kind, recover_name, recover_code = selected
                        recovery_environment = Environment(environment)
                        recovery_environment.define(recover_name, error.as_failure_context())
                        self._execute(recover_code, recovery_environment, allow_return)
                finally:
                    if final_code is not None:
                        self._execute(final_code, environment, allow_return)
            elif name == "IMPORT":
                specifier, alias = instruction.argument
                exports = self.interpreter.module_loader.load(specifier, self.interpreter.filename)
                if alias:
                    environment.define(alias, exports)
                else:
                    for symbol, value in exports.items():
                        environment.define(symbol, value)
            elif name == "MAZA":
                specifier, alias = instruction.argument
                self.interpreter.maza.attach(specifier, alias, self.interpreter.filename, environment)
            elif name == "EXPORT":
                symbol = instruction.argument
                if symbol not in environment.values:
                    raise self.interpreter._error(token, f"cannot export undefined local name '{symbol}'")
                environment.exports.add(symbol)
            else:
                raise self.interpreter._error(token, f"unknown bytecode opcode {name}")
        return result

    def _call(self, callee: Any, arguments: list[Any], token: Token) -> Any:
        if isinstance(callee, BytecodeFunction):
            return self.call_function(callee, arguments, token)
        return self.interpreter._call(callee, arguments, token)


def compile_source(tree: Any, source_name: str = "<memory>") -> BytecodeProgram:
    from .ir import lower
    return assemble(lower(tree, source_name))
