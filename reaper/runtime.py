"""Tree-walk reference runtime for the Reaper 0.2 language slice."""

from __future__ import annotations

import hashlib
import hmac
import math
import json
import re
import secrets
import time
from datetime import datetime, timezone
from dataclasses import dataclass, field
from typing import Any, Callable

from . import algebra
from . import embedded

from .errors import FAILURE_KINDS, ExecutionLimitError, FailureContext, ReaperRuntimeError
from .fixed_width import fixed_integer_bounds, fixed_integer_fits, is_fixed_integer_type
from .mood import result_contract_expectation


class FixedInteger(int):
    """A checked integer that retains its declared Reaper width at runtime."""

    def __new__(cls, value: int, type_name: str):
        if not fixed_integer_fits(value, type_name):
            raise ValueError(f"value is outside the {type_name} range")
        instance = int.__new__(cls, value)
        instance.type_name = type_name
        return instance


def _coerce_fixed_integer(value: Any, type_name: str) -> FixedInteger:
    """Validate a value for a fixed-width binding without silent narrowing."""
    if isinstance(value, FixedInteger):
        if value.type_name != type_name:
            raise ValueError(f"expected {type_name}, got {value.type_name}")
        return value
    if type(value) is not int or not fixed_integer_fits(value, type_name):
        minimum, maximum = fixed_integer_bounds(type_name)
        raise ValueError(f"expected an integer in the {type_name} range {minimum}..{maximum}")
    return FixedInteger(value, type_name)

from .governance import ConsentAuthority
from .lexer import Token
from .parser import Node, parse
from .morph import MorphConcept, MorphRoleError
from .impact import catalog as impact_catalog, find_profile as impact_profile, rank_profiles as impact_rank, search_profiles as impact_search
from . import arithmetic, database as sqlite_database, duck as duck_profile, metric_space, native as pytyliki_native, result as result_profile
from pathlib import Path

from .debugger import RuntimeDebugger
from .ffi import CAbiLibrary, NativeFunction, PytylikiBridge
from .memory import HeapLimitError, MemoryManager, RegionError
from .zdmo import ObscuraPool, ZDMOError, display as zdmo_display, issue_medal, member_value as zdmo_member
from .capsule import CapsuleStore
from .modules import ModuleError, ModuleLoader
from .neuro456 import Neuro456
from .maza import MazaManager
from .resources import ResourceError, ResourceHandle, ResourceManager
from .source import SourceMap
from .token_catalog import token_catalog, token_info, token_is_reserved
from .streaming import ResultValue, StreamValue
from .system_functions import ReaperSystemFunctions
from .neuro456 import Neuro456


def _is_register_number(value: Any) -> bool:
    return (
        isinstance(value, (int, float))
        and not isinstance(value, bool)
        and (not isinstance(value, float) or math.isfinite(value))
    )

def is_finite_value(value: Any) -> bool:
    """Return whether value is a finite numeric scalar (booleans are not numbers here)."""
    return _is_register_number(value)


def is_integer_value(value: Any) -> bool:
    """Return True only for integer values; exclude booleans and integral floats."""
    return isinstance(value, int) and not isinstance(value, bool)


@dataclass(slots=True)
class Binding:
    value: Any
    mutable: bool
    register: bool = False
    fixed_type: str | None = None


class Environment:
    def __init__(self, parent: Environment | None = None) -> None:
        self.parent = parent
        self.values: dict[str, Binding] = {}
        self.exports: set[str] = set()

    def define(
        self,
        name: str,
        value: Any,
        mutable: bool = False,
        register: bool = False,
        fixed_type: str | None = None,
    ) -> None:
        if name in self.values:
            raise ReaperRuntimeError(f"'{name}' is already defined in this scope")
        if register and not _is_register_number(value):
            raise ReaperRuntimeError("'reg' requires a finite numeric value")
        if fixed_type is not None:
            if not is_fixed_integer_type(fixed_type):
                raise ReaperRuntimeError(f"unsupported fixed-width integer type '{fixed_type}'")
            try:
                value = _coerce_fixed_integer(value, fixed_type)
            except ValueError as error:
                raise ReaperRuntimeError(f"'{name}' {error}") from error
        self.values[name] = Binding(value, mutable, register, fixed_type)

    def get(self, name: str) -> Any:
        if name in self.values:
            return self.values[name].value
        if self.parent is not None:
            return self.parent.get(name)
        raise ReaperRuntimeError(f"unknown name '{name}'")

    def change(self, name: str, value: Any, token: Token | None = None, filename: str = "<memory>") -> None:
        if name in self.values:
            binding = self.values[name]
            if not binding.mutable:
                raise ReaperRuntimeError(f"'{name}' was declared with 'make' and cannot be changed; use 'vary'")
            if binding.register and not _is_register_number(value):
                location = f"{filename}:{token.line}:{token.column}: " if token is not None else ""
                raise ReaperRuntimeError(f"{location}register '{name}' only accepts finite numeric values")
            if binding.fixed_type is not None:
                try:
                    value = _coerce_fixed_integer(value, binding.fixed_type)
                except ValueError as error:
                    location = f"{filename}:{token.line}:{token.column}: " if token is not None else ""
                    raise ReaperRuntimeError(f"{location}'{name}' {error}") from error
            binding.value = value
            return
        if self.parent is not None:
            self.parent.change(name, value, token, filename)
            return
        raise ReaperRuntimeError(f"unknown name '{name}'")


@dataclass(slots=True)
class UserFunction:
    name: str
    parameters: list[str]
    body: Node
    closure: Environment
    mood: dict[str, Any] = field(default_factory=dict)



@dataclass(frozen=True, slots=True)
class OptionValue:
    is_some: bool
    value: Any = None

    @classmethod
    def some(cls, value: Any) -> "OptionValue":
        return cls(True, value)

    @classmethod
    def none(cls) -> "OptionValue":
        return cls(False)

    def __repr__(self) -> str:
        return f"Some({self.value!r})" if self.is_some else "None"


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
    """Internal control-flow signal consumed by the nearest loop."""


class _ContinueSignal(Exception):
    """Internal control-flow signal consumed by the nearest loop."""


