# MOST - deprecated alias archive

MOST is retained as a historical record of an earlier Russian keyword-alias proposal. It is not a second language, source dialect or active lexer profile.

The historical catalogue contains 54 exact mappings: 21 were once executable in a limited reference subset and 33 were reserved lexically. Those records are preserved in most_keyword_aliases.json with support set to legacy_reference. They are not accepted by the current lexer.

New Reaper source uses one canonical spelling:

- Lower-case English ASCII keywords.
- Identifiers matching [A-Za-z_][A-Za-z0-9_]*.
- Ordinary ASCII operators such as ->, :=, ==, !=, <= and >=.
- UTF-8 remains permitted in quoted strings, comments, documentation and UI labels.

## Canonical surface syntax

The language uses canonical four-space indentation, braces for blocks, UTF-8 identifiers, and a formatter/parser agreement. The first native lexer accepts the token vocabulary; grammar and semantic enforcement are subsequent gates.

```most
module counter

struct State {
    value: signal<i32> = 0
}

fn increment(@: ~State, step: i32) -> i32 {
    @.value = @.value +| step
}

test "saturating counter" {
    let mut count: i32 = i32.MAX
    count = count +| 10
    assert(count == i32.MAX)
}
```

The lexer recognizes the initial MOST keyword family (`module`, `import`, `fn`, `struct`, `enum`, `trait`, `impl`, `region`, `raw`, `arena`, `signal`, `async`, `await`, `match`, `test`, `comptime`, `requires`, `ensures`, and related control/type words) and multi-character operators including `::`, `??`, `+%`, `+|`, `->`, and `:=`. Token recognition does not imply parser or runtime support.

## Compiler pipeline

`UTF-8 source → tokens → CST/AST → name resolution → type/effect checking → ownership & region analysis → typed MOST IR → verification/optimization → native or WASM backend`.

The IR must be immutable, source-mapped, deterministic and independently verifiable. Frontends must not emit machine code directly. Backend selection must not change source semantics.

## Memory and safety model

- **Regions:** lexical region scopes own bulk allocations; escape analysis prevents references outliving a region.
- **Borrows:** shared immutable borrows may alias; mutable borrows are exclusive. The compiler rejects overlapping mutable access.
- **Linear resources:** file/socket/lock handles are consumed by close, transfer, or a verified scope destructor exactly once.
- **Raw operations:** pointer arithmetic, inline assembly and hardware access require an explicit unsafe function/block and are excluded from safe proofs.
- **Slices:** pointer-plus-length values carry bounds; safe indexing checks bounds or is proven safe.
- **Drop:** deterministic reverse declaration order; cleanup paths are inserted on every control-flow exit.
- **Arithmetic:** checked by default; wrapping and saturating operators are distinct semantics.
- **Optionals:** tagged option types; pointer niche optimization is permitted only when ABI and validity rules prove it sound.

A region allocator is not a substitute for borrow checking. Runtime tests alone cannot establish memory safety.

## Types and language semantics

The type system includes fixed-width integers, floats, booleans, UTF-8 strings/slices, arrays, tuples, structs, enums with payloads, option/result types, function types, traits, and explicit pointer/ABI types. Exhaustive matching is a compile-time property. Generic monomorphization and compile-time evaluation must be bounded and deterministic.

`::` passes the left expression as the first argument. `??` unwraps an optional with a fallback. `+%` is wrapping addition; `+|` is saturating addition. More than two call arguments require labels in canonical source mode. Effects (I/O, allocation, mutation, unsafe, async) are explicit in function signatures or verified effect declarations.

## Web and WASM boundary

The web layer is a typed host binding, not a second dynamic language. DOM nodes, events, Canvas, WebGL, WebGPU, Fetch and AudioContext are represented by capability-bearing handles. Signals compile to direct dependency updates; no Virtual DOM is required. UI syntax lowers through the same AST and typed IR. Strings are escaped by default; trusted HTML requires a distinct unsafe-capability type.

The browser still supplies Web APIs and a JavaScript host boundary where the platform requires it. MOST removes application-framework dependence; it cannot make browser APIs cease to exist. Server rendering, hydration, routing and CSS scoping are separate milestones.

## Native and C interoperability

C ABI declarations must specify layout, alignment, calling convention, ownership and error mapping. Header ingestion begins with a constrained declarator parser; full preprocessing and arbitrary macro evaluation are not assumed. SIMD abstractions lower per target with scalar fallbacks. Endian wrappers and bit-width integers have explicit serialization rules. Bare-metal targets require a documented target description and linker/runtime contract.

