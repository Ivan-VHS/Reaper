"""KORA functional mode: bounded functions, composition and word-boundary dispatch."""

from __future__ import annotations

import re
import threading
import unicodedata
from collections.abc import Callable, Iterable
from dataclasses import dataclass
from typing import Any

ParserFunction = Callable[[str, int], tuple[Any, int]]


class KoraError(ValueError):
    """Base error for KORA functional-mode contracts."""


class KoraCapabilityError(PermissionError):
    """Raised when a function cannot be invoked with the requested capabilities."""


class AllocationExhausted(KoraError):
    """Raised when a preallocated size class has no free slots."""


class ParsecorError(KoraError):
    """A parser-combinator failure with a stable source offset."""

    def __init__(self, offset: int, expected: Iterable[str]) -> None:
        self.offset = offset
        self.expected = tuple(sorted(set(expected)))
        expectation = ", ".join(self.expected) or "valid input"
        super().__init__(f"parse failed at offset {offset}; expected {expectation}")


@dataclass(frozen=True, slots=True)
class FunctionInfo:
    name: str
    capabilities: tuple[str, ...]
    enabled: bool


@dataclass(slots=True)
class _FunctionEntry:
    callback: Callable[..., Any]
    capabilities: frozenset[str]
    enabled: bool


class FunctionalSet:
    """Explicit registry for named callables and their declared capabilities."""

    def __init__(self, *, max_functions: int = 512) -> None:
        if max_functions < 1:
            raise ValueError("max_functions must be positive")
        self.max_functions = max_functions
        self._entries: dict[str, _FunctionEntry] = {}
        self._lock = threading.RLock()

    @staticmethod
    def _validate_name(name: str) -> str:
        if not isinstance(name, str) or not re.fullmatch(r"[a-z][a-z0-9_.-]{0,127}", name):
            raise ValueError("function name must be a lowercase qualified identifier")
        return name

    @staticmethod
    def _validate_capabilities(capabilities: Iterable[str]) -> frozenset[str]:
        if isinstance(capabilities, (str, bytes)):
            raise TypeError("capabilities must be an iterable of names, not text")
        values = frozenset(capabilities)
        if any(
            not isinstance(value, str)
            or not re.fullmatch(r"[a-z][a-z0-9_.-]{0,63}", value)
            for value in values
        ):
            raise ValueError("capabilities must be lowercase identifiers")
        return values

    def register(
        self,
        name: str,
        callback: Callable[..., Any],
        *,
        capabilities: Iterable[str] = (),
        enabled: bool = True,
        replace: bool = False,
    ) -> FunctionInfo:
        name = self._validate_name(name)
        if not callable(callback):
            raise TypeError("callback must be callable")
        if type(enabled) is not bool:
            raise TypeError("enabled must be a boolean")
        declared = self._validate_capabilities(capabilities)

        with self._lock:
            if name in self._entries and not replace:
                raise KoraError(f"function already registered: {name}")
            if name not in self._entries and len(self._entries) >= self.max_functions:
                raise KoraError(f"function limit ({self.max_functions}) reached")
            self._entries[name] = _FunctionEntry(callback, declared, enabled)

        return self.describe(name)

    def set_enabled(self, name: str, enabled: bool) -> None:
        if type(enabled) is not bool:
            raise TypeError("enabled must be a boolean")
        with self._lock:
            entry = self._entries.get(name)
            if entry is None:
                raise KeyError(name)
            entry.enabled = enabled

    def describe(self, name: str) -> FunctionInfo:
        with self._lock:
            entry = self._entries.get(name)
            if entry is None:
                raise KeyError(name)
            return FunctionInfo(name, tuple(sorted(entry.capabilities)), entry.enabled)

    def names(self) -> tuple[str, ...]:
        with self._lock:
            return tuple(sorted(self._entries))

    def call(
        self,
        name: str,
        *args: Any,
        required_capabilities: Iterable[str] = (),
        **kwargs: Any,
    ) -> Any:
        required = self._validate_capabilities(required_capabilities)
        with self._lock:
            entry = self._entries.get(name)
            if entry is None:
                raise KeyError(name)
            if not entry.enabled:
                raise KoraCapabilityError(f"function is disabled: {name}")
            missing = required - entry.capabilities
            if missing:
                raise KoraCapabilityError(
                    f"function {name} lacks capabilities: {', '.join(sorted(missing))}"
                )
            callback = entry.callback

        return callback(*args, **kwargs)


