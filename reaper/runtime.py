"""Tree-walk reference runtime for the Reaper 0.2 language slice."""

from __future__ import annotations

import math
import re
from datetime import datetime
from dataclasses import dataclass
from typing import Any, Callable

from . import algebra

from .errors import ExecutionLimitError, ReaperRuntimeError
from .fixed_width import fixed_integer_bounds, fixed_integer_fits, is_fixed_integer_type


class FixedInteger(int):
    """A checked integer that retains its declared Reaper width at runtime."""

    def __new__(cls, value: int, type_name: str):
        if not fixed_integer_fits(value, type_name):
            raise ValueError(f"value is outside the {type_name} range")
        instance = int.__new__(cls, value)
        instance.type_name = type_name
        return instance

from .governance import ConsentAuthority
from .lexer import Token
from .parser import Node, parse
from .impact import catalog as impact_catalog, find_profile as impact_profile, rank_profiles as impact_rank, search_profiles as impact_search
from . import arithmetic, duck as duck_profile, metric_space, native as pytyliki_native, result as result_profile
from pathlib import Path

from .debugger import RuntimeDebugger
from .ffi import CAbiLibrary, NativeFunction, PytylikiBridge
from .memory import HeapLimitError, MemoryManager, RegionError
from .capsule import CapsuleStore
from .modules import ModuleError, ModuleLoader
from .resources import ResourceError, ResourceHandle, ResourceManager
from .token_catalog import token_catalog, token_info, token_is_reserved
from .streaming import ResultValue, StreamValue


@dataclass(slots=True)
class Binding:
    value: Any
    mutable: bool
    type_name: str | None = None


class Environment:
    def __init__(self, parent: Environment | None = None) -> None:
        self.parent = parent
        self.values: dict[str, Binding] = {}
        self.exports: set[str] = set()

    def define(
        self, name: str, value: Any, mutable: bool = False, type_name: str | None = None
    ) -> None:
        if name in self.values:
            raise ReaperRuntimeError(f"'{name}' is already defined in this scope")
        if type_name is not None:
            if not is_fixed_integer_type(type_name):
                raise ReaperRuntimeError(f"unsupported fixed-width integer type '{type_name}'")
            if not fixed_integer_fits(value, type_name):
                raise ReaperRuntimeError(f"value is outside the {type_name} range")
        if type_name is not None:
            value = FixedInteger(value, type_name)
        self.values[name] = Binding(value, mutable, type_name)

    def get(self, name: str) -> Any:
        if name in self.values:
            return self.values[name].value
        if self.parent is not None:
            return self.parent.get(name)
        raise ReaperRuntimeError(f"unknown name '{name}'")

    def change(self, name: str, value: Any) -> None:
        if name in self.values:
            binding = self.values[name]
            if not binding.mutable:
                raise ReaperRuntimeError(f"'{name}' was declared with 'make' and cannot be changed; use 'vary'")
            if binding.type_name is not None:
                if not fixed_integer_fits(value, binding.type_name):
                    raise ReaperRuntimeError(f"assigned value is outside the {binding.type_name} range")
                value = FixedInteger(value, binding.type_name)
            binding.value = value
            return
        if self.parent is not None:
            self.parent.change(name, value)
            return
        raise ReaperRuntimeError(f"unknown name '{name}'")


@dataclass(slots=True)
class UserFunction:
    name: str
    parameters: list[str]
    body: Node
    closure: Environment


@dataclass(slots=True)
class Builtin:
    name: str
    callback: Callable[..., Any]
    minimum: int
    maximum: int | None


@dataclass(slots=True)
class VariantValue:
    tag: str
    fields: tuple[Any, ...]


@dataclass(slots=True)
class FunctionAdapter:
    kind: str
    function: Any = None
    functions: tuple[Any, ...] = ()
    bound: tuple[Any, ...] = ()
    arity: int | None = None
    cache: dict[Any, tuple[float | None, Any]] = field(default_factory=dict)
    max_entries: int = 128
    ttl_seconds: float | None = None


@dataclass(frozen=True, slots=True)
class TransducerStep:
    kind: str
    function: Any = None
    count: int | None = None


_NO_MATCH = object()


def _freeze_memo_value(value: Any) -> Any:
    if value is None or isinstance(value, (bool, int, float, str)):
        return (type(value).__name__, value)
    if isinstance(value, (list, tuple)):
        return (type(value).__name__, tuple(_freeze_memo_value(item) for item in value))
    if isinstance(value, dict):
        return ("dict", tuple(sorted(
            ((_freeze_memo_value(key), _freeze_memo_value(item)) for key, item in value.items()),
            key=repr,
        )))
    raise TypeError("memoized function arguments must contain only immutable scalar/list/map values")


class _ReturnSignal(Exception):
    def __init__(self, value: Any) -> None:
        self.value = value


class _BreakSignal(Exception):
    """Internal non-local control transfer for the nearest enclosing loop."""


class _ContinueSignal(Exception):
    """Internal non-local control transfer to the nearest loop header."""


