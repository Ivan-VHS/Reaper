"""Capability-gated execution adapter over Reaper's compatibility runtime."""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Callable

from ..runtime import Interpreter
from .core import CoreCompilation, compile_source
from .effects import EFFECTS


DEFAULT_EFFECTS = frozenset({"io", "alloc", "panic"})


@dataclass(frozen=True, slots=True)
class RuntimePolicy:
    allowed_effects: frozenset[str] = DEFAULT_EFFECTS
    engine: str = "treewalk"
    max_steps: int = 1_000_000
    max_call_depth: int = 256
    max_collection_items: int = 100_000
    max_text_length: int = 1_000_000
    max_heap_bytes: int = 64 * 1024 * 1024
    max_open_resources: int = 64
    allow_native_ffi: bool = False

    def __post_init__(self) -> None:
        unknown = set(self.allowed_effects) - EFFECTS
        if unknown:
            raise ValueError("unknown effect grant(s): " + ", ".join(sorted(unknown)))
        if self.engine not in {"treewalk", "vm"}:
            raise ValueError("engine must be 'treewalk' or 'vm'")
        limits = (
            self.max_steps, self.max_call_depth, self.max_collection_items,
            self.max_text_length, self.max_heap_bytes, self.max_open_resources,
        )
        if any(type(value) is not int or value < 1 for value in limits):
            raise ValueError("runtime limits must be positive integers")
        if self.allow_native_ffi and "unsafe" not in self.allowed_effects:
            raise ValueError("native FFI requires the explicit 'unsafe' effect grant")


class RuntimePolicyError(RuntimeError):
    def __init__(self, compilation: CoreCompilation) -> None:
        self.compilation = compilation
        errors = [
            f"{item.get('code')}: {item.get('message')}"
            for item in compilation.diagnostics
            if item.get("severity") == "error"
        ]
        super().__init__("Reaper Core v2 rejected execution: " + "; ".join(errors))


@dataclass(frozen=True, slots=True)
class ExecutionResult:
    value: object
    output: tuple[str, ...]
    compilation: CoreCompilation


class RuntimeSession:
    """Compile before run and grant only the effects declared by the host policy."""

    def __init__(
        self,
        policy: RuntimePolicy | None = None,
        output: Callable[[str], None] | None = None,
    ) -> None:
        self.policy = policy or RuntimePolicy()
        self.output = output

    def execute(self, source: str, source_id: str = "<memory>") -> ExecutionResult:
        compilation = compile_source(
            source,
            source_id,
            allowed_effects=self.policy.allowed_effects,
        )
        if not compilation.ok:
            raise RuntimePolicyError(compilation)

        captured: list[str] = []

        def sink(value: str) -> None:
            captured.append(value)
            if self.output is not None:
                self.output(value)

        interpreter = Interpreter(
            output=sink,
            max_steps=self.policy.max_steps,
            max_call_depth=self.policy.max_call_depth,
            max_collection_items=self.policy.max_collection_items,
            max_text_length=self.policy.max_text_length,
            max_heap_bytes=self.policy.max_heap_bytes,
            max_open_resources=self.policy.max_open_resources,
            allow_native_ffi=self.policy.allow_native_ffi,
        )
        value = interpreter.run(
            source,
            filename=source_id,
            engine=self.policy.engine,
        )
        return ExecutionResult(value, tuple(captured), compilation)