class CreativeModule:
    """Builds named, immutable pipelines from functions in a FunctionalSet."""

    def __init__(self, functions: FunctionalSet, *, max_stages: int = 128) -> None:
        if max_stages < 1:
            raise ValueError("max_stages must be positive")
        self.functions = functions
        self.max_stages = max_stages
        self._pipelines: dict[str, tuple[str, ...]] = {}
        self._lock = threading.RLock()

    def register_pipeline(self, name: str, stages: Iterable[str], *, replace: bool = False) -> None:
        name = FunctionalSet._validate_name(name)
        stage_names = tuple(stages)
        if len(stage_names) > self.max_stages:
            raise KoraError(f"pipeline stage limit ({self.max_stages}) exceeded")
        if any(stage not in self.functions.names() for stage in stage_names):
            raise KeyError("pipeline contains an unregistered function")
        with self._lock:
            if name in self._pipelines and not replace:
                raise KoraError(f"pipeline already registered: {name}")
            self._pipelines[name] = stage_names

    def describe(self, name: str) -> tuple[str, ...]:
        with self._lock:
            try:
                return self._pipelines[name]
            except KeyError:
                raise KeyError(name) from None

    def run(self, name: str, value: Any) -> Any:
        stages = self.describe(name)
        for stage in stages:
            value = self.functions.call(stage, value)
        return value


@dataclass(frozen=True, slots=True)
class AllocatorStats:
    configured_bytes: int
    reserved_bytes: int
    active_bytes: int
    active_allocations: int
    free_slots: int
    allocations_total: int
    failed_allocations: int


class Allocation:
    """A bounded allocation handle; raw backing storage is never exposed."""

    __slots__ = ("_owner", "_token", "_pool_index", "_slot_index", "_start",
                 "requested_size", "capacity", "_active")

    def __init__(
        self,
        owner: FastAllocator,
        token: int,
        pool_index: int,
        slot_index: int,
        start: int,
        requested_size: int,
        capacity: int,
    ) -> None:
        self._owner = owner
        self._token = token
        self._pool_index = pool_index
        self._slot_index = slot_index
        self._start = start
        self.requested_size = requested_size
        self.capacity = capacity
        self._active = True

    @property
    def active(self) -> bool:
        return self._active

    def write(self, data: bytes | bytearray | memoryview, offset: int = 0) -> None:
        self._owner._write(self, data, offset)

    def read(self, length: int | None = None, offset: int = 0) -> bytes:
        return self._owner._read(self, length, offset)

    def release(self) -> None:
        self._owner.release(self)

    def __enter__(self) -> Allocation:
        if not self._active:
            raise KoraError("allocation has already been released")
        return self

    def __exit__(self, exc_type: Any, exc: Any, traceback: Any) -> None:
        if self._active:
            self.release()