class Interpreter:
    def __init__(
        self,
        output: Callable[[str], None] = print,
        max_steps: int = 1_000_000,
        max_call_depth: int = 256,
        max_collection_items: int = 100_000,
        max_text_length: int = 1_000_000,
        allow_native_ffi: bool = False,
        max_heap_bytes: int = 64 * 1024 * 1024,
        max_open_resources: int = 64,
        debugger: RuntimeDebugger | None = None,
        consent_authority: ConsentAuthority | None = None,
        capsule_root: str | Path | None = None,
        max_capsule_bytes: int = 8 * 1024 * 1024,
        max_capsule_snapshots: int = 16,
    ) -> None:
        if (
            max_steps < 1
            or max_call_depth < 1
            or max_collection_items < 1
            or max_text_length < 1
        ):
            raise ValueError("execution limits must be positive")
        self.output = output
        self.max_steps = max_steps
        self.max_call_depth = max_call_depth
        self.max_collection_items = max_collection_items
        self.max_text_length = max_text_length
        self.steps = 0
        self.call_depth = 0
        self.filename = "<memory>"
        self.globals = Environment()
        self.allow_native_ffi = allow_native_ffi
        self.memory = MemoryManager(max_heap_bytes=max_heap_bytes)
        self.resources = ResourceManager(max_open=max_open_resources)
        self.module_loader = ModuleLoader(self)
        self.debugger = debugger
        self.consent_authority = consent_authority
        self.capsules = (
            CapsuleStore(
                capsule_root,
                max_snapshot_bytes=max_capsule_bytes,
                max_snapshots=max_capsule_snapshots,
            )
            if capsule_root is not None else None
        )
        self.call_stack: list[str] = []
        self._active_vm: Any = None
        self._current_environment: Environment | None = None
        self._ffi_libraries: list[Any] = []
        self.source_map: SourceMap | None = None
        self.syntax_mode = "reaper-classic"
        self._active_span: Span | None = None
        self._install_builtins()

    def _memory_roots(self) -> list[Any]:
        roots: list[Any] = [self.globals, self.module_loader.cache]
        if self._current_environment is not None:
            roots.append(self._current_environment)
        return roots

    def run(self, source: str, filename: str = "<memory>", engine: str = "treewalk") -> Any:
        if engine not in {"treewalk", "vm"}:
            raise ValueError("engine must be 'treewalk' or 'vm'")
        self.filename = filename
        tree = parse(source, filename)
        self.source_map = (
            SourceMap.from_buffers([tree.source_buffer])
            if tree.source_buffer is not None else None
        )
        self.syntax_mode = (
            tree.source_buffer.syntax_mode if tree.source_buffer is not None
            else "reaper-classic"
        )
        root = self.module_loader.begin_root(filename)
        try:
            if engine == "vm":
                from .ir import IRVerificationError, lower
                from .vm import VirtualMachine, assemble
                try:
                    program = assemble(lower(tree, filename))
                except IRVerificationError as error:
                    raise ReaperRuntimeError(f"{filename}: {error}") from error
                machine = VirtualMachine(self, program)
                self._active_vm = machine
                try:
                    return machine.run()
                finally:
                    self._active_vm = None
            return self._execute_block(tree, self.globals, create_scope=False)
        except _ReturnSignal as signal:
            raise ReaperRuntimeError(f"{filename}: yield/return can only be used inside a craft function") from signal
        except _BreakSignal as signal:
            raise ReaperRuntimeError(f"{filename}: break can only be used inside a loop") from signal
        except _ContinueSignal as signal:
            raise ReaperRuntimeError(f"{filename}: continue can only be used inside a loop") from signal
        finally:
            self.resources.close_all()
            for library in reversed(self._ffi_libraries):
                library.close()
            self._ffi_libraries.clear()
            self.module_loader.end_root(root)
            self._current_environment = None
            self._active_span = None
            self.memory.collect(self._memory_roots())

    def _tick(self, token: Token) -> None:
        self.steps += 1
        if self._worker_budgets:
            budget = self._worker_budgets[-1]
            if time.monotonic_ns() > budget["deadline_ns"]:
                raise WorkerBudgetExceeded(
                    f"worker exceeded its cooperative {budget['budget_ms']} ms time budget"
                )
        if self.steps > self.max_steps:
            raise ExecutionLimitError(
                f"{self.filename}:{token.line}:{token.column}: execution stopped after "
                f"{self.max_steps} steps; increase --steps only for programs you trust",
                code="RPR-R0002",
                stage="runtime",
                span=token.span,
                syntax_mode=token.syntax_mode,
                details={"max_steps": self.max_steps},
            )

    def _check_collection_size(self, values: Any, token: Token) -> Any:
        try:
            size = len(values)
        except (OverflowError, TypeError) as error:
            raise self._error(token, "collection size cannot be represented") from error
        if size > self.max_collection_items:
            raise self._error(
                token,
                f"collection item limit ({self.max_collection_items}) exceeded",
            )
        return values

    def _execute_block(self, block: Node, environment: Environment, create_scope: bool = True) -> Any:
        scope = Environment(environment) if create_scope else environment
        result = None
        for statement in block.children or []:
            result = self._execute(statement, scope)
        return result

    def _execute(self, node: Node, environment: Environment) -> Any:
        self._current_environment = environment
        self._active_span = node.span
        if self.debugger is not None:
            self.debugger.before_statement(node.token, environment, self.call_stack, self.filename)
        self._tick(node.token)
        children = node.children or []
        if node.kind == "import":
            specifier, alias = node.value
            exports = self.module_loader.load(specifier, self.filename)
            if alias:
                environment.define(alias, exports)
            else:
                for symbol, value in exports.items():
                    environment.define(symbol, value)
        elif node.kind == "export":
            if children:
                declaration = children[0]
                self._execute(declaration, environment)
                if declaration.kind == "declare":
                    name = declaration.value[0]
                else:
                    name = declaration.value[0]
            else:
                name = node.value
            if name not in environment.values:
                raise self._error(node.token, f"cannot export undefined local name '{name}'")
            environment.exports.add(name)
        elif node.kind == "declare":
            name, mutable = node.value[:2]
            declared_type = node.value[2] if len(node.value) > 2 else None
            value = self._evaluate(children[0], environment)
            environment.define(name, value, mutable, declared_type)
        elif node.kind == "change":
            environment.change(node.value, self._evaluate(children[0], environment))
        elif node.kind == "coalesce_change":
            current = environment.get(node.value)
            if current is None:
                environment.change(node.value, self._evaluate(children[0], environment))
        elif node.kind == "let_else":
            value = self._evaluate(children[0], environment)
            bindings = self._match_pattern(value, node.value)
            if bindings is _NO_MATCH:
                self._execute_block(children[1], environment)
                raise self._error(node.token, "let-else recovery block must leave the current scope")
            for name, item in bindings.items():
                environment.define(name, item)
        elif node.kind == "match":
            subject = self._evaluate(children[0], environment)
            for arm in children[1:]:
                bindings = self._match_pattern(subject, arm.value)
                if bindings is _NO_MATCH:
                    continue
                arm_scope = Environment(environment)
                for name, item in bindings.items():
                    arm_scope.define(name, item)
                has_guard = len(arm.children or []) == 2
                body = arm.children[1] if has_guard else arm.children[0]
                if has_guard and not self._truthy(self._evaluate(arm.children[0], arm_scope)):
                    continue
                return self._execute_block(body, arm_scope)
        elif node.kind == "emit":
            self.output(self._display(self._evaluate(children[0], environment)))
        elif node.kind == "yield":
            value = self._evaluate(children[0], environment) if children else None
            raise _ReturnSignal(value)
        elif node.kind == "throw":
            value = self._evaluate(children[0], environment)
            raise self._error(node.token, f"thrown: {self._display(value)}")
        elif node.kind == "function":
            name, parameters = node.value
            environment.define(name, UserFunction(name, parameters, children[0], environment))
        elif node.kind == "attempt":
            recover_name, has_recover, has_final = node.value
            cursor = 1
            recover_block = children[cursor] if has_recover else None
            if has_recover:
                cursor += 1
            final_block = children[cursor] if has_final else None
            try:
                try:
                    return self._execute_block(children[0], environment)
                except ExecutionLimitError:
                    raise
                except ReaperRuntimeError as error:
                    if recover_block is None:
                        raise
                    recovery_scope = Environment(environment)
                    recovery_scope.define(recover_name, str(error))
                    return self._execute_block(recover_block, recovery_scope)
            finally:
                if final_block is not None:
                    self._execute_block(final_block, environment)
        elif node.kind == "when":
            if self._truthy(self._evaluate(children[0], environment)):
                return self._execute_block(children[1], environment)
            if len(children) == 3:
                return self._execute_block(children[2], environment)
        elif node.kind == "each":
            values = self._evaluate(children[0], environment)
            is_stream = isinstance(values, StreamValue)
            if is_stream:
                iterator = values.iter_fused()
            else:
                if not isinstance(values, (list, tuple, str, range)):
                    raise self._error(node.token, "'each' needs a list, text, range, or Stream")
                self._check_collection_size(values, node.token)
                iterator = iter(values)
            result = None
            for value in iterator:
                if not is_stream:
                    self._tick(node.token)
                scope = Environment(environment)
                scope.define(node.value, value)
                try:
                    result = self._execute_block(children[1], scope)
                except _ContinueSignal:
                    continue
                except _BreakSignal:
                    break
            return result
        elif node.kind == "while":
            result = None
            while self._truthy(self._evaluate(children[0], environment)):
                self._tick(node.token)
                try:
                    result = self._execute_block(children[1], environment)
                except _ContinueSignal:
                    continue
                except _BreakSignal:
                    break
            return result
        elif node.kind == "expression":
            return self._evaluate(children[0], environment)
        elif node.kind == "block":
            return self._execute_block(node, environment)
        else:
            raise self._error(node.token, f"unknown statement kind '{node.kind}'")
        return None
    def _evaluate(self, node: Node, environment: Environment) -> Any:
        self._current_environment = environment
        self._active_span = node.span
        self._tick(node.token)
        children = node.children or []
        if node.kind == "literal":
            return node.value
        if node.kind == "name":
            return environment.get(node.value)
        if node.kind == "list":
            if len(children) > self.max_collection_items:
                raise self._error(
                    node.token,
                    f"collection item limit ({self.max_collection_items}) exceeded",
                )
            return self.memory.track([self._evaluate(item, environment) for item in children])
        if node.kind == "map":
            item_count = len(children) // 2
            if item_count > self.max_collection_items:
                raise self._error(
                    node.token,
                    f"collection item limit ({self.max_collection_items}) exceeded",
                )
            result: dict[Any, Any] = {}
            for offset in range(0, len(children), 2):
                key = self._evaluate(children[offset], environment)
                value = self._evaluate(children[offset + 1], environment)
                try:
                    result[key] = value
                except TypeError as error:
                    raise self._error(node.token, f"dictionary key is not hashable: {error}") from error
            return self.memory.track(result)
        if node.kind == "index":
            collection = self._evaluate(children[0], environment)
            index = self._evaluate(children[1], environment)
            try:
                if isinstance(collection, dict):
                    return collection[index]
                if isinstance(index, bool) or not isinstance(index, int):
                    raise TypeError("sequence indexes must be whole numbers")
                return collection[index]
            except (IndexError, KeyError, TypeError) as error:
                raise self._error(node.token, f"cannot read this index: {error}") from error
        if node.kind == "unary":
            if node.value == ":++":
                target = children[0]
                if target.kind != "name":
                    raise self._error(node.token, "':++' expects a mutable variable name")
                current = environment.get(target.value)
                if not self._is_number(current):
                    raise self._error(node.token, "':++' expects a numeric variable")
                incremented = current + 1
                if isinstance(incremented, float) and not math.isfinite(incremented):
                    raise self._error(node.token, "':++' produced a non-finite number")
                environment.change(target.value, incremented)
                return incremented
            value = self._evaluate(children[0], environment)
            return self._unary(node.value, value, node.token)
        if node.kind == "call":
            callee = self._evaluate(children[0], environment)
            arguments = [self._evaluate(arg, environment) for arg in children[1:]]
            return self._call(callee, arguments, node.token)
        if node.kind == "binary":
            operator = node.value
            left = self._evaluate(children[0], environment)
            if operator == "AND":
                return self._evaluate(children[1], environment) if self._truthy(left) else left
            if operator == "OR":
                return left if self._truthy(left) else self._evaluate(children[1], environment)
            if operator == "??":
                return left if left is not None else self._evaluate(children[1], environment)
            if operator == "::":
                right = children[1]
                if right.kind == "call":
                    callee = self._evaluate(right.children[0], environment)
                    arguments = [self._evaluate(arg, environment) for arg in right.children[1:]]
                else:
                    callee, arguments = self._evaluate(right, environment), []
                return self._call(callee, [left, *arguments], node.token)
            right = self._evaluate(children[1], environment)
            return self._binary(operator, left, right, node.token)
        raise self._error(node.token, f"unknown expression kind '{node.kind}'")

    def _unary(self, operator: str, value: Any, token: Token) -> Any:
        if operator == "NOT":
            return not self._truthy(value)
        if operator == "-" and self._is_number(value):
            if isinstance(value, FixedInteger):
                if value.type_name.startswith("u"):
                    raise self._error(token, f"unary '-' is not valid for {value.type_name}")
                result = -int(value)
                if not fixed_integer_fits(result, value.type_name):
                    raise self._error(token, f"unary '-' overflows {value.type_name}")
                return FixedInteger(result, value.type_name)
            return -value
        raise self._error(token, "unary '-' expects a number")

    def _binary(self, operator: str, left: Any, right: Any, token: Token) -> Any:
        left_fixed = left.type_name if isinstance(left, FixedInteger) else None
        right_fixed = right.type_name if isinstance(right, FixedInteger) else None
        fixed_type = left_fixed or right_fixed
        if fixed_type is not None:
            if left_fixed is not None and right_fixed is not None and left_fixed != right_fixed:
                raise self._error(token, f"fixed-width operation requires matching types, got {left_fixed} and {right_fixed}")
            if left_fixed is None:
                if not fixed_integer_fits(left, fixed_type):
                    raise self._error(token, f"left operand is outside the {fixed_type} range")
                left = FixedInteger(left, fixed_type)
            if right_fixed is None:
                if not fixed_integer_fits(right, fixed_type):
                    raise self._error(token, f"right operand is outside the {fixed_type} range")
                right = FixedInteger(right, fixed_type)
        if operator == "==":
            return self._equal(left, right)
        if operator == "!=":
            return not self._equal(left, right)
        if operator == "IN":
            if isinstance(right, (list, tuple, str, range, dict)):
                try:
                    return left in right
                except TypeError as error:
                    raise self._error(token, f"membership check failed: {error}") from error
            raise self._error(token, "'in' expects a list, map, text, or range on the right")
        if operator == "++":
            if isinstance(left, str) and isinstance(right, str):
                if len(left) + len(right) > self.max_text_length:
                    raise self._error(
                        token,
                        f"text length limit ({self.max_text_length}) exceeded",
                    )
                return left + right
            raise self._error(token, "'++' joins text values; convert other values with text()")
        if operator == "++:":
            if not isinstance(left, list) or not isinstance(right, list):
                raise self._error(token, "'++:' concatenates two lists")
            if len(left) + len(right) > self.max_collection_items:
                raise self._error(
                    token,
                    f"collection item limit ({self.max_collection_items}) exceeded",
                )
            return [*left, *right]
        if operator in {"<", "<=", ">", ">="}:
            compatible = (
                self._is_number(left) and self._is_number(right)
            ) or (type(left) is str and type(right) is str)
            if not compatible:
                raise self._error(token, f"'{operator}' needs two numbers or two text values")
            return {
                "<": left < right, "<=": left <= right,
                ">": left > right, ">=": left >= right,
            }[operator]
        if operator in {"+", "-", "*", "/", "//", "%", "**"}:
            if not (self._is_number(left) and self._is_number(right)):
                raise self._error(token, f"'{operator}' needs two numbers")
            if operator in {"/", "//", "%"} and right == 0:
                raise self._error(token, "division by zero")
            if fixed_type is not None and operator == "**":
                exponent = int(right)
                if exponent < 0:
                    raise self._error(token, f"negative exponent is not supported for {fixed_type}")
                base = int(left)
                result = 1
                remaining = exponent
                while remaining:
                    if remaining & 1:
                        result *= base
                        if not fixed_integer_fits(result, fixed_type):
                            raise self._error(token, f"numeric result overflows {fixed_type}")
                    remaining >>= 1
                    if remaining:
                        base *= base
                        if not fixed_integer_fits(base, fixed_type):
                            raise self._error(token, f"numeric result overflows {fixed_type}")
                return FixedInteger(result, fixed_type)
            try:
                result = {
                    "+": lambda: left + right,
                    "-": lambda: left - right,
                    "*": lambda: left * right,
                    "/": lambda: left / right,
                    "//": lambda: left // right,
                    "%": lambda: left % right,
                    "**": lambda: left ** right,
                }[operator]()
            except (ArithmeticError, ValueError, TypeError) as error:
                raise self._error(token, f"numeric operation failed: {error}") from error
            if not isinstance(result, (int, float)) or isinstance(result, bool):
                raise self._error(token, "numeric operations must produce real numbers")
            if isinstance(result, float) and not math.isfinite(result):
                raise self._error(token, "numeric result is not finite")
            if fixed_type is not None and operator != "/" and not isinstance(result, float):
                if not fixed_integer_fits(result, fixed_type):
                    minimum, _maximum = fixed_integer_bounds(fixed_type)
                    direction = "underflows" if result < minimum else "overflows"
                    raise self._error(token, f"numeric result {direction} {fixed_type}")
                return FixedInteger(result, fixed_type)
            return result
        raise self._error(token, f"unknown operator '{operator}'")

    def _call(self, callee: Any, arguments: list[Any], token: Token) -> Any:
        if isinstance(callee, FunctionAdapter):
            if callee.kind == "partial":
                return self._call(callee.function, [*callee.bound, *arguments], token)
            if callee.kind in {"compose", "pipe"}:
                functions = callee.functions
                if not functions:
                    return arguments[0] if len(arguments) == 1 else arguments
                order = reversed(functions) if callee.kind == "compose" else functions
                value = arguments
                for index, function in enumerate(order):
                    value = self._call(function, value if index == 0 else [value], token)
                return value
            if callee.kind == "curry":
                combined = (*callee.bound, *arguments)
                if len(combined) < (callee.arity or 0):
                    return FunctionAdapter("curry", function=callee.function, bound=combined, arity=callee.arity)
                if len(combined) != callee.arity:
                    raise self._error(token, f"curried function expects {callee.arity} total arguments, got {len(combined)}")
                return self._call(callee.function, list(combined), token)
            if callee.kind == "memo":
                try:
                    key = tuple(_freeze_memo_value(item) for item in arguments)
                except TypeError as error:
                    raise self._error(token, str(error)) from error
                now = time.monotonic()
                cached = callee.cache.get(key)
                if cached is not None:
                    expires, value = cached
                    if expires is None or expires > now:
                        return value
                    callee.cache.pop(key, None)
                value = self._call(callee.function, arguments, token)
                if len(callee.cache) >= callee.max_entries:
                    callee.cache.pop(next(iter(callee.cache)))
                expires = None if callee.ttl_seconds is None else now + callee.ttl_seconds
                callee.cache[key] = (expires, value)
                return value
            raise self._error(token, f"unknown function adapter '{callee.kind}'")
        if isinstance(callee, Builtin):
            valid = len(arguments) >= callee.minimum and (
                callee.maximum is None or len(arguments) <= callee.maximum
            )
            if not valid:
                expected = (
                    str(callee.minimum) if callee.minimum == callee.maximum
                    else f"at least {callee.minimum}" if callee.maximum is None
                    else f"{callee.minimum}..{callee.maximum}"
                )
                raise self._error(token, f"{callee.name}() expects {expected} arguments, got {len(arguments)}")
            try:
                return self.memory.track(callee.callback(*arguments))
            except ReaperRuntimeError:
                raise
            except (TypeError, ValueError, OverflowError) as error:
                raise self._error(token, f"{callee.name}(): {error}") from error
        if isinstance(callee, NativeFunction):
            try:
                return self.memory.track(callee(*arguments))
            except (TypeError, ValueError, OSError, RuntimeError) as error:
                raise self._error(token, f"native call {callee.symbol} failed: {error}") from error
        if getattr(callee, "__reaper_bytecode__", False):
            if self._active_vm is None:
                raise self._error(token, "bytecode function called outside the virtual machine")
            return self.memory.track(self._active_vm.call_function(callee, arguments, token))
        if isinstance(callee, UserFunction):
            if len(arguments) != len(callee.parameters):
                raise self._error(
                    token, f"{callee.name}() expects {len(callee.parameters)} arguments, got {len(arguments)}"
                )
            if self.call_depth >= self.max_call_depth:
                raise self._error(token, f"call-depth limit ({self.max_call_depth}) exceeded")
            local = Environment(callee.closure)
            for name, value in zip(callee.parameters, arguments):
                local.define(name, value)
            self.call_depth += 1
            self.call_stack.append(callee.name)
            try:
                try:
                    return self.memory.track(self._execute_block(callee.body, local, create_scope=False))
                except _ReturnSignal as signal:
                    return self.memory.track(signal.value)
                except _BreakSignal as signal:
                    raise self._error(token, "break cannot cross a function boundary") from signal
                except _ContinueSignal as signal:
                    raise self._error(token, "continue cannot cross a function boundary") from signal
            finally:
                self.call_stack.pop()
                self.call_depth -= 1
        raise self._error(token, "this value cannot be called")

    def _install_builtins(self) -> None:
        def register(name: str, callback: Callable[..., Any], minimum: int, maximum: int | None = None) -> None:
            self.globals.define(name, Builtin(name, callback, minimum, maximum))

        def sequence(value: Any) -> Any:
            if not isinstance(value, (list, tuple, str, range)):
                raise TypeError("expected a list, text, or range")
            try:
                size = len(value)
            except OverflowError as error:
                raise ValueError("collection length exceeds interpreter limits") from error
            if size > self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            return value

        def push(values: Any, item: Any) -> list[Any]:
            values = sequence(values)
            if len(values) >= self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            return [*values, item]

        def concat(*values: Any) -> Any:
            if not values:
                return ""
            if all(isinstance(value, str) for value in values):
                total = sum(len(value) for value in values)
                if total > self.max_text_length:
                    raise ValueError(f"text length limit ({self.max_text_length}) exceeded")
                return "".join(values)
            if all(isinstance(value, (list, tuple, range)) for value in values):
                checked = [sequence(value) for value in values]
                total = sum(len(value) for value in checked)
                if total > self.max_collection_items:
                    raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
                return [item for value in checked for item in value]
            raise TypeError("concat() expects only text values or only sequences")

        def join(separator: str, values: Any) -> str:
            if not isinstance(separator, str):
                raise TypeError("join() separator must be text")
            values = sequence(values)
            if not isinstance(values, (list, tuple, range)) or any(not isinstance(item, str) for item in values):
                raise TypeError("join() expects a sequence containing only text values")
            result = separator.join(values)
            if len(result) > self.max_text_length:
                raise ValueError(f"text length limit ({self.max_text_length}) exceeded")
            return result

        def extend(values: Any, additions: Any) -> list[Any]:
            values = sequence(values)
            additions = sequence(additions)
            total = len(values) + len(additions)
            if total > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            return [*values, *additions]

        def bounded_range(*arguments: int) -> range:
            return sequence(self._range(*arguments))

        def bounded_size(value: Any) -> int:
            if not isinstance(value, (str, list, tuple, dict, range, MemoryBuffer, MemoryView)):
                raise TypeError("expected text, list, map, range, memory buffer, or view")
            try:
                size = len(value)
            except OverflowError as error:
                raise ValueError("collection length exceeds interpreter limits") from error
            if size > self.max_collection_items:
                raise ValueError(                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            return size

        def record_fields(value: Any) -> dict[str, Any]:
            if isinstance(value, dict):
                return value
            try:
                fields = object.__getattribute__(value, "__dict__")
            except (AttributeError, TypeError) as error:
                raise TypeError("expected a map or an object with instance fields") from error
            if not isinstance(fields, dict):
                raise TypeError("record instance fields must be a map")
            return fields

        def is_record(value: Any) -> bool:
            if isinstance(value, dict):
                return True
            try:
                fields = object.__getattribute__(value, "__dict__")
            except (AttributeError, TypeError):
                return False
            return isinstance(fields, dict)

        def map_has_key(value: Any, key: Any) -> bool:
            if not isinstance(key, str):
                raise TypeError("has_key() key must be text")
            return key in record_fields(value)

        def map_get(value: Any, key: Any, default: Any = None) -> Any:
            if not isinstance(key, str):
                raise TypeError("get() key must be text")
            return record_fields(value).get(key, default)

        def value_kind(value: Any) -> str:
            return "map" if is_record(value) else self._kind(value)

        def to_integer(value: Any, fallback: Any = None) -> int:
            try:
                if isinstance(value, bool):
                    raise TypeError("booleans are not integers")
                if isinstance(value, int):
                    return value
                if isinstance(value, float):
                    if not math.isfinite(value) or not value.is_integer():
                        raise ValueError("number must be a finite whole number")
                    return int(value)
                if isinstance(value, str):
                    source = value.strip()
                    digits = source[1:] if source[:1] in {"+", "-"} else source
                    if not digits or not digits.isascii() or not digits.isdigit():
                        raise ValueError("text must contain a whole decimal number")
                    return int(source, 10)
                raise TypeError("expected a whole number or decimal integer text")
            except (TypeError, ValueError, OverflowError):
                if fallback is not None:
                    return to_integer(fallback)
                raise

        def integer(value: Any, label: str) -> int:
            if isinstance(value, bool) or not isinstance(value, int):
                raise TypeError(f"{label} must be a whole number")
            return value

        def euclidean_divmod(dividend: Any, divisor: Any) -> list[int]:
            dividend = integer(dividend, "dividend")
            divisor = integer(divisor, "divisor")
            if divisor == 0:
                raise ValueError("division by zero")
            quotient, remainder = divmod(dividend, abs(divisor))
            if divisor < 0:
                quotient = -quotient
            return [quotient, remainder]

        def partition(values: Any, count: Any) -> list[Any]:
            values = sequence(values)
            count = integer(count, "partition count")
            if count < 1:
                raise ValueError("partition count must be positive")
            if count > self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            total = len(values)
            base, extra = divmod(total, count)
            result: list[Any] = []
            offset = 0
            for index in range(count):
                width = base + (1 if index < extra else 0)
                piece = values[offset:offset + width]
                result.append(piece if isinstance(values, str) else list(piece))
                offset += width
            return result

        def distribute(total: Any, count: Any) -> list[int]:
            total = integer(total, "total")
            count = integer(count, "distribution count")
            if count < 1:
                raise ValueError("distribution count must be positive")
            if count > self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            quotient, remainder = euclidean_divmod(total, count)
            return [
                quotient + (1 if index < remainder else 0)
                for index in range(count)
            ]

        def proportional_split(total: Any, weights: Any) -> list[int]:
            total = integer(total, "total")
            if total < 0:
                raise ValueError("proportional total cannot be negative")
            weights = sequence(weights)
            if isinstance(weights, str) or not weights:
                raise TypeError("weights must be a non-empty list of whole numbers")
            normalized = [integer(weight, "weight") for weight in weights]
            if any(weight < 0 for weight in normalized):
                raise ValueError("weights must be non-negative")
            weight_sum = sum(normalized)
            if weight_sum == 0:
                raise ValueError("at least one weight must be positive")
            products = [total * weight for weight in normalized]
            allocations = [product // weight_sum for product in products]
            remainders = [product % weight_sum for product in products]
            undistributed = total - sum(allocations)
            priority = sorted(
                range(len(normalized)),
                key=lambda index: (-remainders[index], index),
            )
            for index in priority[:undistributed]:
                allocations[index] += 1
            return allocations

        def callback(value: Any) -> None:
            if not isinstance(value, (UserFunction, Builtin, NativeFunction, FunctionAdapter)) and not getattr(value, "__reaper_bytecode__", False):
                raise TypeError("expected a Reaper function")

        def iterate(seed: Any, steps: Any, function: Any) -> list[Any]:
            callback(function)
            if isinstance(steps, bool) or not isinstance(steps, int) or steps < 0:
                raise ValueError("iterate steps must be a non-negative whole number")
            if steps + 1 > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            token = Token("BUILTIN", "iterate", 1, 1)
            history = [seed]
            value = seed
            for _ in range(steps):
                self._tick(token)
                value = self._call(function, [value], token)
                history.append(value)
            return history

        stream_token = Token("BUILTIN", "stream", 1, 1)
        map_token = Token("BUILTIN", "map", 1, 1)
        filter_token = Token("BUILTIN", "filter", 1, 1)
        fold_token = Token("BUILTIN", "fold", 1, 1)
        map_alter_token = Token("BUILTIN", "map_alter", 1, 1)
        result_token = Token("BUILTIN", "Result", 1, 1)

        def make_stream(values: Any) -> StreamValue:
            if isinstance(values, StreamValue):
                return values
            return StreamValue(
                values,
                max_items=self.max_collection_items,
                on_step=lambda: self._tick(stream_token),
            )

        def map_values(values: Any, function: Any) -> Any:
            callback(function)
            if isinstance(values, StreamValue):
                return values.map(
                    lambda item: self._call(function, [item], map_token)
                )
            return self._map(sequence(values), callback, function)

        def filter_values(values: Any, function: Any) -> Any:
            callback(function)
            if isinstance(values, StreamValue):
                return values.filter(
                    lambda item: self._truthy(
                        self._call(function, [item], filter_token)
                    )
                )
            return self._keep(sequence(values), callback, function)

        def fold_values(values: Any, initial: Any, function: Any) -> Any:
            callback(function)
            if not isinstance(values, StreamValue):
                return self._fold(sequence(values), initial, callback, function)
            result = initial
            for item in values.iter_fused():
                result = self._call(function, [result, item], fold_token)
            return result

        def to_int_value(value: Any) -> int:
            if isinstance(value, bool):
                raise TypeError("booleans are not integers")
            if isinstance(value, int):
                return value
            if not isinstance(value, str):
                raise TypeError("expected text or a whole number")
            normalized = value.strip()
            digits = normalized[1:] if normalized[:1] in {"+", "-"} else normalized
            if not digits or any(character < "0" or character > "9" for character in digits):
                raise ValueError("expected ASCII decimal digits")
            return int(normalized, 10)

        def to_float_value(value: Any) -> float:
            if isinstance(value, bool):
                raise TypeError("booleans are not numbers")
            if not isinstance(value, (int, float, str)):
                raise TypeError("expected text or a number")
            normalized = value.strip() if isinstance(value, str) else value
            if isinstance(normalized, str) and not re.fullmatch(
                r"[+-]?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:[eE][+-]?[0-9]+)?",
                normalized,
            ):
                raise ValueError("expected a decimal number")
            try:
                result = float(normalized)
            except (TypeError, ValueError, OverflowError) as error:
                raise ValueError("expected a decimal number") from error
            if not math.isfinite(result):
                raise ValueError("number must be finite")
            return result

        def is_finite_value(value: Any) -> bool:
            if isinstance(value, bool) or not isinstance(value, (int, float)):
                return False
            return True if isinstance(value, int) else math.isfinite(value)

        def parse_result(parser: Callable[[Any], Any], value: Any) -> ResultValue[Any, str]:
            try:
                return ResultValue.ok(parser(value))
            except (TypeError, ValueError, OverflowError) as error:
                return ResultValue.err(str(error))

        def parse_rfc3339_value(value: Any) -> datetime:
            value = self._require_text(value).strip()
            pattern = (
                r"^[0-9]{4}-[0-9]{2}-[0-9]{2}[Tt]"
                r"[0-9]{2}:[0-9]{2}:[0-9]{2}"
                r"(?:\.[0-9]+)?(?:[Zz]|[+-][0-9]{2}:[0-9]{2})$"
            )
            if not re.fullmatch(pattern, value):
                raise ValueError("expected an RFC 3339 timestamp with an explicit timezone")
            fraction = re.search(r"\\.([0-9]+)(?:[Zz]|[+-][0-9]{2}:[0-9]{2})$", value)
            if fraction is not None and len(fraction.group(1)) > 6:
                raise ValueError("fractional seconds exceed datetime precision (6 digits)")
            normalized = value[:-1] + "+00:00" if value[-1:] in {"Z", "z"} else value
            try:
                parsed = datetime.fromisoformat(normalized)
            except ValueError as error:
                raise ValueError("invalid RFC 3339 calendar date or time") from error
            if parsed.tzinfo is None or parsed.utcoffset() is None:
                raise ValueError("RFC 3339 timestamps must include a timezone")
            return parsed

        def require_result(value: Any) -> ResultValue[Any, Any]:
            if not isinstance(value, ResultValue):
                raise TypeError("expected Result<T, E>")
            return value

        def result_map_ok(value: Any, function: Any) -> ResultValue[Any, Any]:
            result = require_result(value)
            callback(function)
            if result.is_err:
                return result
            return ResultValue.ok(
                self._call(function, [result.value], result_token)
            )

        def result_map_err(value: Any, function: Any) -> ResultValue[Any, Any]:
            result = require_result(value)
            callback(function)
            if result.is_ok:
                return result
            return ResultValue.err(
                self._call(function, [result.error], result_token)
            )

        def zip3_ok(first: Any, second: Any, third: Any) -> ResultValue[Any, Any]:
            results = (require_result(first), require_result(second), require_result(third))
            for result in results:
                if result.is_err:
                    return result
            return ResultValue.ok(tuple(result.value for result in results))

        def zip2_ok(first: Any, second: Any) -> ResultValue[Any, Any]:
            results = (require_result(first), require_result(second))
            for result in results:
                if result.is_err:
                    return result
            return ResultValue.ok(tuple(result.value for result in results))

        def map_new() -> dict[Any, Any]:
            return {}

        def map_alter(mapping: Any, key: Any, function: Any) -> dict[Any, Any]:
            if not isinstance(mapping, dict):
                raise TypeError("map_alter() expects a map")
            try:
                present = key in mapping
            except TypeError as error:
                raise TypeError("map_alter() key must be hashable") from error
            callback(function)
            if not present and len(mapping) >= self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            current = mapping.get(key)
            updated = self._call(function, [present, current], map_alter_token)
            # Commit only after the callback succeeds, so a failed update
            # leaves the original map unchanged.
            mapping[key] = updated
            return mapping

        def map_values_transform(mapping: Any, function: Any) -> dict[Any, Any]:
            if not isinstance(mapping, dict):
                raise TypeError("map_values() expects a map")
            callback(function)
            return {
                key: self._call(function, [value], map_alter_token)
                for key, value in mapping.items()
            }

        def split_limit(value: Any, separator: Any, max_splits: Any) -> list[str]:
            value = self._require_text(value)
            separator = self._require_text(separator)
            if not separator:
                raise ValueError("split separator cannot be empty")
            if isinstance(max_splits, bool) or not isinstance(max_splits, int) or max_splits < 0:
                raise ValueError("max_splits must be a non-negative whole number")
            if max_splits >= self.max_collection_items:
                raise ValueError(
                    f"max_splits must be below the collection item limit ({self.max_collection_items})"
                )
            result = value.split(separator, max_splits)
            if len(result) > self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            return result

        def max_or(values: Any, fallback: Any) -> Any:
            values = sequence(values)
            return max(values) if values else fallback

        def analysis_empty() -> dict[str, Any]:
            return {
                "total_lines": 0,
                "valid_lines": 0,
                "malformed_lines": 0,
                "server_error_lines": 0,
                "malformed_by_reason": {},
                "by_service": {},
            }

        register("divmod_euclidean", euclidean_divmod, 2, 2)
        register("euclidean_divmod", euclidean_divmod, 2, 2)
        register("quotient", lambda dividend, divisor: euclidean_divmod(dividend, divisor)[0], 2, 2)
        register("remainder", lambda dividend, divisor: euclidean_divmod(dividend, divisor)[1], 2, 2)
        register("is_divisible", lambda dividend, divisor: euclidean_divmod(dividend, divisor)[1] == 0, 2, 2)
        register("partition", partition, 2, 2)
        register("distribute", distribute, 2, 2)
        register("proportional_split", proportional_split, 2, 2)
        register("size", bounded_size, 1, 1)
        register("len", bounded_size, 1, 1)
        register("text", self._display, 1, 1)
        register("to_str", self._display, 1, 1)
        register("number", self._to_number, 1, 1)
        register("to_int", to_integer, 1, 2)
        register("has_key", map_has_key, 2, 2)
        register("get", map_get, 2, 3)
        register("kind", value_kind, 1, 1)
        register("range", bounded_range, 1, 3)
        register("push", push, 2, 2)
        register("concat", concat, 0, None)
        register("join", join, 2, 2)
        register("extend", extend, 2, 2)
        register("first", lambda values: _first(sequence(values)), 1, 1)
        register("rest", lambda values: sequence(values)[1:], 1, 1)
        register("sum", lambda values: _sum(sequence(values)), 1, 1)
        register("sorted", lambda values, *options: self._sorted(sequence(values), callback, *options), 1, 3)
        register("sort_by", lambda values, fn, *direction: self._sort_by(sequence(values), callback, fn, direction[0] if direction else "asc"), 2, 3)
        register("stream", make_stream, 1, 1)
        register("map", map_values, 2, 2)
        register("keep", filter_values, 2, 2)
        register("filter", filter_values, 2, 2)
        register("fold", fold_values, 3, 3)
        register("reduce", fold_values, 3, 3)
        register("map_new", map_new, 0, 0)
        register("map_alter", map_alter, 3, 3)
        register("map_values", map_values_transform, 2, 2)
        register("split_limit", split_limit, 3, 3)
        register("is_finite", is_finite_value, 1, 1)
        register("to_int", to_int_value, 1, 1)
        register("to_float", to_float_value, 1, 1)
        register("try_int", lambda value: parse_result(to_int_value, value), 1, 1)
        register("try_float", lambda value: parse_result(to_float_value, value), 1, 1)
        register("parse_rfc3339", parse_rfc3339_value, 1, 1)
        register("try_rfc3339", lambda value: parse_result(parse_rfc3339_value, value), 1, 1)
        register("ok", ResultValue.ok, 1, 1)
        register("err", ResultValue.err, 1, 1)
        register("map_ok", result_map_ok, 2, 2)
        register("map_err", result_map_err, 2, 2)
        register("zip_ok", zip2_ok, 2, 2)
        register("zip3_ok", zip3_ok, 3, 3)
        register("result_is_ok", lambda value: require_result(value).is_ok, 1, 1)
        register("result_is_err", lambda value: require_result(value).is_err, 1, 1)
        register("result_value", lambda value: require_result(value).value, 1, 1)
        register("result_error", lambda value: require_result(value).error, 1, 1)
        register("max_or", max_or, 2, 2)
        register("analysis_empty", analysis_empty, 0, 0)
        register("chunk", lambda values, width: self._chunk(sequence(values), width), 2, 2)
        register("take", lambda values, count: self._take(sequence(values), count), 2, 2)
        register("drop", lambda values, count: self._drop(sequence(values), count), 2, 2)
        register("flatten", lambda values: self._flatten(sequence(values)), 1, 1)
        register("reverse", lambda values: values[::-1] if isinstance(values, str) else list(reversed(sequence(values))), 1, 1)
        register("unique", lambda values: self._unique(sequence(values)), 1, 1)
        register("split", self._split_text, 2, 2)
        register("join", self._join_text, 2, 2)
        register("trim", lambda value: self._require_text(value).strip(), 1, 1)
        register("lower", lambda value: self._require_text(value).lower(), 1, 1)
        register("upper", lambda value: self._require_text(value).upper(), 1, 1)
        register("replace", self._replace_text, 3, 4)
        register("contains", self._contains, 2, 2)
        register("starts_with", self._starts_with, 2, 2)
        register("ends_with", self._ends_with, 2, 2)
        register("say", lambda *values: self.output(" ".join(self._display(v) for v in values)), 1, None)
        register("ask", lambda prompt: input(self._display(prompt)), 1, 1)
        register("assert", self._assert, 1, 2)
        register("token_catalog", lambda *group: token_catalog(group[0] if group else None), 0, 1)
        register("token_info", token_info, 1, 1)
        register("token_is_reserved", token_is_reserved, 1, 1)
        register("all", lambda values, fn: predicate_scan(values, fn, "all"), 2, 2)
        register("any", lambda values, fn: predicate_scan(values, fn, "any"), 2, 2)
        register("none", lambda values, fn: predicate_scan(values, fn, "none"), 2, 2)
        register("count", lambda values, fn: predicate_scan(values, fn, "count"), 2, 2)
        register("find", lambda values, fn: predicate_scan(values, fn, "find"), 2, 2)
        register("find_index", lambda values, fn: predicate_scan(values, fn, "find_index"), 2, 2)
        register("take_while", take_while, 2, 2)
        register("drop_while", drop_while, 2, 2)
        register("enumerate", enumerate_values, 1, 2)
        register("zip", zip_values, 2, 2)
        register("scan", scan_values, 3, 3)
        register("window", window_values, 2, 3)

        def script_directory() -> Path:
            if self.filename.startswith("<") and self.filename.endswith(">"):
                return Path.cwd()
            return Path(self.filename).resolve().parent

        def path_text(value: Any, label: str = "path") -> str:
            if not isinstance(value, str) or not value or "\x00" in value:
                raise TypeError(f"{label} must be non-empty text without NUL")
            if len(value) > 4096:
                raise ValueError(f"{label} exceeds 4096 characters")
            return value

        def resolve_path(value: Any) -> Path:
            raw = Path(path_text(value)).expanduser()
            target = raw if raw.is_absolute() else script_directory() / raw
            return target.resolve()

        def path_join(*parts: Any) -> str:
            if not parts:
                raise ValueError("path_join expects at least one path component")
            normalized = [path_text(part, "path component") for part in parts]
            result = str(Path(normalized[0]).joinpath(*normalized[1:]))
            if len(result) > 4096:
                raise ValueError("joined path exceeds 4096 characters")
            return result

        def path_name(value: Any) -> str:
            return resolve_path(value).name

        def path_stem(value: Any) -> str:
            return resolve_path(value).stem

        def path_suffix(value: Any) -> str:
            return resolve_path(value).suffix

        def path_exists(value: Any) -> bool:
            return resolve_path(value).exists()

        def path_is_file(value: Any) -> bool:
            return resolve_path(value).is_file()

        def path_is_dir(value: Any) -> bool:
            return resolve_path(value).is_dir()

        def open_file(path: Any, mode: Any = "r") -> ResourceHandle:
            if not isinstance(path, str) or not isinstance(mode, str):
                raise TypeError("file_open expects text path and mode")
            return self.resources.open_text(path, mode, script_directory())

        def with_file(path: Any, mode: Any, function: Any) -> Any:
            callback(function)
            handle = open_file(path, mode)
            try:
                return self._call(function, [handle], Token("BUILTIN", "with_file", 1, 1))
            finally:
                self.resources.close(handle)

        def ffi_open(path: Any) -> CAbiLibrary:
            if not self.allow_native_ffi:
                raise ValueError("native FFI is disabled; run with --allow-native-ffi")
            if not isinstance(path, str):
                raise TypeError("ffi_open expects a native library path")
            library = CAbiLibrary(path)
            self._ffi_libraries.append(library)
            return library

        def ffi_bind(library: Any, symbol: Any, result_type: Any, argument_types: Any = "") -> NativeFunction:
            if not isinstance(library, CAbiLibrary):
                raise TypeError("ffi_bind expects a library returned by ffi_open")
            if not all(isinstance(value, str) for value in (symbol, result_type, argument_types)):
                raise TypeError("ffi_bind symbol and type signatures must be text")
            return library.bind(symbol, result_type, argument_types)

        def pytyliki_open(path: Any) -> PytylikiBridge:
            if not self.allow_native_ffi:
                raise ValueError("native FFI is disabled; run with --allow-native-ffi")
            if not isinstance(path, str):
                raise TypeError("pytyliki_open expects a native library path")
            bridge = PytylikiBridge(path)
            self._ffi_libraries.append(bridge)
            return bridge

        def ffi_close(library: Any) -> None:
            if not isinstance(library, (CAbiLibrary, PytylikiBridge)):
                raise TypeError("ffi_close expects a handle returned by ffi_open or pytyliki_open")
            library.close()

        register("absolute_path", lambda value: str(resolve_path(value)), 1, 1)
        register("path_join", path_join, 1, None)
        register("path_name", path_name, 1, 1)
        register("path_stem", path_stem, 1, 1)
        register("path_suffix", path_suffix, 1, 1)
        register("path_exists", path_exists, 1, 1)
        register("path_is_file", path_is_file, 1, 1)
        register("path_is_dir", path_is_dir, 1, 1)
        register("file_open", open_file, 1, 2)
        register("file_read", self.resources.read, 1, 1)
        register("file_write", self.resources.write, 2, 2)
        register("file_close", self.resources.close, 1, 1)
        register("with_file", with_file, 3, 3)
        register("resource_stats", self.resources.stats, 0, 0)
        register("heap_stats", self.memory.stats, 0, 0)
        register("heap_collect", lambda: self.memory.collect(self._memory_roots()), 0, 0)
        register("region_begin", self.memory.begin_region, 0, 0)
        register("region_end", lambda token: self.memory.end_region(token, self._memory_roots()), 1, 1)

        def capsule_storage() -> CapsuleStore:
            if self.capsules is None:
                raise ReaperRuntimeError(
                    "capsule persistence is disabled; pass capsule_root=... to Interpreter"
                )
            return self.capsules

        def capsule_checkpoint(capsule_id: Any, payload: Any) -> dict[str, Any]:
            return capsule_storage().save(capsule_id, payload).to_dict()

        def capsule_restore(capsule_id: Any) -> Any:
            return capsule_storage().load(capsule_id).payload

        register("capsule_checkpoint", capsule_checkpoint, 2, 2)
        register("capsule_save", capsule_checkpoint, 2, 2)
        register("capsule_restore", capsule_restore, 1, 1)
        register("capsule_load", capsule_restore, 1, 1)
        register("capsule_verify", lambda capsule_id: capsule_storage().verify(capsule_id), 1, 1)
        register("capsule_list", lambda: capsule_storage().list_capsules(), 0, 0)
        register("ffi_open", ffi_open, 1, 1)
        register("ffi_bind", ffi_bind, 3, 4)
        register("ffi_close", ffi_close, 1, 1)
        register("pytyliki_open", pytyliki_open, 1, 1)
        register("pytyliki_cpu_profile", lambda bridge: self._require_pytyliki(bridge).cpu_profile(), 1, 1)
        register("pytyliki_benchmark", lambda bridge, count: self._require_pytyliki(bridge).benchmark(count), 2, 2)
        register("pytyliki_analyze_file", lambda bridge, path: self._require_pytyliki(bridge).analyze_file(path), 2, 2)
        register("pytyliki_write_json", lambda bridge, path: self._require_pytyliki(bridge).write_json(path), 2, 2)
        register("embedded_targets", embedded.embedded_targets, 0, 0)
        register("embedded_profile", embedded.embedded_profile, 1, 1)
        register("embedded_toolchain", embedded.embedded_toolchain, 1, 1)
        register("embedded_inspect", embedded.embedded_inspect, 1, 1)
        register("embedded_build_plan", embedded.embedded_build_plan, 2, 3)

        def pytyliki_embedded_targets(path: Any) -> list[dict[str, Any]]:
            if not self.allow_native_ffi:
                raise ValueError("native FFI is disabled; run with --allow-native-ffi")
            if not isinstance(path, str):
                raise TypeError("pytyliki_embedded_targets expects an explicit library path")
            return pytyliki_native.pytyliki_embedded_targets(path)

        def pytyliki_embedded_inspect(source: Any, path: Any) -> dict[str, Any]:
            if not self.allow_native_ffi:
                raise ValueError("native FFI is disabled; run with --allow-native-ffi")
            if not isinstance(source, str) or not isinstance(path, str):
                raise TypeError("pytyliki_embedded_inspect expects source text and an explicit library path")
            return pytyliki_native.pytyliki_embedded_inspect(source, path)

        register("pytyliki_embedded_targets", pytyliki_embedded_targets, 1, 1)
        register("pytyliki_embedded_inspect", pytyliki_embedded_inspect, 2, 2)

        def pytyliki_plugin_catalog(path: Any) -> list[dict[str, Any]]:
            if not self.allow_native_ffi:
                raise ValueError("native FFI is disabled; run with --allow-native-ffi")
            if not isinstance(path, str):
                raise TypeError("pytyliki_plugin_catalog expects an explicit library path")
            return pytyliki_native.pytyliki_plugins(path)

        def pytyliki_plugin_info(query: Any, path: Any) -> dict[str, Any]:
            if not self.allow_native_ffi:
                raise ValueError("native FFI is disabled; run with --allow-native-ffi")
            if not isinstance(query, str) or not isinstance(path, str):
                raise TypeError("pytyliki_plugin_info expects a text query and explicit library path")
            return pytyliki_native.pytyliki_plugin_info(query, path)

        def pytyliki_embedded_profiles(path: Any) -> list[dict[str, Any]]:
            if not self.allow_native_ffi:
                raise ValueError("native FFI is disabled; run with --allow-native-ffi")
            if not isinstance(path, str):
                raise TypeError("pytyliki_embedded_profiles expects an explicit library path")
            return pytyliki_native.pytyliki_embedded_profiles(path)

        def pytyliki_embedded_budget(
            profile_id: Any, text_bytes: Any, rodata_bytes: Any, data_bytes: Any,
            bss_bytes: Any, noinit_bytes: Any, stack_reserve_bytes: Any, path: Any
        ) -> dict[str, Any]:
            if not self.allow_native_ffi:
                raise ValueError("native FFI is disabled; run with --allow-native-ffi")
            if not isinstance(profile_id, str) or not isinstance(path, str):
                raise TypeError("pytyliki_embedded_budget expects a profile id and an explicit library path")
            sections = {
                "text_bytes": text_bytes,
                "rodata_bytes": rodata_bytes,
                "data_bytes": data_bytes,
                "bss_bytes": bss_bytes,
                "noinit_bytes": noinit_bytes,
                "stack_reserve_bytes": stack_reserve_bytes,
            }
            return pytyliki_native.pytyliki_embedded_budget(profile_id, sections, path)

        register("pytyliki_plugin_catalog", pytyliki_plugin_catalog, 1, 1)
        register("pytyliki_plugin_info", pytyliki_plugin_info, 2, 2)
        register("pytyliki_embedded_profiles", pytyliki_embedded_profiles, 1, 1)
        register("pytyliki_embedded_budget", pytyliki_embedded_budget, 8, 8)

        register("impact_catalog", impact_catalog, 0, 0)
        register("impact_profile", impact_profile, 1, 1)
        register("impact_search", impact_search, 1, 1)
        register("impact_rank", lambda profiles, dimension: impact_rank(sequence(profiles), dimension), 2, 2)
        register("metric_dot", lambda left, right: metric_space.dot(sequence(left), sequence(right)), 2, 2)
        register("vector_norm", lambda values, *kind: metric_space.vector_norm(sequence(values), kind[0] if kind else "l2"), 1, 2)
        register("vector_normalize", lambda values: metric_space.normalize(sequence(values)), 1, 1)
        register("normalize_vector", lambda values: metric_space.normalize(sequence(values)), 1, 1)
        register("manhattan_distance", lambda left, right: metric_space.manhattan_distance(sequence(left), sequence(right)), 2, 2)
        register("chebyshev_distance", lambda left, right: metric_space.chebyshev_distance(sequence(left), sequence(right)), 2, 2)
        register("squared_euclidean_distance", lambda left, right: metric_space.squared_euclidean_distance(sequence(left), sequence(right)), 2, 2)
        register("cosine_similarity", lambda left, right: metric_space.cosine_similarity(sequence(left), sequence(right)), 2, 2)
        register("angle_between", lambda left, right: metric_space.angle_between(sequence(left), sequence(right)), 2, 2)
        register("vector_projection", lambda vector, onto: metric_space.project(vector, onto), 2, 2)
        register("vector_centroid", lambda vectors: metric_space.centroid(sequence(vectors)), 1, 1)
        register("euclidean_distance", lambda left, right: metric_space.euclidean_distance(sequence(left), sequence(right)), 2, 2)
        register("is_orthogonal", lambda left, right, *tol: metric_space.is_orthogonal(
            sequence(left), sequence(right), tol[0] if tol else 1e-12
        ), 2, 3)
        register("quadratic_form", lambda values, matrix: metric_space.quadratic_form(
            sequence(values), sequence(matrix)
        ), 2, 2)
        register("law_of_cosines", metric_space.law_of_cosines, 3, 3)
        register("de_gua_area", metric_space.de_gua_area, 3, 3)
        register("parseval_energy", lambda values: metric_space.parseval_energy(sequence(values)), 1, 1)
        register("unit_circle_residual", metric_space.unit_circle_residual, 1, 1)
        register("spherical_hypotenuse", metric_space.spherical_hypotenuse, 2, 2)
        register("hyperbolic_hypotenuse", metric_space.hyperbolic_hypotenuse, 2, 2)
        register("minkowski_interval", lambda ct, spatial: metric_space.minkowski_interval(
            ct, sequence(spatial)
        ), 2, 2)
        register("combine_variances", lambda values: metric_space.combine_uncorrelated_variances(
            sequence(values)
        ), 1, 1)
        register("reciprocal_altitude", metric_space.reciprocal_altitude, 2, 2)

        # Bounded arithmetic and sequence-composition primitives.
        register("multiply", arithmetic.multiply, 2, 2)
        register("product", lambda values: arithmetic.product(sequence(values)), 1, 1)
        register("compute", arithmetic.compute, 2, 3)
        register("calculate", arithmetic.compute, 2, 3)
        register("scale_values", lambda values, factor: arithmetic.scale(sequence(values), factor), 2, 2)
        register("amplify", arithmetic.amplify, 2, 2)
        register("compound", lambda left, right: arithmetic.compound(sequence(left), sequence(right)), 2, 2)
        register("expand", lambda values, count: arithmetic.expand(sequence(values), count), 2, 2)
        register("accumulate", lambda values: arithmetic.accumulate(sequence(values)), 1, 1)
        register("iterate", iterate, 3, 3)
        register("cross_multiply", lambda left, right: arithmetic.cross_multiply(sequence(left), sequence(right)), 2, 2)
        register("exponentiate", arithmetic.exponentiate, 2, 2)
        register("factorize", arithmetic.factor, 1, 1)
        register("combine", lambda left, right: arithmetic.combine(sequence(left), sequence(right)), 2, 2)
        register("fuse", lambda left, right: arithmetic.fuse(sequence(left), sequence(right)), 2, 2)
        register("aggregate", lambda values: arithmetic.aggregate(sequence(values)), 1, 1)
        register("pair", arithmetic.pair, 2, 2)
        register("couple", lambda left, right: arithmetic.couple(sequence(left), sequence(right)), 2, 2)
        register("convolve", lambda signal, kernel: arithmetic.convolve(sequence(signal), sequence(kernel)), 2, 2)
        register("cartesianize", lambda left, right: arithmetic.cartesianize(sequence(left), sequence(right)), 2, 2)
        from .federation import read_json, write_json, oplage_metrics, compare_oplage_snapshots
        from .apps import run_app as run_application
        from .native import pytyliki_norm, pytyliki_dot, pytyliki_distance, pytyliki_orthogonal
        register("read_json", read_json, 1, 1)
        register("write_json", write_json, 2, 2)
        register("app_run", run_application, 2, 2)
        register("oplage_metrics", oplage_metrics, 1, 1)
        register("oplage_compare", compare_oplage_snapshots, 2, 3)
        register("pytyliki_norm", pytyliki_norm, 2, 2)
        register("pytyliki_dot", pytyliki_dot, 3, 3)
        register("pytyliki_distance", pytyliki_distance, 3, 3)
        register("pytyliki_orthogonal", pytyliki_orthogonal, 4, 4)
        from .evolution_pack import install_evolution_builtins
        install_evolution_builtins(self, register)

        from . import octa8 as _octa8

        def octa8_map_language(envelope: Any, function: Any) -> dict[str, Any]:
            callback(function)
            return _octa8.octa8_map(
                envelope,
                lambda value: self._call(function, [value], Token("BUILTIN", "octa8_map", 1, 1)),
            )

        register("octa8_kind", _octa8.octa8_kind, 1, 1)
        register("octa8_pack", _octa8.octa8_pack, 1, 1)
        register("octa8_validate", _octa8.octa8_validate, 1, 1)
        register("octa8_unpack", _octa8.octa8_unpack, 1, 1)
        register("octa8_digest", _octa8.octa8_digest, 1, 1)
        register("octa8_assert_kind", _octa8.octa8_assert_kind, 2, 2)
        register("octa8_map", octa8_map_language, 2, 2)

    @staticmethod
    def _require_pytyliki(value: Any) -> PytylikiBridge:
        if not isinstance(value, PytylikiBridge):
            raise TypeError("expected a Pytyliki bridge returned by pytyliki_open")
        return value

    @staticmethod
    def _require_text(value: Any) -> str:
        if not isinstance(value, str):
            raise TypeError("expected text")
        return value

    def _sorted(self, values: Any, validator: Callable[[Any], None], *options: Any) -> list[Any]:
        key_function = None
        direction = "asc"
        if len(options) == 1:
            if isinstance(options[0], str):
                direction = options[0]
            else:
                key_function = options[0]
        elif len(options) == 2:
            key_function, direction = options
        if direction not in ("asc", "desc"):
            raise ValueError("sort direction must be 'asc' or 'desc'")
        if key_function is not None:
            validator(key_function)
            key = lambda item: self._call(key_function, [item], Token("BUILTIN", "sorted", 1, 1))
        else:
            key = None
        return sorted(values, key=key, reverse=direction == "desc")

    def _sort_by(self, values: Any, validator: Callable[[Any], None], function: Any, direction: Any) -> list[Any]:
        return self._sorted(values, validator, function, direction)

    def _chunk(self, values: Any, width: Any) -> list[Any]:
        if isinstance(width, bool) or not isinstance(width, int) or width < 1:
            raise ValueError("chunk width must be a positive whole number")
        result = [values[index:index + width] for index in range(0, len(values), width)]
        if len(result) > self.max_collection_items:
            raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
        return result

    @staticmethod
    def _slice_count(count: Any, name: str) -> int:
        if isinstance(count, bool) or not isinstance(count, int) or count < 0:
            raise ValueError(f"{name} count must be a non-negative whole number")
        return count

    def _take(self, values: Any, count: Any) -> Any:
        return values[:self._slice_count(count, "take")]

    def _drop(self, values: Any, count: Any) -> Any:
        return values[self._slice_count(count, "drop"):]

    def _flatten(self, values: Any) -> list[Any]:
        result: list[Any] = []
        for item in values:
            if not isinstance(item, (list, tuple)):
                raise TypeError("flatten() expects a list of lists")
            if len(result) + len(item) > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            result.extend(item)
        return result

    def _unique(self, values: Any) -> list[Any]:
        result: list[Any] = []
        seen: set[Any] = set()
        for item in values:
            try:
                marker = (type(item), item)
                if marker in seen:
                    continue
                seen.add(marker)
            except TypeError:
                if any(self._equal(item, previous) for previous in result):
                    continue
            result.append(item)
        return result

    def _split_text(self, value: Any, separator: Any) -> list[str]:
        value = self._require_text(value)
        separator = self._require_text(separator)
        if not separator:
            raise ValueError("split separator cannot be empty")
        result = value.split(separator)
        if len(result) > self.max_collection_items:
            raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
        return result

    def _join_text(self, values: Any, separator: Any) -> str:
        if not isinstance(values, (list, tuple)):
            raise TypeError("join() expects a list of text values")
        separator = self._require_text(separator)
        if any(not isinstance(item, str) for item in values):
            raise TypeError("join() expects a list of text values")
        result = separator.join(values)
        if len(result) > self.max_text_length:
            raise ValueError(f"text length limit ({self.max_text_length}) exceeded")
        return result

    def _replace_text(self, value: Any, old: Any, new: Any, *count: Any) -> str:
        value, old, new = (self._require_text(item) for item in (value, old, new))
        if count and (isinstance(count[0], bool) or not isinstance(count[0], int) or count[0] < 0):
            raise ValueError("replace count must be a non-negative whole number")
        result = value.replace(old, new, count[0] if count else -1)
        if len(result) > self.max_text_length:
            raise ValueError(f"text length limit ({self.max_text_length}) exceeded")
        return result

    def _contains(self, container: Any, needle: Any) -> bool:
        if isinstance(container, str):
            if not isinstance(needle, str):
                raise TypeError("text membership expects text")
            return needle in container
        if isinstance(container, dict):
            return needle in container
        if isinstance(container, (list, tuple, range)):
            return any(self._equal(item, needle) for item in container)
        raise TypeError("contains() expects text, a map or a sequence")

    def _starts_with(self, value: Any, prefix: Any) -> bool:
        return self._require_text(value).startswith(self._require_text(prefix))

    def _ends_with(self, value: Any, suffix: Any) -> bool:
        return self._require_text(value).endswith(self._require_text(suffix))

    def _map(self, values: Any, validator: Callable[[Any], None], function: Any) -> list[Any]:
        validator(function)
        token = Token("BUILTIN", "map", 1, 1)
        result: list[Any] = []
        for item in values:
            self._tick(token)
            result.append(self._call(function, [item], token))
        return result

    def _keep(self, values: Any, validator: Callable[[Any], None], function: Any) -> list[Any]:
        validator(function)
        token = Token("BUILTIN", "keep", 1, 1)
        result: list[Any] = []
        for item in values:
            self._tick(token)
            if self._truthy(self._call(function, [item], token)):
                result.append(item)
        return result

    def _fold(self, values: Any, initial: Any, validator: Callable[[Any], None], function: Any) -> Any:
        validator(function)
        token = Token("BUILTIN", "fold", 1, 1)
        result = initial
        for item in values:
            self._tick(token)
            result = self._call(function, [result, item], token)
        return result

    @staticmethod
    def _range(*arguments: int) -> range:
        if any(isinstance(value, bool) or not isinstance(value, int) for value in arguments):
            raise TypeError("range() arguments must be whole numbers")
        if len(arguments) == 1:
            return range(arguments[0])
        if len(arguments) == 2:
            return range(arguments[0], arguments[1])
        if arguments[2] == 0:
            raise ValueError("range() step cannot be zero")
        return range(*arguments)

    @staticmethod
    def _to_number(value: Any) -> int | float:
        if isinstance(value, bool):
            raise TypeError("booleans are not numbers")
        if isinstance(value, (int, float)):
            return value
        if isinstance(value, str):
            parsed = float(value) if "." in value else int(value)
            if isinstance(parsed, float) and not math.isfinite(parsed):
                raise ValueError("number must be finite")
            return parsed
        raise TypeError("cannot convert this value to a number")

    @staticmethod
    def _kind(value: Any) -> str:
        if isinstance(value, result_profile.ResultValue):
            return "result"
        if isinstance(value, result_profile.RequestContext):
            return "context"
        if value is None:
            return "nothing"
        if isinstance(value, bool):
            return "boolean"
        if isinstance(value, (int, float)):
            return "number"
        if isinstance(value, str):
            return "text"
        if isinstance(value, list):
            return "list"
        if isinstance(value, range):
            return "range"
        if isinstance(value, dict):
            return "map"
        if isinstance(value, ResultValue):
            return "result"
        if isinstance(value, StreamValue):
            return "stream"
        if isinstance(value, datetime):
            return "datetime"
        if isinstance(value, (UserFunction, Builtin, NativeFunction)) or getattr(value, "__reaper_bytecode__", False):
            return "craft"
        if isinstance(value, ResourceHandle):
            return "resource"
        return "unknown"

    def _assert(self, condition: Any, message: Any = "assertion failed") -> None:
        if not self._truthy(condition):
            raise ReaperRuntimeError(self._display(message))

    @staticmethod
    def _truthy(value: Any) -> bool:
        return bool(value)

    @staticmethod
    def _is_number(value: Any) -> bool:
        return isinstance(value, (int, float)) and not isinstance(value, bool)

    def _equal(self, left: Any, right: Any) -> bool:
        if type(left) is not type(right):
            return False
        if isinstance(left, list):
            return len(left) == len(right) and all(self._equal(a, b) for a, b in zip(left, right))
        if isinstance(left, VariantValue):
            return left.tag == right.tag and len(left.fields) == len(right.fields) and all(
                self._equal(a, b) for a, b in zip(left.fields, right.fields)
            )
        if isinstance(left, dict):
            return left.keys() == right.keys() and all(self._equal(left[key], right[key]) for key in left)
        return left == right

    @staticmethod
    def _whole_memory_integer(value: Any, label: str) -> int:
        if isinstance(value, bool) or not isinstance(value, int) or value < 0:
            raise ValueError(f"{label} must be a non-negative whole number")
        return value

    def _display(self, value: Any) -> str:
        if isinstance(value, result_profile.ResultValue):
            if value.succeeded:
                return f"ok({self._display(value.value)})"
            assert value.error is not None
            return f"err({value.error.code}, {value.error.message})"
        if isinstance(value, result_profile.RequestContext):
            return str(value.as_dict())
        if value is None:
            return "nothing"
        if value is True:
            return "true"
        if value is False:
            return "false"
        if isinstance(value, list):
            return "[" + ", ".join(self._display(item) for item in value) + "]"
        if isinstance(value, dict):
            return "{" + ", ".join(
                f"{self._display(key)}: {self._display(item)}"
                for key, item in value.items()
            ) + "}"
        if isinstance(value, str):
            return value
        if isinstance(value, range):
            return f"range({value.start}, {value.stop}, {value.step})"
        if isinstance(value, ResultValue):
            label = "Ok" if value.is_ok else "Err"
            return f"{label}({self._display(value._payload)})"
        if isinstance(value, StreamValue):
            return repr(value)
        if isinstance(value, datetime):
            return value.isoformat()
        return str(value)

    def _error(
        self,
        token: Token,
        message: str,
        *,
        span: Span | None = None,
    ) -> ReaperRuntimeError:
        selected_span = span
        if selected_span is None:
            selected_span = token.span if token.kind != "BUILTIN" else self._active_span
        mode = selected_span.syntax_mode if selected_span is not None else self.syntax_mode
        return ReaperRuntimeError(
            f"{self.filename}:{token.line}:{token.column}: {message}",
            code="RPR-R0001",
            stage="runtime",
            span=selected_span,
            syntax_mode=mode,
        )


def _raise_type(message: str) -> Any:
    raise TypeError(message)


def _first(values: Any) -> Any:
    if not values:
        raise ValueError("first() cannot read an empty sequence")
    return values[0]


def _sum(values: Any) -> int | float:
    if any(isinstance(value, bool) or not isinstance(value, (int, float)) for value in values):
        raise TypeError("sum() expects only numbers")
    return sum(values)


def run(
    source: str,
    filename: str = "<memory>",
    output: Callable[[str], None] = print,
    max_steps: int = 1_000_000,
    max_collection_items: int = 100_000,
    max_text_length: int = 1_000_000,
) -> Any:
    return Interpreter(
        output=output,
        max_steps=max_steps,
        max_collection_items=max_collection_items,
        max_text_length=max_text_length,
    ).run(source, filename)