class _BreakSignal(Exception):
    """Internal control-flow signal consumed by the nearest loop."""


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
        override_authority: Any = None,
        neuro456_capabilities: set[str] | frozenset[str] | None = None,
        maza_poll_interval_ms: int = 1_000,
        capsule_root: str | Path | None = None,
        max_capsule_bytes: int = 8 * 1024 * 1024,
        max_capsule_snapshots: int = 16,
        override_authority: OverrideAuthority | None = None,
        pipeline_observer: Callable[[str, str, Any, Any, Any, tuple[str, ...]], None] | None = None,
        program_arguments: list[str] | None = None,
    ) -> None:
        if (
            max_steps < 1
            or max_call_depth < 1
            or max_collection_items < 1
            or max_text_length < 1
            or max_capsule_bytes < 256
            or max_capsule_snapshots < 2
        ):
            raise ValueError("execution and capsule limits must be positive and within their minimum bounds")
        if program_arguments is not None and (not isinstance(program_arguments, list) or any(not isinstance(item, str) for item in program_arguments)):
            raise TypeError("program_arguments must be a list of text values")
        self.program_arguments = list(program_arguments or [])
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
        self.obscura = ObscuraPool(max_bytes=min(4096, max(1, max_heap_bytes // 64)))
        self._medal_serial = 1
        self.resources = ResourceManager(max_open=max_open_resources)
        self.module_loader = ModuleLoader(self)
        self.maza = MazaManager(self, maza_poll_interval_ms)
        self.functionalitet = FunctionalitetRegistry(
            max_entries=min(max_collection_items, 4_096)
        )
        self.debugger = debugger
        self.pipeline_observer = pipeline_observer
        self.consent_authority = consent_authority
        self._worker_budgets: list[dict[str, Any]] = []
        self.system_functions = ReaperSystemFunctions(self, override_authority)
        self.capsules = (
            CapsuleStore(
                capsule_root,
                max_snapshot_bytes=max_capsule_bytes,
                max_snapshots=max_capsule_snapshots,
            )
            if capsule_root is not None else None
        )
        self.call_stack: list[str] = []
        self._worker_budgets: list[dict[str, Any]] = []
        self._active_vm: Any = None
        self._active_token: Token | None = None
        self._current_environment: Environment | None = None
        self._ffi_libraries: list[Any] = []
        self._database_handles: list[Any] = []
        self.source_map: SourceMap | None = None
        self.syntax_mode = "reaper-classic"
        self._active_span: Span | None = None
        self.system_functions = ReaperSystemFunctions(self, override_authority=override_authority)
        self.neuro456 = Neuro456(
            self,
            capabilities=neuro456_capabilities,
            max_functions=min(max_collection_items, 4096),
            max_handlers_per_dispatch=min(max_collection_items, 256),
        )
        self._install_builtins()

    def _memory_roots(self) -> list[Any]:
        roots: list[Any] = [self.globals, self.module_loader.cache, *self.maza.roots(), *self.obscura.roots()]
        if self._current_environment is not None:
            roots.append(self._current_environment)
        return roots

    def run(
        self,
        source: str,
        filename: str = "<memory>",
        engine: str = "treewalk",
        syntax: str | None = None,
    ) -> Any:
        if engine not in {"treewalk", "vm"}:
            raise ValueError("engine must be 'treewalk' or 'vm'")
        self.filename = filename
        self.steps = 0
        tree = parse(source, filename, syntax=syntax)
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
        except _ContinueSignal as signal:
            raise ReaperRuntimeError(f"{filename}: continue can only be used inside a loop") from signal
        finally:
            self.resources.close_all()
            self.obscura.close(self.memory)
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
        self.obscura.expire(self.steps, self.memory)
        self.maza.poll()

    def _coerce_declared_value(
        self, name: str, declared_type: str | None, value: Any, token: Token
    ) -> Any:
        if declared_type is None:
            return value
        if not is_fixed_integer_type(declared_type):
            raise self._error(token, f"unsupported fixed-width integer type '{declared_type}'")
        if isinstance(value, bool) or not isinstance(value, int):
            raise self._error(
                token,
                f"declaration '{name}' requires {declared_type}, got {self._kind(value)}",
            )
        try:
            return FixedInteger(value, declared_type)
        except ValueError as error:
            raise self._error(token, str(error)) from error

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
        elif node.kind == "maza":
            specifier, alias = node.value
            self.maza.attach(specifier, alias, self.filename, environment)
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
            fixed_type = node.value[2] if len(node.value) > 2 else None
            value = self._evaluate(children[0], environment)
            environment.define(name, value, mutable, fixed_type=fixed_type)
        elif node.kind == "register":
            value = self._evaluate(children[0], environment)
            if not _is_register_number(value):
                raise self._error(node.token, "'reg' requires a finite numeric value")
            environment.define(node.value, value, mutable=True, register=True)
        elif node.kind == "morph":
            concept = MorphConcept(node.value)
            environment.define(node.value, concept)
            for role_node in children:
                metadata = role_node.metadata or {}
                if metadata.get("role_kind") == "value":
                    role_value = self._evaluate(role_node.children[0], environment)
                else:
                    role_value = UserFunction(
                        f"{node.value}::{role_node.value}",
                        list(metadata.get("parameters", ())),
                        role_node.children[0], environment,
                    )
                concept.roles[role_node.value] = role_value
        elif node.kind == "change":
            environment.change(node.value, self._evaluate(children[0], environment), node.token, self.filename)
        elif node.kind == "break":
            raise _BreakSignal()
        elif node.kind == "continue":
            raise _ContinueSignal()
        elif node.kind == "match":
            subject = self._evaluate(children[0], environment)
            matched = False
            for case in children[1:]:
                bindings = self._match_pattern(case.value, subject)
                if bindings is _NO_MATCH:
                    continue
                case_children = case.children or []
                if len(case_children) == 2:
                    guard, body = case_children
                else:
                    guard, body = None, case_children[0]
                case_environment = Environment(environment)
                for name, value in bindings.items():
                    case_environment.define(name, self.memory.track(value))
                if guard is not None and not self._truthy(self._evaluate(guard, case_environment)):
                    continue
                matched = True
                return self._execute_block(body, case_environment)
            if not matched:
                raise self._error(node.token, "no match case accepted the subject value")
        elif node.kind == "let_else":
            value = self._evaluate(children[0], environment)
            bindings = self._match_pattern(node.value, value)
            if bindings is _NO_MATCH:
                self._execute_block(children[1], environment)
                raise self._error(
                    node.token,
                    "let pattern fallback must leave the current function or control flow",
                )
            for name, bound_value in bindings.items():
                environment.define(name, self.memory.track(bound_value))
        elif node.kind == "emit":
            self.output(self._display(self._evaluate(children[0], environment)))
        elif node.kind == "yield":
            value = self._evaluate(children[0], environment) if children else None
            raise _ReturnSignal(value)
        elif node.kind == "throw":
            value = self._evaluate(children[0], environment)
            if isinstance(value, FailureContext):
                raise self._error(
                    node.token,
                    str(value),
                    kind=value.kind,
                    code=value.code,
                    retryable=value.retryable,
                    severity=value.severity,
                    action=value.action,
                )
            raise self._error(node.token, f"thrown: {self._display(value)}")
        elif node.kind == "function":
            name, parameters = node.value
            metadata = node.metadata or {}
            environment.define(
                name,
                UserFunction(
                    name, parameters, children[0], environment,
                    mood=dict(metadata.get("mood_profile") or {}),
                ),
            )
        elif node.kind == "attempt":
            handler_specs, has_final = node.value
            handlers = []
            for index, (kind, name) in enumerate(handler_specs):
                handlers.append((kind, name, children[index + 1]))
            final_block = children[-1] if has_final else None
            try:
                try:
                    return self._execute_block(children[0], environment)
                except ExecutionLimitError:
                    raise
                except ReaperRuntimeError as error:
                    selected = next(
                        (item for item in handlers if item[0] is None or item[0] == error.kind),
                        None,
                    )
                    if selected is None:
                        raise
                    _kind, recover_name, recover_block = selected
                    recovery_scope = Environment(environment)
                    recovery_scope.define(recover_name, error.as_failure_context())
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
    def _observe_pipeline_stage(self, parent: Node, target: Node, before: Any, after: Any) -> None:
        """Report the already-computed pipeline stage without re-evaluating it."""
        observer = self.pipeline_observer
        if observer is None:
            return
        stage_node = target.children[0] if target.kind == "call" and target.children else target
        token = getattr(stage_node, "token", None) or target.token
        stage_name = getattr(stage_node, "value", None)
        if not isinstance(stage_name, str) or not stage_name:
            stage_name = "<dynamic>"
        stage_id = f"{self.filename}:{getattr(token, 'line', 1)}:{getattr(token, 'column', 1)}:{stage_name}"
        try:
            observer(stage_id, stage_name, before, after, token, tuple(self.call_stack))
        except Exception:
            # Instrumentation is observational: a trace sink must never alter
            # the semantics or result of the program being debugged.
            return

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
        if node.kind == "member":
            owner = self._evaluate(children[0], environment)
            try:
                return zdmo_member(owner, node.value, self.steps)
            except KeyError as error:
                raise self._error(node.token, f"unknown member '{node.value}'") from error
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
        if node.kind == "safe_index":
            collection = self._evaluate(children[0], environment)
            if collection is None:
                return None
            index = self._evaluate(children[1], environment)
            try:
                if isinstance(collection, dict):
                    return collection[index]
                if not isinstance(collection, (list, tuple, str)):
                    raise TypeError("optional indexing requires a map or sequence")
                if isinstance(index, bool) or not isinstance(index, int):
                    raise TypeError("sequence indexes must be whole numbers")
                return collection[index]
            except (IndexError, KeyError):
                return None
            except TypeError as error:
                raise self._error(node.token, f"cannot read this optional index: {error}") from error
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
                if isinstance(left, MorphConcept):
                    if right.kind == "name":
                        try:
                            return left.resolve(right.value)
                        except MorphRoleError as error:
                            raise self._error(node.token, str(error)) from error
                    if right.kind == "call" and right.children and right.children[0].kind == "name":
                        role_name = right.children[0].value
                        try:
                            role_value = left.resolve(role_name)
                        except MorphRoleError as error:
                            raise self._error(node.token, str(error)) from error
                        arguments = [self._evaluate(arg, environment) for arg in right.children[1:]]
                        result = self._call(role_value, arguments, node.token)
                        self._observe_pipeline_stage(node, right, left, result)
                        return result
                    raise self._error(node.token, "a morph role must be selected by name or called by role name")
                if right.kind == "call":
                    callee = self._evaluate(right.children[0], environment)
                    arguments = [self._evaluate(arg, environment) for arg in right.children[1:]]
                else:
                    callee, arguments = self._evaluate(right, environment), []
                result = self._call(callee, [left, *arguments], node.token)
                self._observe_pipeline_stage(node, right, left, result)
                return result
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
        if operator == "+-":
            if not (self._is_number(left) and self._is_number(right)):
                raise self._error(token, "'+-' requires two numeric operands")
            if (
                (isinstance(left, float) and not math.isfinite(left))
                or (isinstance(right, float) and not math.isfinite(right))
            ):
                raise self._error(token, "'+-' requires finite numeric operands")
            left_fixed = getattr(left, "type_name", None)
            right_fixed = getattr(right, "type_name", None)
            if left_fixed is not None and right_fixed is not None and left_fixed != right_fixed:
                raise self._error(token, "'+-' requires matching fixed-width integer types")
            fixed_type = left_fixed or right_fixed
            if fixed_type is not None:
                if left_fixed is None:
                    if type(left) is not int or not fixed_integer_fits(left, fixed_type):
                        raise self._error(token, "'+-' requires matching fixed-width integer types")
                    left = FixedInteger(left, fixed_type)
                if right_fixed is None:
                    if type(right) is not int or not fixed_integer_fits(right, fixed_type):
                        raise self._error(token, "'+-' requires matching fixed-width integer types")
                    right = FixedInteger(right, fixed_type)
            if left != right:
                raise self._error(token, "'+-' cannot reach zero: the two balances differ")
            if fixed_type is not None:
                return FixedInteger(0, fixed_type)
            return 0.0 if isinstance(left, float) or isinstance(right, float) else 0
        if operator == "--":
            if not (self._is_number(left) and self._is_number(right)):
                raise self._error(token, "'--' requires two numeric operands")
            left_fixed = getattr(left, "type_name", None)
            right_fixed = getattr(right, "type_name", None)
            if left_fixed is not None and right_fixed is not None and left_fixed != right_fixed:
                raise self._error(token, "'--' requires matching fixed-width integer types")
            fixed_type = left_fixed or right_fixed
            if fixed_type is not None:
                if left_fixed is None:
                    if type(left) is not int or not fixed_integer_fits(left, fixed_type):
                        raise self._error(token, "'--' requires matching fixed-width integer types")
                    left = FixedInteger(left, fixed_type)
                if right_fixed is None:
                    if type(right) is not int or not fixed_integer_fits(right, fixed_type):
                        raise self._error(token, "'--' requires matching fixed-width integer types")
                    right = FixedInteger(right, fixed_type)
            try:
                result = left - (right * 2)
            except (ArithmeticError, TypeError, ValueError) as error:
                raise self._error(token, f"'--' arithmetic failed: {error}") from error
            if isinstance(result, float) and not math.isfinite(result):
                raise self._error(token, "'--' produced a non-finite number")
            if fixed_type is not None:
                if not fixed_integer_fits(result, fixed_type):
                    raise self._error(token, f"'--' result overflows {fixed_type}")
                return FixedInteger(result, fixed_type)
            return result
        if operator == "=+":
            try:
                result = issue_medal(
                    left, right, self.steps,
                    f"{self.filename}:{token.line}:{token.column}",
                    self._medal_serial,
                )
            except ZDMOError as error:
                raise self._error(token, str(error)) from error
            self.memory.track(result)
            self._medal_serial += 1
            return result
        if operator == "=$=":
            try:
                result = self.obscura.reserve(left, right, self.steps, self.memory)
                try:
                    return self.memory.track(result)
                except Exception:
                    self.obscura.release(result.receipt.allocation_id, self.memory)
                    raise
            except ZDMOError as error:
                raise self._error(token, str(error)) from error
        if operator == "..":
            if type(left) is not int or type(right) is not int:
                raise self._error(token, "integer ranges require whole-number bounds")
            inclusive = operator in {"..", "..="}
            item_count = abs(right - left) + (1 if inclusive else 0)
            if item_count > self.max_collection_items:
                raise self._error(token, f"range item limit ({self.max_collection_items}) exceeded")
            direction = 1 if left <= right else -1
            stop = right + direction if inclusive else right
            return range(left, stop, direction)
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

            fixed_type = None
            left_fixed = isinstance(left, FixedInteger)
            right_fixed = isinstance(right, FixedInteger)
            if left_fixed and right_fixed:
                if left.type_name != right.type_name:
                    raise self._error(token, "fixed-width arithmetic requires matching operand types")
                fixed_type = left.type_name
            elif left_fixed and type(right) is int:
                fixed_type = left.type_name
                if not fixed_integer_fits(right, fixed_type):
                    raise self._error(token, f"integer literal is outside the {fixed_type} range")
            elif right_fixed and type(left) is int:
                fixed_type = right.type_name
                if not fixed_integer_fits(left, fixed_type):
                    raise self._error(token, f"integer literal is outside the {fixed_type} range")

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
            previous_token = self._active_token
            self._active_token = token
            try:
                return self.memory.track(callee.callback(*arguments))
            except ReaperRuntimeError:
                raise
            except (TypeError, ValueError, OverflowError) as error:
                raise self._error(token, f"{callee.name}(): {error}") from error
            finally:
                self._active_token = previous_token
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
                    result = self.memory.track(
                        self._execute_block(callee.body, local, create_scope=False)
                    )
                except _ReturnSignal as signal:
                    result = self.memory.track(signal.value)
                except _BreakSignal as signal:
                    raise self._error(token, "break cannot cross a function boundary") from signal
                except _ContinueSignal as signal:
                    raise self._error(token, "continue cannot cross a function boundary") from signal
                return self._enforce_mood_contract(callee.name, callee.mood, result, token)
            finally:
                self.call_stack.pop()
                self.call_depth -= 1
        raise self._error(token, "this value cannot be called")

    def _install_builtins(self) -> None:
        def register(name: str, callback: Callable[..., Any], minimum: int, maximum: int | None = None) -> None:
            # Core runtime registrations win over later compatibility packs.
            # Packs may add missing names, but must not redefine stable builtins.
            if name in self.globals.values:
                return
            self.globals.define(name, Builtin(name, callback, minimum, maximum))

        def mood_of(value: Any) -> dict[str, Any]:
            if isinstance(value, UserFunction) or getattr(value, "__reaper_bytecode__", False):
                return dict(getattr(value, "mood", {}))
            raise TypeError("mood_of() expects a Reaper function")

        register("mood_of", mood_of, 1, 1)
        register("maza_status", self.maza.status, 1, 1)
        register("maza_links", self.maza.links, 0, 0)
        register("maza_refresh", self.maza.refresh, 1, 1)
        register("maza_detach", self.maza.detach, 1, 1)

        register(
            "ommatidator",
            lambda value, facets: diptera_runtime.ommatidator(
                value, facets, self.max_collection_items
            ),
            2,
            2,
        )
        register(
            "saccadator",
            lambda current, candidate, reason: diptera_runtime.saccadator(
                current, candidate, reason, self.max_text_length
            ),
            3,
            3,
        )
        register(
            "tarsator",
            lambda value: diptera_runtime.tarsator(value, self.max_text_length),
            1,
            1,
        )
        register("halterator", diptera_runtime.halterator, 3, 3)
        register("proboscidator", diptera_runtime.proboscidator, 2, 3)
        register("refluxator", diptera_runtime.refluxator, 3, 3)
        register(
            "dipteral_pool",
            lambda values, workers: diptera_runtime.dipteral_pool(
                values, workers, self.max_collection_items
            ),
            2,
            2,
        )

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

        def make_stream(value: Any) -> StreamValue:
            # StreamValue performs a bounded, single-use pass and fuses map/filter
            # stages. The reference runtime supplies its own item ceiling.
            return StreamValue(
                sequence(value),
                max_items=self.max_collection_items,
            )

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

        def make_stream(values: Any) -> StreamValue:
            values = sequence(values)
            token = Token("BUILTIN", "stream", 1, 1)
            return StreamValue(
                values,
                max_items=self.max_collection_items,
                on_step=lambda: self._tick(token),
            )

        def bounded_size(value: Any) -> int:
            if not isinstance(value, (str, list, tuple, dict, range)):
                raise TypeError("expected text, list, map or range")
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

        def _map_key(key: Any) -> Any:
            try:
                hash(key)
            except TypeError as error:
                raise TypeError("map key must be hashable") from error
            return key

        def set_path(root: Any, path: Any, replacement: Any) -> Any:
            """Return a copy with one nested list/map path replaced."""
            parts = sequence(path)
            if not parts:
                raise ValueError("set_path() needs at least one path segment")
            if len(parts) > 128:
                raise ValueError("set_path() path depth exceeds 128 segments")

            def descend(container: Any, offset: int) -> Any:
                key = parts[offset]
                final = offset == len(parts) - 1
                if isinstance(container, list):
                    sequence(container)
                    if isinstance(key, bool) or not isinstance(key, int):
                        raise TypeError("set_path() list segments must be whole-number indexes")
                    index = key if key >= 0 else len(container) + key
                    if index < 0 or index >= len(container):
                        raise IndexError("set_path() list index is out of range")
                    result = list(container)
                    result[index] = replacement if final else descend(container[index], offset + 1)
                    return result
                if isinstance(container, dict):
                    key = _map_key(key)
                    if not final and key not in container:
                        raise KeyError(f"set_path() map key does not exist: {key}")
                    result = dict(container)
                    if final:
                        result[key] = replacement
                    else:
                        result[key] = descend(container[key], offset + 1)
                    if len(result) > self.max_collection_items:
                        raise ValueError(
                            f"collection item limit ({self.max_collection_items}) exceeded"
                        )
                    return result
                raise TypeError("set_path() path can traverse only lists and maps")

            return descend(root, 0)

        def list_set(values: Any, index: Any, replacement: Any) -> list[Any]:
            result = set_path(values, [index], replacement)
            if not isinstance(result, list):
                raise TypeError("list_set() expects a list")
            return result

        def map_keys(value: Any) -> list[Any]:
            return list(record_fields(value).keys())

        def map_values_list(value: Any) -> list[Any]:
            return list(record_fields(value).values())

        def map_entries(value: Any) -> list[list[Any]]:
            return [[key, item] for key, item in record_fields(value).items()]

        def map_put(value: Any, key: Any, item: Any) -> dict[Any, Any]:
            result = dict(record_fields(value))
            result[_map_key(key)] = item
            if len(result) > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            return result

        def map_merge(left: Any, right: Any) -> dict[Any, Any]:
            result = dict(record_fields(left))
            result.update(record_fields(right))
            if len(result) > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            return result

        def map_pick(value: Any, keys: Any) -> dict[Any, Any]:
            source = record_fields(value)
            selected = sequence(keys)
            return {key: source[key] for key in selected if key in source}

        def map_omit(value: Any, keys: Any) -> dict[Any, Any]:
            result = dict(record_fields(value))
            remove = sequence(keys) if isinstance(keys, (list, tuple, range)) else [keys]
            for key in remove:
                result.pop(key, None)
            return result

        def map_from_entries(entries: Any) -> dict[Any, Any]:
            result: dict[Any, Any] = {}
            for entry in sequence(entries):
                pair = sequence(entry)
                if len(pair) != 2:
                    raise ValueError("from_entries() items must be a key, value pair")
                result[_map_key(pair[0])] = pair[1]
                if len(result) > self.max_collection_items:
                    raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            return result

        def filter_entries(value: Any, function: Any) -> dict[Any, Any]:
            callback(function)
            source = record_fields(value)
            if len(source) > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            token = Token("BUILTIN", "filter_entries", 1, 1)
            result: dict[Any, Any] = {}
            for key, item in source.items():
                self._tick(token)
                if self._truthy(self._call(function, [key, item], token)):
                    result[key] = item
            return result

        def map_new() -> dict[str, Any]:
            return {}

        def map_alter(value: Any, key: Any, item: Any) -> dict[str, Any]:
            if not isinstance(key, str):
                raise TypeError("map key must be text")
            result = dict(record_fields(value))
            result[key] = item
            if len(result) > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            return result

        def map_values_transform(value: Any, function: Any) -> dict[str, Any]:
            callback(function)
            token = self._active_token or Token("BUILTIN", "map_values", 1, 1)
            source = record_fields(value)
            return {
                key: self._call(function, [key, item], token)
                for key, item in source.items()
            }

        def split_limit(value: Any, separator: Any, limit: Any) -> list[str]:
            if not isinstance(value, str) or not isinstance(separator, str):
                raise TypeError("split_limit() expects text and a text separator")
            if not separator:
                raise ValueError("split_limit() separator cannot be empty")
            maximum = to_integer(limit)
            if maximum < 0 or maximum > self.max_collection_items:
                raise ValueError("split_limit() limit is outside the configured collection bound")
            parts = value.split(separator, maximum)
            if len(parts) > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            return parts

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
                        raise ValueError("expected ASCII decimal digits")
                    return int(source, 10)
                raise TypeError("expected a whole number or decimal integer text")
            except (TypeError, ValueError, OverflowError):
                if fallback is not None:
                    return to_integer(fallback)
                raise

        def is_finite_value(value: Any) -> bool:
            if isinstance(value, bool):
                return False
            if isinstance(value, int):
                return True
            return isinstance(value, float) and math.isfinite(value)

        def to_int_value(value: Any) -> int:
            if isinstance(value, bool):
                raise TypeError("to_int() does not accept booleans")
            if isinstance(value, int):
                return value
            if isinstance(value, float):
                if not math.isfinite(value) or not value.is_integer():
                    raise ValueError("to_int() expects a finite whole number")
                return int(value)
            if isinstance(value, str):
                source = value.strip()
                digits = source[1:] if source[:1] in {"+", "-"} else source
                if not digits or not digits.isascii() or not digits.isdigit():
                    raise ValueError("expected ASCII decimal digits")
                if len(digits) > 4096:
                    raise ValueError("integer text exceeds the 4096-digit limit")
                return int(source, 10)
            raise TypeError("to_int() expects a whole number or decimal text")

        def to_float_value(value: Any) -> float:
            if isinstance(value, bool):
                raise TypeError("to_float() does not accept booleans")
            if isinstance(value, (int, float)):
                try:
                    converted = float(value)
                except OverflowError as error:
                    raise ValueError("to_float() expects a finite number") from error
            elif isinstance(value, str):
                source = value.strip()
                if not source or len(source) > 4096:
                    raise ValueError("text is empty or exceeds the 4096-character numeric limit")
                try:
                    converted = float(source)
                except ValueError as error:
                    raise ValueError("text must contain a valid decimal number") from error
            else:
                raise TypeError("to_float() expects a number or decimal text")
            if not math.isfinite(converted):
                raise ValueError("to_float() expects a finite number")
            return converted

        def parse_rfc3339_value(value: Any) -> datetime:
            if not isinstance(value, str):
                raise TypeError("parse_rfc3339() expects text")
            pattern = r"\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}(?:\.\d{1,6})?(?:Z|[+-]\d{2}:\d{2})"
            if re.fullmatch(pattern, value) is None:
                raise ValueError("timestamp must be RFC 3339 with an explicit timezone and at most six fractional digits")
            normalized = value[:-1] + "+00:00" if value.endswith("Z") else value
            try:
                parsed = datetime.fromisoformat(normalized)
            except ValueError as error:
                raise ValueError("timestamp is not a valid calendar date and time") from error
            if parsed.tzinfo is None or parsed.utcoffset() is None:
                raise ValueError("timestamp must include an explicit timezone")
            return parsed

        def parse_result(function: Callable[[Any], Any], value: Any) -> result_profile.ResultValue:
            try:
                return result_profile.ok(function(value))
            except (TypeError, ValueError, OverflowError) as error:
                return result_profile.err("RPR-PARSE-0001", str(error))

        def max_or(left: Any, right: Any) -> Any:
            if isinstance(left, bool) or isinstance(right, bool):
                raise TypeError("max_or() does not accept booleans")
            try:
                return left if left >= right else right
            except TypeError as error:
                raise TypeError("max_or() expects comparable values") from error

        def analysis_empty() -> dict[str, Any]:
            return {
                "total_lines": 0,
                "valid_lines": 0,
                "invalid_lines": 0,
                "by_service": {},
            }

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

        def make_stream(values: Any) -> StreamValue:
            source = sequence(values)
            token = Token("BUILTIN", "stream", 1, 1)
            return StreamValue(
                source,
                max_items=self.max_collection_items,
                on_step=lambda: self._tick(token),
            )

        def map_values(values: Any, function: Any) -> Any:
            callback(function)
            token = Token("BUILTIN", "map", 1, 1)
            if isinstance(values, StreamValue):
                return values.map(
                    lambda item: self._call(function, [item], token)
                )
            source = sequence(values)
            return self._map(source, callback, function)

        def filter_values(values: Any, function: Any) -> Any:
            callback(function)
            token = Token("BUILTIN", "filter", 1, 1)
            if isinstance(values, StreamValue):
                return values.filter(
                    lambda item: self._truthy(self._call(function, [item], token))
                )
            source = sequence(values)
            return self._keep(source, callback, function)

        def filter_entries(mapping: Any, function: Any) -> dict[Any, Any]:
            source = record_fields(mapping)
            if len(source) > self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            callback(function)
            token = Token("BUILTIN", "filter_entries", 1, 1)
            return {
                key: item
                for key, item in source.items()
                if self._truthy(self._call(function, [key, item], token))
            }

        def fold_values(values: Any, initial: Any, function: Any) -> Any:
            callback(function)
            token = Token("BUILTIN", "fold", 1, 1)
            result = initial
            if isinstance(values, StreamValue):
                # StreamValue.on_step already charges each source item.
                for item in values.iter_fused():
                    result = self._call(function, [result, item], token)
                return result
            source = sequence(values)
            return self._fold(source, initial, callback, function)

        def map_new() -> dict[Any, Any]:
            return {}

        def map_alter(mapping: Any, key: Any, function: Any) -> dict[Any, Any]:
            if not isinstance(mapping, dict):
                raise TypeError("map_alter() expects a map")
            if len(mapping) > self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            try:
                present = key in mapping
            except TypeError as error:
                raise TypeError("map_alter() key must be hashable") from error
            if not present and len(mapping) >= self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            callback(function)
            current = mapping.get(key)
            updated = self._call(
                function,
                [present, current],
                Token("BUILTIN", "map_alter", 1, 1),
            )
            # Commit only after the callback returns successfully.
            mapping[key] = updated
            return mapping

        def map_values_transform(mapping: Any, function: Any) -> dict[Any, Any]:
            if not isinstance(mapping, dict):
                raise TypeError("map_values() expects a map")
            if len(mapping) > self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            callback(function)
            token = Token("BUILTIN", "map_values", 1, 1)
            return {
                key: self._call(function, [value], token)
                for key, value in mapping.items()
            }

        def split_limit(value: Any, separator: Any, max_splits: Any) -> list[str]:
            value = self._require_text(value)
            separator = self._require_text(separator)
            if not separator:
                raise ValueError("split separator cannot be empty")
            if isinstance(max_splits, bool) or not isinstance(max_splits, int) or max_splits < 0:
                raise ValueError("max_splits must be a non-negative whole number")
            parts = value.split(separator, max_splits)
            if len(parts) > self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            if any(len(part) > self.max_text_length for part in parts):
                raise ValueError(
                    f"text length limit ({self.max_text_length}) exceeded"
                )
            return parts

        def is_finite_value(value: Any) -> bool:
            return (
                isinstance(value, (int, float))
                and not isinstance(value, bool)
                and (not isinstance(value, float) or math.isfinite(value))
            )

        def to_int_value(value: Any) -> int:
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
                    raise ValueError("expected ASCII decimal digits")
                return int(source, 10)
            raise TypeError("expected a whole number or decimal integer text")

        def to_float_value(value: Any) -> float:
            if isinstance(value, bool) or not isinstance(value, (int, float, str)):
                raise TypeError("expected a number or decimal text")
            try:
                result = float(value)
            except (TypeError, ValueError, OverflowError) as error:
                raise ValueError("expected finite decimal number text") from error
            if not math.isfinite(result):
                raise ValueError("number must be finite")
            return result

        def parse_result(parser: Callable[[Any], Any], value: Any) -> ResultValue:
            try:
                return ResultValue.ok(parser(value))
            except (TypeError, ValueError, OverflowError) as error:
                return ResultValue.err(str(error))

        def parse_rfc3339_value(value: Any) -> datetime:
            if not isinstance(value, str):
                raise TypeError("RFC 3339 timestamp must be text")
            source = value.strip()
            if not re.fullmatch(
                r"\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}(?:\.\d{1,6})?(?:Z|[+-]\d{2}:\d{2})",
                source,
            ):
                raise ValueError("expected RFC 3339 timestamp with explicit timezone and up to 6 fractional digits")
            normalized = source[:-1] + "+00:00" if source.endswith("Z") else source
            try:
                result = datetime.fromisoformat(normalized)
            except ValueError as error:
                raise ValueError("invalid RFC 3339 date or time") from error
            if result.tzinfo is None or result.utcoffset() is None:
                raise ValueError("RFC 3339 timestamp must include an explicit timezone")
            return result

        def make_stream(source: Any) -> StreamValue:
            token = Token("BUILTIN", "stream", 1, 1)
            return StreamValue(
                source,
                max_items=self.max_collection_items,
                on_step=lambda: self._tick(token),
            )

        def call_unary(function: Any, value: Any, name: str) -> Any:
            return self._call(function, [value], Token("BUILTIN", name, 1, 1))

        def map_values(values: Any, function: Any) -> Any:
            callback(function)
            token = Token("BUILTIN", "map", 1, 1)
            if isinstance(values, StreamValue):
                return values.map(lambda item: call_unary(function, item, "map"))
            source = sequence(values)
            result = []
            for item in source:
                self._tick(token)
                result.append(self._call(function, [item], token))
                if len(result) > self.max_collection_items:
                    raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            return result

        def filter_values(values: Any, function: Any) -> Any:
            callback(function)
            token = Token("BUILTIN", "filter", 1, 1)
            if isinstance(values, StreamValue):
                return values.filter(lambda item: call_unary(function, item, "filter"))
            source = sequence(values)
            result = []
            for item in source:
                self._tick(token)
                if self._call(function, [item], token):
                    result.append(item)
            return result

        def fold_values(values: Any, initial: Any, function: Any) -> Any:
            callback(function)
            token = Token("BUILTIN", "fold", 1, 1)
            result = initial
            source = values.iter_fused() if isinstance(values, StreamValue) else iter(sequence(values))
            for item in source:
                if not isinstance(values, StreamValue):
                    self._tick(token)
                result = self._call(function, [result, item], token)
            return result

        def map_new() -> dict[str, Any]:
            return {}

        def map_alter(value: Any, key: Any, function: Any) -> dict[str, Any]:
            if not isinstance(value, dict):
                raise TypeError("map_alter() expects a map")
            if not isinstance(key, str):
                raise TypeError("map_alter() key must be text")
            callback(function)
            present = key in value
            current = value.get(key)
            token = Token("BUILTIN", "map_alter", 1, 1)
            # Compute before assignment: a failing callback leaves the input map unchanged.
            updated = self._call(function, [present, current], token)
            value[key] = updated
            return value

        def map_values_transform(value: Any, function: Any) -> dict[str, Any]:
            fields = record_fields(value)
            callback(function)
            token = Token("BUILTIN", "map_values", 1, 1)
            transformed: dict[str, Any] = {}
            for key, item in fields.items():
                self._tick(token)
                transformed[key] = self._call(function, [item], token)
            return transformed

        def split_limit(value: Any, separator: Any, maximum_splits: Any) -> list[str]:
            value = self._require_text(value)
            separator = self._require_text(separator)
            maximum_splits = integer(maximum_splits, "maximum split count")
            if not separator:
                raise ValueError("split_limit() separator cannot be empty")
            if maximum_splits < 0:
                raise ValueError("split_limit() maximum split count cannot be negative")
            result = value.split(separator, maximum_splits)
            if len(result) > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            return result

        def is_finite_value(value: Any) -> bool:
            return _is_register_number(value)

        def to_int_value(value: Any) -> int:
            return to_integer(value)

        def to_float_value(value: Any) -> float:
            if isinstance(value, bool) or not isinstance(value, (int, float, str)):
                raise TypeError("expected a finite number or decimal numeric text")
            try:
                result = float(value)
            except (ValueError, OverflowError) as error:
                raise ValueError("text must contain a decimal number") from error
            if not math.isfinite(result):
                raise ValueError("number must be finite")
            return result

        def parse_rfc3339_value(value: Any) -> datetime:
            value = self._require_text(value)
            fractional = re.search(r"\.(\d+)(?=Z$|[+-]\d{2}:?\d{2}$)", value)
            if fractional is not None and len(fractional.group(1)) > 6:
                raise ValueError("fractional seconds must contain at most six digits")
            normalized = value[:-1] + "+00:00" if value.endswith("Z") else value
            try:
                parsed = datetime.fromisoformat(normalized)
            except ValueError as error:
                raise ValueError("invalid RFC 3339 timestamp") from error
            if parsed.tzinfo is None or parsed.utcoffset() is None:
                raise ValueError("RFC 3339 timestamp requires an explicit timezone")
            return parsed

        def parse_result(function: Callable[[Any], Any], value: Any) -> ResultValue:
            try:
                return ResultValue.ok(function(value))
            except (TypeError, ValueError, OverflowError) as error:
                return ResultValue.err(str(error))

        def max_or(values: Any, fallback: Any) -> Any:
            source = sequence(values)
            return max(source) if len(source) else fallback

        def analysis_empty() -> dict[str, Any]:
            return {
                "total_lines": 0,
                "valid_lines": 0,
                "invalid_lines": 0,
                "by_service": {},
                "errors": [],
            }


        def require_result(value: Any) -> ResultValue:
            if not isinstance(value, ResultValue):
                raise TypeError("expected a Result value")
            return value

        def require_option(value: Any) -> OptionValue:
            if not isinstance(value, OptionValue):
                raise TypeError("expected an Option value")
            return value

        def invoke_result_callback(function: Any, arguments: list[Any], name: str) -> Any:
            return self._call(function, arguments, Token("BUILTIN", name, 1, 1))

        def result_value(value: Any) -> Any:
            result = require_result(value)
            if not result.succeeded:
                assert result.error is not None
                raise ReaperRuntimeError(f"cannot unwrap Err ({result.error.code}: {result.error.message})")
            return result.value

        def result_error(value: Any) -> Any:
            result = require_result(value)
            error = result_profile.result_error(result)
            if error is None:
                return None
            # Preserve the historical message-only Err form used by the
            # evolution pack and strict conversion helpers.
            if error.code in {"RPR-EVO-0001", "RPR-PARSE-0001"}:
                return error.message
            return error.as_dict()

        def result_context(value: Any) -> Any:
            return result_profile.result_context(require_result(value))

        def make_error_result(*arguments: Any) -> result_profile.ResultValue:
            if len(arguments) == 1:
                return result_profile.err("RPR-EVO-0001", self._display(arguments[0]))
            return result_profile.err(*arguments)

        def option_value(value: Any) -> Any:
            option = require_option(value)
            if not option.is_some:
                raise ValueError("option_value() cannot unwrap None")
            return option.value

        def option_or(value: Any, fallback: Any) -> Any:
            option = require_option(value)
            return option.value if option.is_some else fallback

        def option_is_some(value: Any) -> bool:
            return isinstance(value, OptionValue) and value.is_some

        def option_is_none(value: Any) -> bool:
            return value is None or (isinstance(value, OptionValue) and not value.is_some)

        def option_coalesce(value: Any, fallback: Any) -> Any:
            if isinstance(value, OptionValue):
                return value.value if value.is_some else fallback
            return fallback if value is None else value

        def result_map_builtin(value: Any, function: Any) -> result_profile.ResultValue:
            return result_profile.result_map(
                require_result(value),
                function,
                lambda callback_fn, arguments: invoke_result_callback(callback_fn, arguments, "result_map"),
            )

        def result_bind_builtin(value: Any, function: Any) -> result_profile.ResultValue:
            return result_profile.result_and_then(
                require_result(value),
                function,
                lambda callback_fn, arguments: invoke_result_callback(callback_fn, arguments, "result_bind"),
            )

        def result_recover_builtin(value: Any, function: Any) -> result_profile.ResultValue:
            return result_profile.result_recover(
                require_result(value),
                function,
                lambda callback_fn, arguments: invoke_result_callback(callback_fn, arguments, "result_recover"),
            )

        def result_map_error(value: Any, function: Any) -> result_profile.ResultValue:
            result = require_result(value)
            if result.succeeded:
                return result
            assert result.error is not None
            mapped = invoke_result_callback(function, [result.error.as_dict()], "map_err")
            return result_profile.err(
                result.error.code,
                self._display(mapped),
                result.error.details,
                result.context,
            )

        def result_try_call(function: Any, *arguments: Any) -> result_profile.ResultValue:
            try:
                return result_profile.ok(
                    invoke_result_callback(function, list(arguments), "try_call")
                )
            except (ReaperRuntimeError, TypeError, ValueError, OverflowError) as error:
                return result_profile.err("RPR-CALL-0001", str(error))

        def result_unwrap_or(value: Any, fallback: Any) -> Any:
            return result_profile.result_or(require_result(value), fallback)

        def zip_results(values: list[Any]) -> result_profile.ResultValue:
            results = [require_result(value) for value in values]
            for result in results:
                if not result.succeeded:
                    return result
            context = next((result.context for result in results if result.context is not None), None)
            return result_profile.ok([result.value for result in results], context)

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

        def make_stream(values: Any) -> StreamValue:
            if isinstance(values, StreamValue):
                return values
            if isinstance(values, dict):
                raise TypeError("stream() does not accept a map; stream its values explicitly")
            return StreamValue(
                sequence(values),
                max_items=self.max_collection_items,
                on_step=lambda: self._tick(Token("BUILTIN", "stream", 1, 1)),
            )

        def map_values(values: Any, function: Any) -> Any:
            callback(function)
            token = Token("BUILTIN", "map", 1, 1)
            if isinstance(values, StreamValue):
                return values.map(lambda item: self._call(function, [item], token))
            source = sequence(values)
            result: list[Any] = []
            for item in source:
                self._tick(token)
                result.append(self._call(function, [item], token))
            return result

        def filter_values(values: Any, function: Any) -> Any:
            callback(function)
            token = Token("BUILTIN", "filter", 1, 1)
            if isinstance(values, StreamValue):
                return values.filter(
                    lambda item: self._truthy(self._call(function, [item], token))
                )
            source = sequence(values)
            result: list[Any] = []
            for item in source:
                self._tick(token)
                if self._truthy(self._call(function, [item], token)):
                    result.append(item)
            return result

        def fold_values(values: Any, initial: Any, function: Any) -> Any:
            callback(function)
            token = Token("BUILTIN", "fold", 1, 1)
            result = initial
            source = values.iter_fused() if isinstance(values, StreamValue) else sequence(values)
            for item in source:
                if not isinstance(values, StreamValue):
                    self._tick(token)
                result = self._call(function, [result, item], token)
            return result

        def map_new() -> dict[str, Any]:
            return {}

        def map_alter(mapping: Any, key: Any, function: Any) -> dict[str, Any]:
            if not isinstance(mapping, dict):
                raise TypeError("map_alter() expects a map")
            if not isinstance(key, str):
                raise TypeError("map_alter() key must be text")
            callback(function)
            token = Token("BUILTIN", "map_alter", 1, 1)
            present = key in mapping
            current = mapping.get(key)
            # Copy-on-write: callback errors cannot mutate the caller's map.
            replacement = self._call(function, [present, current], token)
            updated = dict(mapping)
            updated[key] = replacement
            return updated

        def map_values_transform(mapping: Any, function: Any) -> dict[str, Any]:
            if not isinstance(mapping, dict):
                raise TypeError("map_values() expects a map")
            callback(function)
            if len(mapping) > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            token = Token("BUILTIN", "map_values", 1, 1)
            result: dict[str, Any] = {}
            for key, value in mapping.items():
                self._tick(token)
                result[key] = self._call(function, [key, value], token)
            return result

        def split_limit(value: Any, separator: Any, maximum: Any) -> list[str]:
            value = self._require_text(value)
            separator = self._require_text(separator)
            if not separator:
                raise ValueError("split_limit() separator cannot be empty")
            if isinstance(maximum, bool) or not isinstance(maximum, int) or maximum < 0:
                raise ValueError("split_limit() maximum must be a non-negative whole number")
            result = value.split(separator, maximum)
            if len(result) > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            return result

        def is_finite_value(value: Any) -> bool:
            return (
                isinstance(value, (int, float))
                and not isinstance(value, bool)
                and math.isfinite(value)
            )

        def to_int_value(value: Any) -> int:
            if isinstance(value, bool):
                raise TypeError("boolean is not an integer")
            if isinstance(value, int):
                return value
            if isinstance(value, float):
                if not math.isfinite(value) or not value.is_integer():
                    raise ValueError("number must be a finite whole number")
                return int(value)
            if not isinstance(value, str):
                raise TypeError("expected ASCII decimal digits")
            source = value.strip()
            digits = source[1:] if source[:1] in {"+", "-"} else source
            if not digits or not digits.isascii() or not digits.isdigit():
                raise ValueError("expected ASCII decimal digits")
            return int(source, 10)

        def to_float_value(value: Any) -> float:
            if isinstance(value, bool):
                raise TypeError("boolean is not a real number")
            if isinstance(value, (int, float)):
                result = float(value)
            elif isinstance(value, str):
                source = value.strip()
                if not source:
                    raise ValueError("expected finite decimal number")
                result = float(source)
            else:
                raise TypeError("expected finite decimal number")
            if not math.isfinite(result):
                raise ValueError("expected finite decimal number")
            return result

        def parse_rfc3339_value(value: Any) -> datetime:
            if not isinstance(value, str) or not value.strip():
                raise TypeError("expected RFC3339 date-time text")
            source = value.strip()
            fractional = re.search(r"\.(\d+)(?=(?:Z|[+-]\d{2}:?\d{2})$)", source)
            if fractional is not None and len(fractional.group(1)) > 6:
                raise ValueError("RFC3339 fractional seconds precision cannot exceed six digits")
            normalized = source[:-1] + "+00:00" if source.endswith("Z") else source
            try:
                parsed = datetime.fromisoformat(normalized)
            except ValueError as error:
                raise ValueError("expected valid RFC3339 date-time") from error
            if parsed.tzinfo is None or parsed.utcoffset() is None:
                raise ValueError("RFC3339 date-time must include a timezone")
            return parsed

        def parse_result(function: Callable[[Any], Any], value: Any) -> ResultValue:
            try:
                return ResultValue.ok(function(value))
            except (TypeError, ValueError, OverflowError) as error:
                return ResultValue.err(str(error))

        def max_or(left: Any, right: Any) -> Any:
            if isinstance(left, bool) or isinstance(right, bool):
                raise TypeError("max_or() expects comparable non-boolean values")
            return max(left, right)

        def analysis_empty() -> dict[str, Any]:
            return {"total_lines": 0, "by_service": {}}

        register("ok", ResultValue.ok, 1, 1)
        register("err", ResultValue.err, 1, 1)
        register("some", OptionValue.some, 1, 1)
        register("none", OptionValue.none, 0, 0)
        # Capitalized constructor spellings align values with the match-pattern syntax.
        register("Ok", ResultValue.ok, 1, 1)
        register("Err", ResultValue.err, 1, 1)
        register("Some", OptionValue.some, 1, 1)
        register("None", OptionValue.none, 0, 0)
        register("result_is_ok", lambda value: require_result(value).is_ok, 1, 1)
        register("result_is_err", lambda value: not require_result(value).is_ok, 1, 1)
        register("result_value", result_value, 1, 1)
        register("result_error", result_error, 1, 1)
        register("result_context", result_context, 1, 1)
        register("result_map", result_map_builtin, 2, 2)
        register("result_bind", result_bind_builtin, 2, 2)
        register("result_and_then", result_bind_builtin, 2, 2)
        register("result_recover", result_recover_builtin, 2, 2)
        register("result_or", result_unwrap_or, 2, 2)
        register("unwrap", result_value, 1, 1)
        register("unwrap_or", result_unwrap_or, 2, 2)
        register("recover", result_unwrap_or, 2, 2)
        register("try_call", result_try_call, 1, 9)
        register("map_ok", result_map_builtin, 2, 2)
        register("map_err", result_map_error, 2, 2)
        register("zip_ok", lambda left, right: zip_results([left, right]), 2, 2)
        register("zip3_ok", lambda first, second, third: zip_results([first, second, third]), 3, 3)
        register("request_context", result_profile.request_context, 1, 4)
        register("context_get", result_profile.context_get, 2, 2)
        register("context_with", result_profile.context_with, 3, 3)
        register("context_to_map", result_profile.context_to_map, 1, 1)
        register("option_is_some", option_is_some, 1, 1)
        register("option_is_none", option_is_none, 1, 1)
        register("option_value", option_value, 1, 1)
        register("option_or", option_or, 2, 2)
        register("some", OptionValue.some, 1, 1)
        register("none", OptionValue.none, 0, 0)
        register("is_some", option_is_some, 1, 1)
        register("is_none", option_is_none, 1, 1)
        register("some_value", option_value, 1, 1)
        register("coalesce", option_coalesce, 2, 2)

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
        register("keys", map_keys, 1, 1)
        register("values", map_values_list, 1, 1)
        register("entries", map_entries, 1, 1)
        register("get", map_get, 2, 3)
        register("has_key", map_has_key, 2, 2)
        register("put", map_put, 3, 3)
        register("set_path", set_path, 3, 3)
        register("list_set", list_set, 3, 3)
        register("merge", map_merge, 2, 2)
        register("pick", map_pick, 2, 2)
        register("omit", map_omit, 2, 2)
        register("from_entries", map_from_entries, 1, 1)
        register("filter_entries", filter_entries, 2, 2)
        register("kind", value_kind, 1, 1)
        register("range", bounded_range, 1, 3)
        register("push", push, 2, 2)
        register("concat", concat, 0, None)
        register("extend", extend, 2, 2)
        register("first", lambda values: _first(sequence(values)), 1, 1)
        register("rest", lambda values: sequence(values)[1:], 1, 1)
        register("sum", lambda values: _sum(sequence(values)), 1, 1)
        register("sorted", lambda values, *options: self._sorted(sequence(values), callback, *options), 1, 3)
        register("sort", lambda values, *options: self._sorted(sequence(values), callback, *options), 1, 3)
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
        register("to_float", to_float_value, 1, 1)
        register("try_int", lambda value: parse_result(to_integer, value), 1, 1)
        register("try_float", lambda value: parse_result(to_float_value, value), 1, 1)
        register("parse_rfc3339", parse_rfc3339_value, 1, 1)
        register("try_rfc3339", lambda value: parse_result(parse_rfc3339_value, value), 1, 1)
        register("max_or", max_or, 2, 2)
        register("analysis_empty", analysis_empty, 0, 0)
        register("chunk", lambda values, width: self._chunk(sequence(values), width), 2, 2)
        register("take", lambda values, count: self._take(sequence(values), count), 2, 2)
        register("drop", lambda values, count: self._drop(sequence(values), count), 2, 2)
        register("flatten", lambda values: self._flatten(sequence(values)), 1, 1)
        register("reverse", lambda values: values[::-1] if isinstance(values, str) else list(reversed(sequence(values))), 1, 1)
        register("unique", lambda values: self._unique(sequence(values)), 1, 1)
        register("split", self._split_text, 2, 2)
        register("trim", lambda value: self._require_text(value).strip(), 1, 1)
        register("lower", lambda value: self._require_text(value).lower(), 1, 1)
        register("upper", lambda value: self._require_text(value).upper(), 1, 1)
        register("replace", self._replace_text, 3, 4)
        register("contains", self._contains, 2, 2)
        register("starts_with", self._starts_with, 2, 2)
        register("ends_with", self._ends_with, 2, 2)
        def json_encode(value: Any) -> str:
            try:
                encoded = json.dumps(
                    value, ensure_ascii=False, sort_keys=True,
                    separators=(",", ":"), allow_nan=False,
                )
            except (TypeError, ValueError, OverflowError) as error:
                raise ValueError(f"value cannot be encoded as finite JSON: {error}") from error
            if len(encoded) > self.max_text_length:
                raise ValueError("encoded JSON exceeds the configured text limit")
            return encoded

        def json_decode(value: Any) -> Any:
            if not isinstance(value, str):
                raise TypeError("json_decode expects text")
            if len(value) > self.max_text_length:
                raise ValueError("JSON text exceeds the configured text limit")
            def unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
                result: dict[str, Any] = {}
                for key, item in pairs:
                    if key in result:
                        raise ValueError(f"duplicate JSON key: {key}")
                    result[key] = item
                return result
            def reject_constant(name: str) -> Any:
                raise ValueError(f"non-finite JSON number is not permitted: {name}")
            try:
                return json.loads(value, object_pairs_hook=unique_object, parse_constant=reject_constant)
            except json.JSONDecodeError as error:
                raise ValueError(f"invalid JSON text: {error}") from error

        def bounded_crypto_text(value: Any, label: str) -> str:
            source = self._require_text(value)
            if len(source) > self.max_text_length:
                raise ValueError(f"{label} exceeds the configured text limit")
            return source

        def sha256_text(value: Any) -> str:
            source = bounded_crypto_text(value, "SHA-256 input")
            return hashlib.sha256(source.encode("utf-8")).hexdigest()

        def hmac_sha256_text(key: Any, value: Any) -> str:
            key_bytes = bounded_crypto_text(key, "HMAC key").encode("utf-8")
            value_bytes = bounded_crypto_text(value, "HMAC input").encode("utf-8")
            return hmac.new(key_bytes, value_bytes, hashlib.sha256).hexdigest()

        def constant_time_text_equal(left: Any, right: Any) -> bool:
            left_bytes = bounded_crypto_text(left, "comparison input").encode("utf-8")
            right_bytes = bounded_crypto_text(right, "comparison input").encode("utf-8")
            return hmac.compare_digest(left_bytes, right_bytes)

        def secure_random_hex(byte_count: Any) -> str:
            if isinstance(byte_count, bool) or not isinstance(byte_count, int):
                raise TypeError("secure_random_hex byte count must be a whole integer")
            byte_count = int(byte_count)
            if not 1 <= byte_count <= 4096:
                raise ValueError("secure_random_hex byte count must be in 1..4096")
            if byte_count * 2 > self.max_text_length:
                raise ValueError("secure random output exceeds the configured text limit")
            return secrets.token_hex(byte_count)

        def secure_random_int(lower: Any, upper: Any) -> int:
            if (
                isinstance(lower, bool) or not isinstance(lower, int)
                or isinstance(upper, bool) or not isinstance(upper, int)
            ):
                raise TypeError("secure_random_int bounds must be whole integers")
            lower = int(lower)
            upper = int(upper)
            width = upper - lower
            if width < 1 or width > (1 << 63):
                raise ValueError("secure_random_int requires an exclusive upper bound and a range no larger than 2^63")
            return lower + secrets.randbelow(width)

        def secure_random_token(byte_count: Any = 32) -> str:
            if isinstance(byte_count, bool) or not isinstance(byte_count, int):
                raise TypeError("secure_random_token byte count must be a whole integer")
            byte_count = int(byte_count)
            if not 1 <= byte_count <= 4096:
                raise ValueError("secure_random_token byte count must be in 1..4096")
            token = secrets.token_urlsafe(byte_count)
            if len(token) > self.max_text_length:
                raise ValueError("secure random token exceeds the configured text limit")
            return token

        def unix_time_ns() -> int:
            return time.time_ns()

        def monotonic_time_ns() -> int:
            return time.monotonic_ns()

        def sleep_ms(milliseconds: Any) -> None:
            if (
                isinstance(milliseconds, bool)
                or not isinstance(milliseconds, int)
                or not 0 <= int(milliseconds) <= 60_000
            ):
                raise ValueError("sleep_ms accepts an integer duration in 0..60000 milliseconds")
            time.sleep(int(milliseconds) / 1000)

        def utc_now_rfc3339() -> str:
            return datetime.now(timezone.utc).isoformat(timespec="microseconds").replace("+00:00", "Z")

        register("sha256_text", sha256_text, 1, 1)
        register("hmac_sha256_text", hmac_sha256_text, 2, 2)
        register("constant_time_text_equal", constant_time_text_equal, 2, 2)
        register("secure_random_hex", secure_random_hex, 1, 1)
        register("secure_random_int", secure_random_int, 2, 2)
        register("secure_random_token", secure_random_token, 0, 1)
        register("unix_time_ns", unix_time_ns, 0, 0)
        register("monotonic_time_ns", monotonic_time_ns, 0, 0)
        register("sleep_ms", sleep_ms, 1, 1)
        register("utc_now_rfc3339", utc_now_rfc3339, 0, 0)

        register("program_args", lambda: list(self.program_arguments), 0, 0)
        register("args", lambda: list(self.program_arguments), 0, 0)
        register("json_encode", json_encode, 1, 1)
        register("json_decode", json_decode, 1, 1)
        # Stable 0.1 spellings remain aliases of the bounded 0.2 implementations.
        register("json_text", json_encode, 1, 1)
        register("json_parse", json_decode, 1, 1)
        register("min", lambda values: compatibility_extreme(values, "min", False), 1, 1)
        register("max", lambda values: compatibility_extreme(values, "max", True), 1, 1)
        register("abs", lambda value: abs(compatibility_number("abs", value)), 1, 1)
        register("floor", lambda value: math.floor(compatibility_number("floor", value)), 1, 1)
        register("sqrt", lambda value: math.sqrt(compatibility_number("sqrt", value)), 1, 1)
        register("say", lambda *values: self.output(" ".join(self._display(v) for v in values)), 1, None)
        register("ask", lambda prompt: input(self._display(prompt)), 1, 1)
        register("assert", self._assert, 1, 2)
        register("token_catalog", lambda *group: token_catalog(group[0] if group else None), 0, 1)
        register("token_info", token_info, 1, 1)
        register("token_is_reserved", token_is_reserved, 1, 1)

        def research_kernel_catalog(area_id: Any = None) -> list[dict[str, Any]]:
            from .research_math_contracts import load_research_math_catalog

            if area_id is not None and not isinstance(area_id, str):
                raise TypeError("research_kernel_catalog area id must be text")
            catalog = load_research_math_catalog()
            result: list[dict[str, Any]] = []
            for area in catalog["areas"]:
                if area_id is not None and area["id"] != area_id:
                    continue
                result.append({
                    "id": area["id"],
                    "name": area["name"],
                    "problem_status": area["problem_status"],
                    "claim_boundary": area["claim_boundary"],
                    "functions": [
                        {
                            "id": function["id"],
                            "api": function["api"],
                            "arguments": function["args"],
                            "returns": function["returns"],
                            "effect": function["effect"],
                            "evidence": function["evidence"],
                        }
                        for function in area["functions"]
                    ],
                })
            return result

        def research_kernel_plan(function_id: Any, arguments: Any) -> dict[str, Any]:
            from .research_math_contracts import (
                ResearchContractError,
                find_math_kernel,
                prepare_math_kernel_call,
            )

            if not isinstance(function_id, str):
                raise TypeError("research_kernel_plan function id must be text")
            if isinstance(arguments, dict):
                normalized = arguments
            elif isinstance(arguments, (list, tuple)):
                function = find_math_kernel(function_id)
                specs = function["args"]
                if len(arguments) != len(specs):
                    raise ValueError(
                        f"{function_id} expects {len(specs)} positional argument(s), got {len(arguments)}"
                    )
                normalized = {
                    spec["name"]: value for spec, value in zip(specs, arguments)
                }
            else:
                raise TypeError("research_kernel_plan arguments must be a map or positional list")

            try:
                return prepare_math_kernel_call(function_id, normalized).to_payload()
            except ResearchContractError:
                raise

        register("research_kernel_catalog", research_kernel_catalog, 0, 1)
        register("research_kernel_plan", research_kernel_plan, 2, 2)

        register("_456_register", self.neuro456.register, 7, 7)
        register("_456_dispatch", self.neuro456.dispatch, 2, 2)
        register("_456_catalog", self.neuro456.catalog, 0, 0)
        register("_456_inspect", self.neuro456.inspect, 0, 0)
        register("_456_enable", self.neuro456.enable, 2, 2)
        register("_456_reset_state", self.neuro456.reset_state, 0, 0)

        register("_contract_graph_check", self.system_functions.contract_graph_check, 1, 1)
        register("_arena_slot", self.system_functions.arena_slot, 2, 2)
        register("_worker_budget", self.system_functions.worker_budget, 5, 5)
        register("_diff_reconcile", self.system_functions.diff_reconcile, 3, 3)
        register("_reconcile_apply", self.system_functions.reconcile_apply, 3, 3)
        register("_ephemeral_match", self.system_functions.ephemeral_match, 2, 2)
        register("_guarded_mutation", self.system_functions.guarded_mutation, 5, 5)
        register("_revision_log", self.system_functions.revision_log, 0, 0)
        register("_lease_window", self.system_functions.lease_window, 3, 3)
        register("_latency_measure", self.system_functions.latency_measure, 3, 3)
        register("_latency_report", self.system_functions.latency_report, 0, 0)
        register("_latency_reset", self.system_functions.latency_reset, 0, 0)
        register("_local_only_check", self.system_functions.local_only_check, 3, 3)
        register("_rollback_plan_check", self.system_functions.rollback_plan_check, 3, 3)

        def consent_check(token: Any, subject: Any, purpose: Any, scope: Any) -> bool:
            if self.consent_authority is None:
                raise ReaperRuntimeError(
                    "consent_check requires a host-injected ConsentAuthority"
                )
            if not all(isinstance(value, str) for value in (subject, purpose, scope)):
                raise TypeError("consent_check subject, purpose and scope must be text")
            return self.consent_authority.verify(
                token, subject=subject, purpose=purpose, scope=scope
            )

        def consent_revoke(token: Any) -> bool:
            if self.consent_authority is None:
                raise ReaperRuntimeError(
                    "consent_revoke requires a host-injected ConsentAuthority"
                )
            return self.consent_authority.revoke(token)

        register("consent_check", consent_check, 4, 4)
        register("consent_revoke", consent_revoke, 1, 1)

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

        def database_disabled() -> Any:
            return result_profile.err(
                "DB-FFI-DISABLED",
                "SQLite access is disabled; run Reaper with --allow-native-ffi",
                {"capability": "native-ffi", "library": "libsqlite3"},
            )

        def database_open(path: Any, flags: Any = None) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(path, str):
                return result_profile.err("DB-CONNECTION", "database path must be text")
            opened = sqlite_database.open_database(path, flags=flags)
            if opened.succeeded and isinstance(opened.value, sqlite_database.Connection):
                self._database_handles.append(opened.value)
            return opened

        def database_close(handle: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if isinstance(handle, sqlite_database.Connection):
                return handle.close()
            if isinstance(handle, sqlite_database.Statement):
                return handle.close()
            return result_profile.err("DB-CLOSED", "database_close expects a Connection or Stmt handle")

        def database_prepare(handle: Any, sql: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(sql, str):
                return result_profile.err("DB-QUERY", "SQL must be text")
            if isinstance(handle, (sqlite_database.Connection, sqlite_database.Transaction)):
                return handle.prepare(sql)
            return result_profile.err("DB-CLOSED", "database_prepare expects a Connection or Transaction handle")

        def database_exec(handle: Any, sql: Any, params: Any = ()) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(sql, str):
                return result_profile.err("DB-QUERY", "SQL must be text")
            if isinstance(handle, (sqlite_database.Connection, sqlite_database.Transaction)):
                return handle.exec(sql, params)
            return result_profile.err("DB-CLOSED", "database_exec expects a Connection or Transaction handle")

        def database_query(handle: Any, sql: Any, params: Any = ()) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(sql, str):
                return result_profile.err("DB-QUERY", "SQL must be text")
            if isinstance(handle, (sqlite_database.Connection, sqlite_database.Transaction)):
                return handle.query(sql, params)
            return result_profile.err("DB-CLOSED", "database_query expects a Connection or Transaction handle")

        def database_bind(statement: Any, index: Any, value: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-BIND", "database_bind expects a Stmt handle")
            return statement.bind(index, value)

        def database_bind_sqlite(statement: Any, index: Any, value: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-BIND", "database_bind_sqlite expects a Stmt handle")
            return statement.bind_sqlite(index, value)

        def database_bind_all(statement: Any, params: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-BIND", "database_bind_all expects a Stmt handle")
            return statement.bind_all(params)

        def database_step(statement: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-QUERY", "database_step expects a Stmt handle")
            return statement.step()

        def database_reset(statement: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-CLOSED", "database_reset expects a Stmt handle")
            return statement.reset()

        def database_clear_bindings(statement: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-CLOSED", "database_clear_bindings expects a Stmt handle")
            return statement.clear_bindings()

        def database_finalize(statement: Any) -> Any:
            return database_close(statement)

        def database_stmt_exec(statement: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-QUERY", "database_stmt_exec expects a Stmt handle")
            return statement.exec()

        def database_stmt_query(statement: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-QUERY", "database_stmt_query expects a Stmt handle")
            return statement.query()

        def database_changes(handle: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if isinstance(handle, sqlite_database.Transaction):
                try:
                    handle._ensure_active()
                except Exception as error:
                    return result_profile.err("DB-TRANSACTION", str(error))
                return handle.connection.changes()
            if isinstance(handle, sqlite_database.Connection):
                return handle.changes()
            return result_profile.err("DB-CLOSED", "database_changes expects a Connection or Transaction handle")

        def database_errmsg(handle: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(handle, sqlite_database.Connection):
                return result_profile.err("DB-CLOSED", "database_errmsg expects a Connection handle")
            return handle.errmsg()

        def database_begin_transaction(handle: Any, immediate: Any = False) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(handle, sqlite_database.Connection):
                return result_profile.err("DB-TRANSACTION", "begin_transaction expects a Connection handle")
            return handle.begin_transaction(immediate)

        def database_transaction(handle: Any, function: Any, immediate: Any = False) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(handle, sqlite_database.Connection):
                return result_profile.err("DB-TRANSACTION", "transaction expects a Connection handle")
            if not isinstance(immediate, bool):
                return result_profile.err("DB-TRANSACTION", "immediate must be boolean")
            callback(function)
            return handle.transaction(
                lambda transaction: self._call(
                    function, [transaction], Token("BUILTIN", "database_transaction", 1, 1)
                ),
                immediate=immediate,
            )

        def database_commit(transaction: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(transaction, sqlite_database.Transaction):
                return result_profile.err("DB-TRANSACTION", "commit expects a Transaction handle")
            return transaction.commit()

        def database_rollback(transaction: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(transaction, sqlite_database.Transaction):
                return result_profile.err("DB-TRANSACTION", "rollback expects a Transaction handle")
            return transaction.rollback()

        def database_row_get(row: Any, index: Any) -> Any:
            if not isinstance(row, sqlite_database.Row):
                return result_profile.err("DB-DECODE", "row_get expects a Row")
            return row.get(index)

        def database_row_get_by_name(row: Any, name: Any) -> Any:
            if not isinstance(row, sqlite_database.Row):
                return result_profile.err("DB-DECODE", "row_get_by_name expects a Row")
            return row.get_by_name(name)

        def database_row_get_text(row: Any, name: Any) -> Any:
            if not isinstance(row, sqlite_database.Row):
                return result_profile.err("DB-DECODE", "row_get_text expects a Row")
            return row.get_text(name)

        def database_row_get_int64(row: Any, name: Any) -> Any:
            if not isinstance(row, sqlite_database.Row):
                return result_profile.err("DB-DECODE", "row_get_int64 expects a Row")
            return row.get_int64(name)

        def database_row_get_opt_text(row: Any, name: Any) -> Any:
            if not isinstance(row, sqlite_database.Row):
                return result_profile.err("DB-DECODE", "row_get_opt_text expects a Row")
            return row.get_opt_text(name)

        def database_ffi_column_count(statement: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-DECODE", "column_count expects a Stmt handle")
            return statement.column_count()

        def database_ffi_column_name(statement: Any, index: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-DECODE", "column_name expects a Stmt handle")
            return statement.column_name(index)

        def database_ffi_column_type(statement: Any, index: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-DECODE", "column_type expects a Stmt handle")
            return statement.column_type(index)

        def database_ffi_column_value(statement: Any, index: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-DECODE", "column_value expects a Stmt handle")
            return statement.column_value(index)

        def database_ffi_bind_int64(statement: Any, index: Any, value: Any) -> Any:
            try:
                typed = sqlite_database.SqlValue.int(value)
            except (TypeError, ValueError) as error:
                return result_profile.err("DB-BIND", str(error))
            return database_bind_sqlite(statement, index, typed)

        def database_ffi_bind_double(statement: Any, index: Any, value: Any) -> Any:
            try:
                typed = sqlite_database.SqlValue.float(value)
            except (TypeError, ValueError) as error:
                return result_profile.err("DB-BIND", str(error))
            return database_bind_sqlite(statement, index, typed)

        def database_ffi_bind_null(statement: Any, index: Any) -> Any:
            return database_bind_sqlite(statement, index, sqlite_database.SqlValue.null())

        def database_ffi_bind_text(statement: Any, index: Any, value: Any) -> Any:
            try:
                typed = sqlite_database.SqlValue.text(value)
            except (TypeError, ValueError) as error:
                return result_profile.err("DB-BIND", str(error))
            return database_bind_sqlite(statement, index, typed)

        def database_ffi_bind_blob(statement: Any, index: Any, value: Any) -> Any:
            try:
                typed = sqlite_database.SqlValue.blob(value)
            except (TypeError, ValueError) as error:
                return result_profile.err("DB-BIND", str(error))
            return database_bind_sqlite(statement, index, typed)

        def database_ffi_column_as(statement: Any, index: Any, kind: str) -> Any:
            value = database_ffi_column_value(statement, index)
            if not isinstance(value, result_profile.ResultValue) or not value.succeeded:
                return value
            converters = {
                "int64": value.value.as_int,
                "double": value.value.as_float,
                "text": value.value.as_text,
                "blob": value.value.as_blob,
            }
            return converters[kind]()

        def database_ffi_column_bytes(statement: Any, index: Any) -> Any:
            if not self.allow_native_ffi:
                return database_disabled()
            if not isinstance(statement, sqlite_database.Statement):
                return result_profile.err("DB-DECODE", "column_bytes expects a Stmt handle")
            return statement.column_bytes(index)

        register("database_info", sqlite_database.database_info, 0, 0)
        register("database_symbols", sqlite_database.database_symbols, 0, 0)
        register("database_open", database_open, 1, 2)
        register("database_close", database_close, 1, 1)
        register("database_prepare", database_prepare, 2, 2)
        register("database_exec", database_exec, 2, 3)
        register("database_query", database_query, 2, 3)
        register("database_bind", database_bind, 3, 3)
        register("database_bind_sqlite", database_bind_sqlite, 3, 3)
        register("database_bind_all", database_bind_all, 2, 2)
        register("database_step", database_step, 1, 1)
        register("database_reset", database_reset, 1, 1)
        register("database_clear_bindings", database_clear_bindings, 1, 1)
        register("database_finalize", database_finalize, 1, 1)
        register("database_stmt_exec", database_stmt_exec, 1, 1)
        register("database_stmt_query", database_stmt_query, 1, 1)
        register("database_changes", database_changes, 1, 1)
        register("database_errmsg", database_errmsg, 1, 1)
        register("database_begin_transaction", database_begin_transaction, 1, 2)
        register("database_transaction", database_transaction, 2, 3)
        register("database_commit", database_commit, 1, 1)
        register("database_rollback", database_rollback, 1, 1)
        register("database_sql_null", sqlite_database.SqlValue.null, 0, 0)
        register("database_sql_int", sqlite_database.SqlValue.int, 1, 1)
        register("database_sql_float", sqlite_database.SqlValue.float, 1, 1)
        register("database_sql_text", sqlite_database.SqlValue.text, 1, 1)
        register("database_sql_blob", sqlite_database.SqlValue.blob, 1, 1)
        register("database_sql_value", sqlite_database.SqlValue.coerce, 1, 1)
        register("database_sql_kind", lambda value: value.type_name() if isinstance(value, sqlite_database.SqlValue) else result_profile.err("DB-DECODE", "sql_kind expects a SqlValue"), 1, 1)
        register("database_row_get", database_row_get, 2, 2)
        register("database_row_get_by_name", database_row_get_by_name, 2, 2)
        register("database_row_get_text", database_row_get_text, 2, 2)
        register("database_row_get_int64", database_row_get_int64, 2, 2)
        register("database_row_get_opt_text", database_row_get_opt_text, 2, 2)
        register("database_ffi_open_v2", database_open, 2, 2)
        register("database_ffi_close_v2", database_close, 1, 1)
        register("database_ffi_prepare_v2", database_prepare, 2, 2)
        register("database_ffi_bind_int64", database_ffi_bind_int64, 3, 3)
        register("database_ffi_bind_double", database_ffi_bind_double, 3, 3)
        register("database_ffi_bind_null", database_ffi_bind_null, 2, 2)
        register("database_ffi_bind_text", database_ffi_bind_text, 3, 3)
        register("database_ffi_bind_blob", database_ffi_bind_blob, 3, 3)
        register("database_ffi_step", database_step, 1, 1)
        register("database_ffi_changes", database_changes, 1, 1)
        register("database_ffi_errmsg", database_errmsg, 1, 1)
        register("database_ffi_finalize", database_finalize, 1, 1)
        register("database_ffi_reset", database_reset, 1, 1)
        register("database_ffi_clear_bindings", database_clear_bindings, 1, 1)
        register("database_ffi_column_count", database_ffi_column_count, 1, 1)
        register("database_ffi_column_name", database_ffi_column_name, 2, 2)
        register("database_ffi_column_type", database_ffi_column_type, 2, 2)
        register("database_ffi_column_value", database_ffi_column_value, 2, 2)
        register("database_ffi_column_int64", lambda statement, index: database_ffi_column_as(statement, index, "int64"), 2, 2)
        register("database_ffi_column_double", lambda statement, index: database_ffi_column_as(statement, index, "double"), 2, 2)
        register("database_ffi_column_text", lambda statement, index: database_ffi_column_as(statement, index, "text"), 2, 2)
        register("database_ffi_column_blob", lambda statement, index: database_ffi_column_as(statement, index, "blob"), 2, 2)
        register("database_ffi_column_bytes", database_ffi_column_bytes, 2, 2)

        register("absolute_path", lambda value: str(resolve_path(value)), 1, 1)
        register("path_join", path_join, 1, None)
        register("path_name", path_name, 1, 1)
        register("path_stem", path_stem, 1, 1)
        register("path_suffix", path_suffix, 1, 1)
        register("path_exists", path_exists, 1, 1)
        register("path_is_file", path_is_file, 1, 1)
        register("path_is_dir", path_is_dir, 1, 1)

        # NEKO is a first-class Reaper namespace. Dict member access is already
        # capability-bounded by ZDMO; the namespace exposes only these explicit
        # file operations and never permits arbitrary host reflection.
        from . import neko_container as neko_container_api

        def neko_require_path(value: Any, label: str) -> str:
            if not isinstance(value, str) or not value or "\x00" in value:
                raise TypeError(f"{label} must be non-empty path text")
            return value

        def neko_pack_builtin(path_a: Any, path_b: Any, *options: Any) -> dict[str, Any]:
            if len(options) > 2:
                raise TypeError("neko.pack accepts two paths, optional output path, and optional overwrite flag")
            output_path = None
            overwrite = False
            if options:
                output_path = neko_require_path(options[0], "neko.pack output path")
            if len(options) == 2:
                if not isinstance(options[1], bool):
                    raise TypeError("neko.pack overwrite flag must be boolean")
                overwrite = options[1]
            return neko_container_api.pack_files(
                neko_require_path(path_a, "neko.pack first input"),
                neko_require_path(path_b, "neko.pack second input"),
                output_path,
                overwrite=overwrite,
            ).to_dict()

        def neko_verify_builtin(path: Any) -> dict[str, Any]:
            info = neko_container_api.verify_file(neko_require_path(path, "neko.verify path"))
            return {"valid": True, **info.to_dict()}

        def neko_inspect_builtin(path: Any) -> dict[str, Any]:
            return neko_container_api.inspect_file(neko_require_path(path, "neko.inspect path"))

        def neko_unpack_builtin(path: Any, output_directory: Any, *options: Any) -> dict[str, Any]:
            if len(options) > 1:
                raise TypeError("neko.unpack accepts a container, output directory, and optional overwrite flag")
            overwrite = False
            if options:
                if not isinstance(options[0], bool):
                    raise TypeError("neko.unpack overwrite flag must be boolean")
                overwrite = options[0]
            return neko_container_api.unpack_file(
                neko_require_path(path, "neko.unpack container"),
                neko_require_path(output_directory, "neko.unpack output directory"),
                overwrite=overwrite,
            )

        neko_namespace = {
            "pack": Builtin("neko.pack", neko_pack_builtin, 2, 4),
            "verify": Builtin("neko.verify", neko_verify_builtin, 1, 1),
            "inspect": Builtin("neko.inspect", neko_inspect_builtin, 1, 1),
            "unpack": Builtin("neko.unpack", neko_unpack_builtin, 2, 3),
            "extension": Builtin(
                "neko.extension",
                lambda path: neko_container_api.extension_from_path(
                    neko_require_path(path, "neko.extension path")
                ),
                1, 1,
            ),
            "combine_extension": Builtin(
                "neko.combine_extension",
                lambda first, second: neko_container_api.resolve_extension(
                    neko_container_api.extension_from_path(neko_require_path(first, "first input")),
                    neko_container_api.extension_from_path(neko_require_path(second, "second input")),
                ),
                2, 2,
            ),
        }
        if "neko" not in self.globals.values:
            self.globals.define("neko", neko_namespace)


        def file_path_metadata(path: Any) -> str:
            if not isinstance(path, str):
                raise TypeError("file format operations expect a text path")
            return path

        register("file_format", lambda path: file_format(file_path_metadata(path)), 1, 1)
        register("file_kind", lambda path: file_kind(file_path_metadata(path)), 1, 1)
        register("file_backend", lambda path: file_backend(file_path_metadata(path)), 1, 1)
        register("file_is_text", lambda path: file_is_text(file_path_metadata(path)), 1, 1)
        register("file_is_generated", lambda path: file_is_generated(file_path_metadata(path)), 1, 1)
        register("file_is_artifact", lambda path: file_is_artifact(file_path_metadata(path)), 1, 1)
        register("file_is_secret", lambda path: file_is_secret(file_path_metadata(path)), 1, 1)
        register("file_is_test", lambda path: file_is_test(file_path_metadata(path)), 1, 1)
        register("file_format_registry", file_format_registry, 0, 0)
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
        from . import embedded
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
        register("map_contract", lambda action, value, *options: duck_profile.contract(action, value, *options, item_limit=self.max_collection_items, text_limit=self.max_text_length), 2, 4)
        from .federation import read_json, write_json, oplage_metrics, compare_oplage_snapshots
        from .gpu_telemetry import normalize_oplage_gpu_snapshot, load_oplage_gpu_snapshot
        from .ventusample import ventusample_metrics, compare_ventusample_packs
        from .native import pytyliki_norm, pytyliki_dot, pytyliki_distance, pytyliki_orthogonal
        from .apps import run_app as run_application
        register("read_json", read_json, 1, 1)
        register("write_json", write_json, 2, 2)

        def run_application(app_id: Any, payload: Any) -> dict[str, Any]:
            """Dispatch only the registered first-party JSON application handlers."""
            if not isinstance(app_id, str) or not app_id:
                raise TypeError("app_run expects a non-empty application id")
            from .apps import run_app
            return run_app(app_id, payload)

        register("app_run", run_application, 2, 2)
        register("oplage_metrics", oplage_metrics, 1, 1)
        register("oplage_compare", compare_oplage_snapshots, 2, 3)
        register("oplage_gpu_normalize", normalize_oplage_gpu_snapshot, 1, 1)
        register("oplage_gpu_load", load_oplage_gpu_snapshot, 1, 1)
        register("ventusample_metrics", ventusample_metrics, 1, 1)
        register("ventusample_compare", compare_ventusample_packs, 2, 2)
        register("pytyliki_norm", pytyliki_norm, 2, 2)
        register("pytyliki_dot", pytyliki_dot, 3, 3)
        register("pytyliki_distance", pytyliki_distance, 3, 3)
        register("pytyliki_orthogonal", pytyliki_orthogonal, 4, 4)
        from .evolution_pack import install_evolution_builtins
        install_evolution_builtins(self, register)
        from .shellfish_taxonomy import install_shellfish_taxonomy_builtins
        install_shellfish_taxonomy_builtins(self, register)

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

        from . import octa8_v2 as _octa8_v2

        def octa8_v2_map_language(envelope: Any, function: Any) -> dict[str, Any]:
            callback(function)
            return _octa8_v2.octa8_v2_map(
                envelope,
                lambda value: self._call(function, [value], Token("BUILTIN", "octa8_v2_map", 1, 1)),
            )

        register("octa8_v2_pack", _octa8_v2.octa8_v2_pack, 1, 2)
        register("octa8_v2_validate", _octa8_v2.octa8_v2_validate, 1, 1)
        register("octa8_v2_unpack", _octa8_v2.octa8_v2_unpack, 1, 1)
        register("octa8_v2_digest", _octa8_v2.octa8_v2_digest, 1, 1)
        register("octa8_v2_map", octa8_v2_map_language, 2, 2)
        register("octa8_v2_to_json", _octa8_v2.octa8_v2_to_json, 1, 1)
        register("octa8_v2_from_json", _octa8_v2.octa8_v2_from_json, 1, 2)
        register("octa8_typed", _octa8_v2.octa8_typed, 2, 4)
        register("octa8_annotate", _octa8_v2.octa8_annotate, 2, 3)
        register("octa8_ref", _octa8_v2.octa8_ref, 1, 1)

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
        if isinstance(value, datetime):
            return "datetime"
        if isinstance(value, dict):
            return "map"
        if isinstance(value, ResultValue):
            return "result"
        if isinstance(value, OptionValue):
            return "option"
        if isinstance(value, (UserFunction, Builtin, NativeFunction)) or getattr(value, "__reaper_bytecode__", False):
            return "craft"
        if isinstance(value, ResourceHandle):
            return "resource"
        return "unknown"

    def _assert(self, condition: Any, message: Any = "assertion failed") -> None:
        if not self._truthy(condition):
            raise ReaperRuntimeError(self._display(message))

    def _enforce_mood_contract(
        self, function_name: str, mood: dict[str, Any], value: Any, token: Token
    ) -> Any:
        contract = mood.get("result_contract")
        if contract is None:
            return value

        valid = {
            "truthy": lambda: self._truthy(value),
            "falsy": lambda: not self._truthy(value),
            "boolean": lambda: type(value) is bool,
            "true": lambda: type(value) is bool and value is True,
            "false": lambda: type(value) is bool and value is False,
        }.get(contract)
        if valid is None:
            raise self._error(token, f"unknown mood result contract {contract!r}")
        if not valid():
            actual = "Boolean" if type(value) is bool else type(value).__name__
            expected = result_contract_expectation(contract)
            raise self._error(
                token,
                f"mood contract '{contract}' failed for {function_name}(): "
                f"expected {expected}, got {actual} ({self._display(value)})",
            )
        return value

    @staticmethod
    def _truthy(value: Any) -> bool:
        return bool(value)

    @staticmethod
    def _is_number(value: Any) -> bool:
        return isinstance(value, (int, float)) and not isinstance(value, bool)

    def _match_pattern(self, pattern: Any, value: Any) -> dict[str, Any] | object:
        """Return new bindings on a structural match, otherwise the sentinel."""
        if not isinstance(pattern, tuple) or not pattern:
            return _NO_MATCH
        kind = pattern[0]

        if kind == "wildcard":
            return {}
        if kind == "bind":
            return {pattern[1]: value}
        if kind == "literal":
            return {} if self._equal(value, pattern[1]) else _NO_MATCH

        if kind == "list":
            items = pattern[1]
            if not isinstance(value, (list, tuple)) or len(value) != len(items):
                return _NO_MATCH
            result: dict[str, Any] = {}
            for item_pattern, item_value in zip(items, value):
                nested = self._match_pattern(item_pattern, item_value)
                if nested is _NO_MATCH:
                    return _NO_MATCH
                for name, bound_value in nested.items():
                    if name in result:
                        return _NO_MATCH
                    result[name] = bound_value
            return result

        if kind == "map":
            if not isinstance(value, dict):
                return _NO_MATCH
            result = {}
            for key, item_pattern in pattern[1]:
                if key not in value:
                    return _NO_MATCH
                nested = self._match_pattern(item_pattern, value[key])
                if nested is _NO_MATCH:
                    return _NO_MATCH
                for name, bound_value in nested.items():
                    if name in result:
                        return _NO_MATCH
                    result[name] = bound_value
            return result

        if kind == "variant":
            tag, item_patterns = pattern[1], pattern[2]
            actual_tag: str | None = None
            fields: tuple[Any, ...] = ()
            if isinstance(value, VariantValue):
                actual_tag, fields = value.tag, value.fields
            elif isinstance(value, ResultValue):
                if value.is_ok:
                    actual_tag, fields = "Ok", (value.value,)
                else:
                    actual_tag, fields = "Err", (value.error,)
            elif isinstance(value, OptionValue):
                if value.is_some:
                    actual_tag, fields = "Some", (value.value,)
                else:
                    actual_tag, fields = "None", ()
            if actual_tag != tag or len(fields) != len(item_patterns):
                return _NO_MATCH
            result = {}
            for item_pattern, item_value in zip(item_patterns, fields):
                nested = self._match_pattern(item_pattern, item_value)
                if nested is _NO_MATCH:
                    return _NO_MATCH
                for name, bound_value in nested.items():
                    if name in result:
                        return _NO_MATCH
                    result[name] = bound_value
            return result

        return _NO_MATCH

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
        zdmo_text = zdmo_display(value)
        if zdmo_text is not None:
            return zdmo_text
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
        if isinstance(value, (ResultValue, OptionValue)):
            return repr(value)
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
        kind: str = "error",
        code: str = "RPR-R0001",
        retryable: bool = False,
        severity: str = "error",
        action: str = "inspect",
    ) -> ReaperRuntimeError:
        if not isinstance(token, Token):
            candidate = getattr(token, "token", None)
            if isinstance(candidate, Token):
                token = candidate
        selected_span = span
        if selected_span is None:
            selected_span = token.span if token.kind != "BUILTIN" else self._active_span
        mode = getattr(selected_span, "syntax_mode", self.syntax_mode) if selected_span is not None else self.syntax_mode
        return ReaperRuntimeError(
            f"{self.filename}:{token.line}:{token.column}: {message}",
            code=code,
            stage="runtime",
            span=selected_span,
            syntax_mode=mode,
            kind=kind,
            retryable=retryable,
            severity=severity,
            action=action,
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