class FastAllocator:
    """Prewarmed size-class pools with O(1) slot admission and explicit release.

    The allocator manages bounded Python bytearray storage. It does not expose
    physical addresses, DMA memory, or a platform-native heap.
    """

    DEFAULT_BUCKETS = (16, 32, 64, 128, 256, 512, 1024, 2048, 4096)

    def __init__(
        self,
        capacity_bytes: int = 1_048_576,
        *,
        bucket_sizes: Iterable[int] = DEFAULT_BUCKETS,
        zero_on_release: bool = True,
    ) -> None:
        sizes = tuple(bucket_sizes)
        if capacity_bytes < 1 or not sizes:
            raise ValueError("capacity_bytes and bucket_sizes must be non-empty and positive")
        if tuple(sorted(set(sizes))) != sizes:
            raise ValueError("bucket_sizes must be unique and ascending")
        if any(type(size) is not int or size < 1 or size & (size - 1) for size in sizes):
            raise ValueError("bucket sizes must be positive powers of two")
        if type(zero_on_release) is not bool:
            raise TypeError("zero_on_release must be a boolean")

        per_bucket_budget = capacity_bytes // len(sizes)
        self._bucket_sizes = sizes
        self._pools: list[bytearray] = []
        self._free: list[list[int]] = []
        self._slot_counts: list[int] = []
        for size in sizes:
            count = per_bucket_budget // size
            if count < 1:
                raise ValueError("capacity_bytes is too small for the configured bucket sizes")
            self._slot_counts.append(count)
            self._pools.append(bytearray(count * size))
            self._free.append(list(range(count - 1, -1, -1)))

        self.capacity_bytes = capacity_bytes
        self.zero_on_release = zero_on_release
        self.reserved_bytes = sum(len(pool) for pool in self._pools)
        self._active: dict[int, Allocation] = {}
        self._next_token = 1
        self._allocations_total = 0
        self._failed_allocations = 0
        self._lock = threading.RLock()

    def allocate(self, size: int) -> Allocation:
        if type(size) is not int or size < 1:
            raise ValueError("allocation size must be a positive integer")
        with self._lock:
            pool_index = next(
                (index for index, bucket in enumerate(self._bucket_sizes) if bucket >= size),
                None,
            )
            if pool_index is None or not self._free[pool_index]:
                self._failed_allocations += 1
                raise AllocationExhausted("no preallocated slot can satisfy this request")

            slot_index = self._free[pool_index].pop()
            capacity = self._bucket_sizes[pool_index]
            allocation = Allocation(
                self,
                self._next_token,
                pool_index,
                slot_index,
                slot_index * capacity,
                size,
                capacity,
            )
            self._active[self._next_token] = allocation
            self._next_token += 1
            self._allocations_total += 1
            return allocation

    def _validate_active(self, allocation: Allocation) -> None:
        if (
            not isinstance(allocation, Allocation)
            or allocation._owner is not self
            or not allocation._active
            or self._active.get(allocation._token) is not allocation
        ):
            raise KoraError("allocation is foreign, stale or already released")

    def _write(self, allocation: Allocation, data: bytes | bytearray | memoryview, offset: int) -> None:
        if type(offset) is not int or offset < 0:
            raise ValueError("offset must be a non-negative integer")
        try:
            payload = bytes(data)
        except (TypeError, ValueError) as error:
            raise TypeError("allocation data must be bytes-like") from error
        with self._lock:
            self._validate_active(allocation)
            if offset + len(payload) > allocation.requested_size:
                raise KoraError("write exceeds the requested allocation size")
            pool = self._pools[allocation._pool_index]
            start = allocation._start + offset
            pool[start:start + len(payload)] = payload

    def _read(self, allocation: Allocation, length: int | None, offset: int) -> bytes:
        if type(offset) is not int or offset < 0:
            raise ValueError("offset must be a non-negative integer")
        with self._lock:
            self._validate_active(allocation)
            actual_length = allocation.requested_size - offset if length is None else length
            if type(actual_length) is not int or actual_length < 0:
                raise ValueError("length must be a non-negative integer")
            if offset + actual_length > allocation.requested_size:
                raise KoraError("read exceeds the requested allocation size")
            pool = self._pools[allocation._pool_index]
            start = allocation._start + offset
            return bytes(pool[start:start + actual_length])

    def release(self, allocation: Allocation) -> None:
        with self._lock:
            self._validate_active(allocation)
            pool_index = allocation._pool_index
            slot_index = allocation._slot_index
            pool = self._pools[pool_index]
            start = allocation._start
            end = start + allocation.capacity
            if self.zero_on_release:
                pool[start:end] = bytes(allocation.capacity)
            del self._active[allocation._token]
            allocation._active = False
            self._free[pool_index].append(slot_index)

    def stats(self) -> AllocatorStats:
        with self._lock:
            active_bytes = sum(item.capacity for item in self._active.values())
            return AllocatorStats(
                self.capacity_bytes,
                self.reserved_bytes,
                active_bytes,
                len(self._active),
                sum(len(slots) for slots in self._free),
                self._allocations_total,
                self._failed_allocations,
            )