## 66-rule implementation ledger

| Rules | Area | Required gate |
|---|---|---|
| 1–11 | Identity, autonomy, canonical source, static semantics, deterministic errors and compiler | Grammar, semantic checker, freestanding compiler bootstrap, deterministic artifact tests |
| 12–22 | Regions, pointers, linear resources, slices, arenas, layout and drop | Ownership/region checker, allocator tests, ABI/layout fixtures, unsafe boundary tests |
| 23–33 | Types, pattern matching, extensions, pipelines, strings, named calls, comptime and units | Parser/AST, type inference, exhaustiveness, constant evaluator and semantic conformance |
| 34–44 | DOM, signals, declarative UI, Web APIs, serialization, CSS, async, routing and hydration | WASM backend, browser host tests, direct DOM update tests, XSS and hydration fixtures |
| 45–55 | C ABI, headers, SIMD, endian, bitfields, concurrency, assembly, cross-compilation, mmap and profiling | Native backend, target matrix, FFI ABI tests, sanitizer and race tests |
| 56–66 | Tests, fuzzing, docs tests, stack/resource analysis, conditional compilation, reproducibility, crypto, packages, headers/docs, contracts and frozen core | CI gates, fuzz corpus, deterministic builds, cryptographic vectors and compatibility suite |

## Delivery phases and truthful status

- **M0 — Native lexical base:** C17 scanner, source locations, MOST keywords/operators. This branch implements this phase.
- **M1 — Grammar:** declarations, expressions, blocks, functions, structs/enums, Pratt expressions, parser diagnostics.
- **M2 — Semantic core:** symbol tables, static types, inference, ADTs, exhaustive match, contracts and typed IR.
- **M3 — Safe memory:** regions, borrows, move/linear checking, slices, drop elaboration and allocator interfaces.
- **M4 — Native executable:** portable object/ELF first, then PE and Mach-O; C ABI and target-specific codegen.
- **M5 — WASM:** WASI and browser WASM targets, host bindings, UI and signals.
- **M6 — Toolchain:** tests, fuzzing, docs tests, profiler, reproducible builds, package hashes and self-hosting.

No claim of sub-5-MB self-hosting, full C-header parsing, 15-KB universal web bundles, constant-time cryptography, all-platform cross-compilation, or 30-year ABI stability is made until independently measured and tested.

## Compatibility policy

The 1.0 core grammar and semantics are frozen. Additions after 1.0 use versioned standard-library modules or explicitly versioned language editions; security fixes and compiler bug fixes must not silently change valid program meaning. Binary ABI stability is a separate promise from source compatibility.


## 147-feature architecture extension

The extended architecture backlog, including all 147 proposed capabilities, semantic constraints, platform caveats, duplicate resolution, implementation waves and truthful status ledger, is maintained in [MOST_147_FEATURE_REGISTRY.md](MOST_147_FEATURE_REGISTRY.md). The registry extends the 66 foundational rules; it does not imply that the listed features are already implemented. The canonical numbering is normalized to seven non-overlapping groups (1–21 through 127–147).

 
## MOST Function Registry 666

Каталог контрактов `language/functions_666.json` и его нормативное описание `MOST_FUNCTIONS_666.md` объединяют 147 прежних специфицированных возможностей и 519 дополнительных API-предложений. Это 666 стабильных записей спецификации, не 666 уже вызываемых функций.

Реестр не смешивается с 66 базовыми правилами, 666 лексическими токенами и 666-rule Constitution profile. В нём отдельно отслеживаются спецификация, состояние реализации, внешние source references и факт наличия native MOST callable. Сейчас для всех строк `most_native=false`.

MOST остаётся русскоязычным frontend над общей canonical typed IR REAPER. Морфология и синонимы разрешают имя к каноническому символу, но не меняют типы, эффекты, capabilities, ownership или runtime. Неоднозначность завершается диагностикой. Новые имена не становятся lexer keywords или runtime builtins до отдельного принятия.

Для перевода записи в implemented необходимы сигнатура, ошибки/эффекты, capability и ownership contract, resource limits, target gate, исходная реализация, executable acceptance tests, документация и source mapping. Подробно: [MOST Function Registry 666](MOST_FUNCTIONS_666.md).
