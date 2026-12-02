# Reaper systems language — quick reference

Reaper is moving toward a low-level systems and hardware language for firmware, embedded software and platform development. The current product keeps its expression-oriented .rpr language while the native compiler and hardware contracts are expanded. [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md) defines normative behavior; the Python runtime is a temporary compatibility implementation and differential oracle. See [the systems-language architecture](docs/HARDWARE_LANGUAGE.md) for the migration plan and implemented boundaries.

## Design rules

1. **Calm surface, visible effects.** Console I/O is explicit through emit, say, and ask. Ordinary expressions do not access files, networks, or clocks.
2. **Immutability by default.** make binds an immutable name. vary explicitly permits reassignment; change is the reassignment statement.
3. **Flow as composition.** value ~> transform(args) passes the value on the left as the first argument to the next call. Flow chains associate left to right.
4. **Structural composition.** Functions are values and can be passed to map, keep, and fold. No class hierarchy is needed.
5. **Bounded execution.** A configurable step budget and call-depth limit stop runaway programs.
6. **No silent coercion.** Arithmetic is numeric. ++ joins text only. Convert explicitly with text() or number().

## Example

~~~reaper
craft double(value) {
    yield value * 2
}

craft is_large(value) {
    yield value >= 6
}

craft add(total, value) {
    yield total + value
}

make result := [1, 2, 3, 4, 5]
    ~> map(double)
    ~> keep(is_large)
    ~> fold(0, add)

emit "result = " ++ text(result)
~~~

## Source format

- Source files use the .rpr extension.
- Newlines separate statements; semicolons are not part of the language.
- Comments begin with # and continue to the end of the line.
- Text literals use double quotes and support \n, \r, \t, \", and \\ escapes.
- Identifiers accept Unicode letters, digits after the first character, and underscores.

## Statements

~~~reaper
make fixed_value := expression
vary changing_value := expression
change changing_value := expression

craft function_name(argument, another) {
    yield expression
}

when condition {
    emit "yes"
} otherwise {
    emit "no"
}

each item in collection {
    emit item
}

loop while condition {
    emit "looping"
}

emit expression
~~~

A function returns nothing when it reaches its end without yield. yield outside a craft function is an error.

## Values and operators

Version 0.1 supports whole numbers, decimal numbers, text, booleans (true / false), nothing, and lists.

Operators, from low to high precedence:

1. ~> — flow composition.
2. or.
3. and.
4. ==, !=, <, <=, >, >=.
5. ++ — text concatenation.
6. +, -.
7. *, /, //, %.
8. **.
9. Unary - and not.

Calls use name(arguments); list indexing uses collection[index]. Arithmetic does not implicitly coerce booleans or text. Comparison is defined for two numbers or two text values.

## Standard operations

| Operation | Meaning |
|---|---|
| `craft name(args) { ... }` | function |
| `make name := value` | immutable binding |
| `vary name := value` | mutable binding |
| `change name := value` | reassignment |
| `yield value` | function result |
| `emit value` | explicit console output |
| `value :: op(args)` | pass value as first argument |
| `[a,b] :: map(fn)` | collection flow |

```reaper
craft double(x) { yield x * 2 }
make total := [1, 2, 3] :: map(double) :: sum()
emit "total = " ++ text(total)
```

## Expressive syntax contract

~~~sh
python -m reaper examples/hello.rpr
python -m reaper examples/flow.rpr
python -m reaper --check examples/flow.rpr
python -m reaper --steps 2000000 examples/flow.rpr
python -m reaper --items 50000 --text-length 500000 examples/flow.rpr
python -m reaper --architecture
~~~

The default limits are 1,000,000 execution steps, 256 nested function calls, 100,000 collection items and 1,000,000 characters produced by text concatenation. The CLI exposes --steps, --items and --text-length; the Python API exposes the same collection and text limits through Interpreter and run().

## Linguistic System v1

The native C17 core includes a read-only concept catalogue for language systems, natural/constructed/formal languages, spoken/written/signed modalities, dialects and other varieties, expressions, discourse, lexical resources, symbolic codes and communication protocols. See [Linguistic System v1](docs/LINGUISTIC_SYSTEM_V1.md). Its catalogue API is implemented; .rpr built-ins, parsing of natural language, translation and speech processing are not claimed.

## Experimental Reapers runtime API

The optional Python host module reaper.reaper_systems prototypes nine Reapers-inspired systems without changing the .rpr grammar:

| Lore-derived system | Python API | Implemented contract |
|---|---|---|
| Citadel Relays | RelayNetwork | Typed local routes; payloads are passed by reference inside one process. |
| Epochal Harvesting | EpochArena | Explicit allocation grouping, promotion and release of arena references. |
| Indoctrination Effects | effect_scope, require_effect, requires_effects | Context-local effect bindings; missing capabilities are denied. |
| Harbinger Tiering | HotspotProfiler | Measured call sites and explicitly registered optimized callables. |
| Synthesis | IRNode, IRModule | Canonical versioned IR with stable content digest. |
| Dragon's Teeth FFI | ForeignFunction, FFIPermissions | Typed callable boundary gated by an explicit FFI grant. |
| Dark Space | SnapshotCodec | Bounded JSON snapshot with digest and optional HMAC. |
| Sovereign Units | SovereignUnit | Sequential actor with bounded mailbox and hibernation snapshots. |
| Vanguard Sentinel | VanguardSentinel | Health probes and bounded local recovery hooks. |

These APIs are experimental host-side prototypes, not native .rpr language features. They do not provide hard-real-time memory reclamation, network-level zero-copy, a machine-code JIT, automatic safe C/C++ translation, microsecond wake-up, distributed consensus or cloud orchestration. Full contracts and usage examples are in [docs/REAPERS_ARCHITECTURE.md](docs/REAPERS_ARCHITECTURE.md).

## Implementation boundary

Implemented in 0.1: lexer, parser, tree-walk interpreter, lexical closures, lists, functions, flow composition, console I/O, source diagnostics, an execution-step budget, call-depth limits, collection-item limits and text-concatenation limits. The nine architecture systems are implemented as opt-in Python host APIs with prototype boundaries listed above.

Not implemented yet: static type checking, language-level algebraic effect handlers, parser-to-IR lowering, native compilation, GPU execution, distributed scheduling, automatic FFI generation, formal verification, package registry, or self-hosting compiler. These are roadmap goals, not current guarantees.