@dataclass(frozen=True, slots=True)
class _System:
    name: str
    steps: tuple[str, ...]
    dependencies: tuple[str, ...]
    enabled: bool


class Systemator:
    """Runs named systems in a deterministic dependency-first order."""

    def __init__(self, functions: FunctionalSet, *, max_systems: int = 128) -> None:
        if max_systems < 1:
            raise ValueError("max_systems must be positive")
        self.functions = functions
        self.max_systems = max_systems
        self._systems: dict[str, _System] = {}
        self._lock = threading.RLock()

    def register(
        self,
        name: str,
        steps: Iterable[str],
        *,
        depends_on: Iterable[str] = (),
        enabled: bool = True,
    ) -> None:
        name = FunctionalSet._validate_name(name)
        stage_names = tuple(steps)
        dependencies = tuple(depends_on)
        if len(set(dependencies)) != len(dependencies):
            raise ValueError("system dependencies must be unique")
        if name in dependencies:
            raise KoraError("a system cannot depend on itself")
        if any(step not in self.functions.names() for step in stage_names):
            raise KeyError("system contains an unregistered function")
        if type(enabled) is not bool:
            raise TypeError("enabled must be a boolean")

        with self._lock:
            if name in self._systems:
                raise KoraError(f"system already registered: {name}")
            if len(self._systems) >= self.max_systems:
                raise KoraError(f"system limit ({self.max_systems}) reached")
            self._systems[name] = _System(name, stage_names, dependencies, enabled)

    def set_enabled(self, name: str, enabled: bool) -> None:
        if type(enabled) is not bool:
            raise TypeError("enabled must be a boolean")
        with self._lock:
            current = self._systems.get(name)
            if current is None:
                raise KeyError(name)
            self._systems[name] = _System(current.name, current.steps, current.dependencies, enabled)

    def _ordered_systems(self, root: str) -> tuple[_System, ...]:
        with self._lock:
            systems = dict(self._systems)
        ordered: list[_System] = []
        visiting: list[str] = []
        visited: set[str] = set()

        def visit(name: str) -> None:
            if name in visiting:
                cycle = " -> ".join((*visiting, name))
                raise KoraError(f"system dependency cycle: {cycle}")
            if name in visited:
                return
            current = systems.get(name)
            if current is None:
                raise KeyError(f"unknown system dependency: {name}")
            if not current.enabled:
                raise KoraCapabilityError(f"system is disabled: {name}")
            visiting.append(name)
            for dependency in current.dependencies:
                visit(dependency)
            visiting.pop()
            visited.add(name)
            ordered.append(current)

        visit(root)
        return tuple(ordered)

    def run(self, name: str, value: Any) -> Any:
        for system in self._ordered_systems(name):
            for step in system.steps:
                value = self.functions.call(step, value)
        return value


class Convertizer:
    """Explicit exact-type conversion registry; no implicit dynamic imports or casts."""

    def __init__(self, *, max_converters: int = 256) -> None:
        if max_converters < 1:
            raise ValueError("max_converters must be positive")
        self.max_converters = max_converters
        self._converters: dict[tuple[type, type], Callable[[Any], Any]] = {}
        self._lock = threading.RLock()

    def register(
        self,
        source_type: type,
        target_type: type,
        converter: Callable[[Any], Any],
        *,
        replace: bool = False,
    ) -> None:
        if not isinstance(source_type, type) or not isinstance(target_type, type):
            raise TypeError("source_type and target_type must be types")
        if not callable(converter):
            raise TypeError("converter must be callable")
        key = (source_type, target_type)
        with self._lock:
            if key in self._converters and not replace:
                raise KoraError("converter already registered")
            if key not in self._converters and len(self._converters) >= self.max_converters:
                raise KoraError(f"converter limit ({self.max_converters}) reached")
            self._converters[key] = converter

    def convert(self, value: Any, target_type: type) -> Any:
        if not isinstance(target_type, type):
            raise TypeError("target_type must be a type")
        if type(value) is target_type:
            return value
        with self._lock:
            converter = self._converters.get((type(value), target_type))
        if converter is None:
            raise KoraError(
                f"no conversion registered from {type(value).__name__} to {target_type.__name__}"
            )
        converted = converter(value)
        if type(converted) is not target_type:
            raise KoraError("converter returned a value with the wrong exact type")
        return converted


@dataclass(frozen=True, slots=True)
class ParsecorResult:
    value: Any
    consumed: int
    remainder: str


class Parsecor:
    """Small parser-combinator engine with input and repetition limits."""

    def __init__(self, *, max_source_length: int = 1_000_000, max_repetitions: int = 100_000) -> None:
        if max_source_length < 1 or max_repetitions < 1:
            raise ValueError("parser limits must be positive")
        self.max_source_length = max_source_length
        self.max_repetitions = max_repetitions

    @staticmethod
    def literal(value: str) -> ParserFunction:
        if not isinstance(value, str) or not value:
            raise ValueError("literal must be non-empty text")

        def parse(source: str, offset: int) -> tuple[str, int]:
            if source.startswith(value, offset):
                return value, offset + len(value)
            raise ParsecorError(offset, (repr(value),))

        return parse

    @staticmethod
    def regex(pattern: str, *, flags: int = 0) -> ParserFunction:
        compiled = re.compile(pattern, flags)

        def parse(source: str, offset: int) -> tuple[str, int]:
            match = compiled.match(source, offset)
            if match is None or match.end() == offset:
                if match is not None:
                    raise ParsecorError(offset, ("a non-empty match",))
                raise ParsecorError(offset, (f"/{pattern}/",))
            return match.group(0), match.end()

        return parse

    @staticmethod
    def word() -> ParserFunction:
        def parse(source: str, offset: int) -> tuple[str, int]:
            index = offset
            saw_letter = False
            while index < len(source):
                category = unicodedata.category(source[index])
                if category.startswith("L"):
                    saw_letter = True
                    index += 1
                    continue
                if category.startswith("M") and saw_letter:
                    index += 1
                    continue
                break
            if not saw_letter:
                raise ParsecorError(offset, ("a Unicode word",))
            return source[offset:index], index

        return parse

    @staticmethod
    def sequence(*parsers: ParserFunction) -> ParserFunction:
        if any(not callable(parser) for parser in parsers):
            raise TypeError("every parser must be callable")

        def parse(source: str, offset: int) -> tuple[tuple[Any, ...], int]:
            values: list[Any] = []
            position = offset
            for parser in parsers:
                value, position = parser(source, position)
                values.append(value)
            return tuple(values), position

        return parse

    @staticmethod
    def choice(*parsers: ParserFunction) -> ParserFunction:
        if not parsers:
            raise ValueError("choice requires at least one parser")
        if any(not callable(parser) for parser in parsers):
            raise TypeError("every parser must be callable")

        def parse(source: str, offset: int) -> tuple[Any, int]:
            failures: list[ParsecorError] = []
            for parser in parsers:
                try:
                    return parser(source, offset)
                except ParsecorError as error:
                    failures.append(error)
            furthest = max(error.offset for error in failures)
            expected = {
                item for error in failures if error.offset == furthest
                for item in error.expected
            }
            raise ParsecorError(furthest, expected)

        return parse

    def many(
        self,
        parser: ParserFunction,
        *,
        min_count: int = 0,
        max_count: int | None = None,
    ) -> ParserFunction:
        if not callable(parser):
            raise TypeError("parser must be callable")
        limit = self.max_repetitions if max_count is None else max_count
        if min_count < 0 or limit < min_count or limit > self.max_repetitions:
            raise ValueError("invalid repetition bounds")

        def parse(source: str, offset: int) -> tuple[tuple[Any, ...], int]:
            values: list[Any] = []
            position = offset
            while len(values) < limit:
                try:
                    value, next_position = parser(source, position)
                except ParsecorError:
                    break
                if next_position <= position:
                    raise KoraError("many() parser must consume input")
                values.append(value)
                position = next_position
            if len(values) < min_count:
                raise ParsecorError(position, (f"at least {min_count} repetitions",))
            return tuple(values), position

        return parse

    @staticmethod
    def optional(parser: ParserFunction) -> ParserFunction:
        if not callable(parser):
            raise TypeError("parser must be callable")

        def parse(source: str, offset: int) -> tuple[Any, int]:
            try:
                return parser(source, offset)
            except ParsecorError:
                return None, offset

        return parse

    @staticmethod
    def map(parser: ParserFunction, transform: Callable[[Any], Any]) -> ParserFunction:
        if not callable(parser) or not callable(transform):
            raise TypeError("parser and transform must be callable")

        def parse(source: str, offset: int) -> tuple[Any, int]:
            value, position = parser(source, offset)
            return transform(value), position

        return parse

    def parse(
        self,
        parser: ParserFunction,
        source: str,
        *,
        require_end: bool = True,
    ) -> ParsecorResult:
        if not callable(parser):
            raise TypeError("parser must be callable")
        if not isinstance(source, str):
            raise TypeError("source must be text")
        if len(source) > self.max_source_length:
            raise KoraError(f"source length limit ({self.max_source_length}) exceeded")
        if type(require_end) is not bool:
            raise TypeError("require_end must be a boolean")

        value, position = parser(source, 0)
        if type(position) is not int or not 0 <= position <= len(source):
            raise KoraError("parser returned an invalid source offset")
        if require_end:
            while position < len(source) and source[position].isspace():
                position += 1
            if position != len(source):
                raise ParsecorError(position, ("end of input",))
        return ParsecorResult(value, position, source[position:])


@dataclass(frozen=True, slots=True)
class KoraBoundary:
    left_word: str
    right_word: str
    signature: str | None
    left_span: tuple[int, int]
    right_span: tuple[int, int]
    status: str
    function_name: str | None
    capabilities: tuple[str, ...]
    required_capabilities: tuple[str, ...]


@dataclass(frozen=True, slots=True)
class _BoundaryRule:
    function_name: str
    status: str
    required_capabilities: frozenset[str]


class KoraBoundaryMode:
    """Resolve the last-two/first-two letter signature between adjacent words."""

    STATUSES = frozenset({"active", "experimental", "disabled"})

    def __init__(self, functions: FunctionalSet, *, max_text_length: int = 1_000_000) -> None:
        if max_text_length < 1:
            raise ValueError("max_text_length must be positive")
        self.functions = functions
        self.max_text_length = max_text_length
        self._rules: dict[tuple[str, str], _BoundaryRule] = {}
        self._lock = threading.RLock()

    @staticmethod
    def _part(value: str, field_name: str) -> str:
        if not isinstance(value, str):
            raise TypeError(f"{field_name} must be text")
        normalized = unicodedata.normalize("NFC", value).casefold()
        if len(normalized) != 2 or not all(char.isalpha() for char in normalized):
            raise ValueError(f"{field_name} must contain exactly two letters")
        return normalized

    def bind(
        self,
        left_suffix: str,
        right_prefix: str,
        function_name: str,
        *,
        status: str = "active",
        required_capabilities: Iterable[str] = (),
        replace: bool = False,
    ) -> str:
        left = self._part(left_suffix, "left_suffix")
        right = self._part(right_prefix, "right_prefix")
        if status not in self.STATUSES:
            raise ValueError("status must be active, experimental or disabled")
        info = self.functions.describe(function_name)
        required = FunctionalSet._validate_capabilities(required_capabilities)
        missing = required - frozenset(info.capabilities)
        if missing:
            raise KoraCapabilityError(
                f"function {function_name} lacks required capabilities: {', '.join(sorted(missing))}"
            )
        key = (left, right)
        with self._lock:
            if key in self._rules and not replace:
                raise KoraError(f"KORA boundary already bound: {left + right}")
            self._rules[key] = _BoundaryRule(function_name, status, required)
        return left + right

    @staticmethod
    def _word_spans(source: str) -> tuple[tuple[int, int, str], ...]:
        spans: list[tuple[int, int, str]] = []
        start: int | None = None
        for index, character in enumerate(source):
            category = unicodedata.category(character)
            is_letter = category.startswith("L")
            is_mark = category.startswith("M") and start is not None
            if is_letter or is_mark:
                if start is None:
                    start = index
            elif start is not None:
                spans.append((start, index, source[start:index]))
                start = None
        if start is not None:
            spans.append((start, len(source), source[start:]))
        return tuple(spans)

    def _status(self, rule: _BoundaryRule) -> tuple[str, FunctionInfo]:
        info = self.functions.describe(rule.function_name)
        if rule.status == "disabled":
            return "disabled", info
        if not info.enabled:
            return "function-disabled", info
        if rule.required_capabilities - frozenset(info.capabilities):
            return "capability-mismatch", info
        return rule.status, info

    def analyze(self, source: str) -> tuple[KoraBoundary, ...]:
        if not isinstance(source, str):
            raise TypeError("source must be text")
        if len(source) > self.max_text_length:
            raise KoraError(f"text length limit ({self.max_text_length}) exceeded")

        words = self._word_spans(source)
        boundaries: list[KoraBoundary] = []
        with self._lock:
            rules = dict(self._rules)

        for index in range(len(words) - 1):
            left_start, left_end, left_word = words[index]
            right_start, right_end, right_word = words[index + 1]
            normalized_left = unicodedata.normalize("NFC", left_word)
            normalized_right = unicodedata.normalize("NFC", right_word)
            if len(normalized_left) < 2 or len(normalized_right) < 2:
                boundaries.append(KoraBoundary(
                    left_word, right_word, None, (left_start, left_end),
                    (right_start, right_end), "insufficient-letters", None, (), (),
                ))
                continue

            left = normalized_left[-2:].casefold()
            right = normalized_right[:2].casefold()
            if len(left) != 2 or len(right) != 2:
                boundaries.append(KoraBoundary(
                    left_word, right_word, None, (left_start, left_end),
                    (right_start, right_end), "insufficient-letters", None, (), (),
                ))
                continue

            signature = left + right
            rule = rules.get((left, right))
            if rule is None:
                boundaries.append(KoraBoundary(
                    left_word, right_word, signature, (left_start, left_end),
                    (right_start, right_end), "unbound", None, (), (),
                ))
                continue

            status, info = self._status(rule)
            boundaries.append(KoraBoundary(
                left_word, right_word, signature, (left_start, left_end),
                (right_start, right_end), status, rule.function_name,
                info.capabilities, tuple(sorted(rule.required_capabilities)),
            ))

        return tuple(boundaries)

    def invoke(self, boundary: KoraBoundary, *args: Any, **kwargs: Any) -> Any:
        if not isinstance(boundary, KoraBoundary) or boundary.signature is None:
            raise TypeError("boundary must be a resolved KoraBoundary")
        with self._lock:
            rule = self._rules.get((boundary.signature[:2], boundary.signature[2:]))
        if rule is None or rule.function_name != boundary.function_name:
            raise KoraCapabilityError("boundary rule is no longer registered")
        status, _ = self._status(rule)
        if status != "active":
            raise KoraCapabilityError(f"KORA boundary is not executable: {status}")
        return self.functions.call(
            rule.function_name,
            *args,
            required_capabilities=rule.required_capabilities,
            **kwargs,
        )


__all__ = [
    "Allocation", "AllocationExhausted", "AllocatorStats", "Convertizer",
    "CreativeModule", "FastAllocator", "FunctionalSet", "FunctionInfo",
    "KoraBoundary", "KoraBoundaryMode", "KoraCapabilityError", "KoraError",
    "Parsecor", "ParsecorError", "ParsecorResult", "Systemator",
]
