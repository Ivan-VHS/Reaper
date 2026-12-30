# VHS-IR v2 — Compatibility Executable IR

> **Architecture update:** the canonical successor is now **Universum IR v1** (`universum.ir.v1`). This document remains the compatibility specification for `vhs.ir.v2`; existing v2 modules are not silently rewritten. New canonical producers must target Universum IR. The current v2 reference executor remains limited to its scalar/CFG profile. See [Universum IR v1](UNIVERSUM_IR_V1.md).

**Compatibility contract:** `vhs.ir.v2`  
**Canonical successor:** `universum.ir.v1`  
**Semantic owner:** Reaper  
**Native verifier and host owner:** Pytyliki  
**Ecosystem:** all Ivan-VHS repositories  
**Status:** frozen compatibility specification; new canonical producers and schemas target Universum IR v1. This document does not claim that every listed language frontend or every opcode is already executable.

## 1. Decision

Universum IR is the canonical cross-language executable representation for the ecosystem. VHS-IR v2 is retained as a compatibility serialization and initial scalar/CFG execution profile. Every language keeps its grammar, compiler frontend, runtime semantics, diagnostics and release lifecycle. A verified frontend adapter lowers supported source constructs into Universum IR; the Universum verifier then admits the module to a profile-qualified interpreter or compatible native backend. This document describes only the legacy VHS-IR v2 serialization and its compatibility checks.

The standard does **not** force all languages through a universal AST, translate source text from one language into another, or erase language-specific behavior. A lowering is accepted only when the adapter can preserve the source language's observable semantics. Unsupported constructs fail closed and remain source-attributed migration gaps; they are never guessed into a nearby opcode.

VHS-IR v2 is the successor to v1, not an in-place mutation. Existing `vhs.ir.v1`, `reaper.ir.v1`, Python VM bytecode, SemanticIR, Typed IR, resource IR, native MIR/LIR and backend-specific formats retain their existing meanings until an explicit, tested adapter replaces each path.

## 2. What the v2 compatibility envelope contains

The module is self-contained and versioned. It carries:

- language and adapter identity, source digests and canonical UTF-8 byte source maps;
- structural types, generic arguments, ABI layout and value ownership;
- typed SSA values and block parameters (the canonical phi representation);
- explicit basic blocks, terminators, exceptional edges and async suspension points;
- declared instruction/function/module effects, separate from granted host capabilities;
- memory/effect tokens and explicit resource cleanup scopes;
- language semantic profiles for evaluation order, overflow, nullability, exceptions, allocation, concurrency and dynamic dispatch;
- target triple, data layout, ABI and runtime profile;
- deterministic execution budgets, provenance and verifier metadata.

The machine-readable shape is [`language-fabric/v2/ir.schema.json`](../language-fabric/v2/ir.schema.json). The closed initial operation families are registered in [`opcode-registry.v1.json`](../language-fabric/v2/opcode-registry.v1.json); a name that is absent from the registry is not executable merely because it appears in a module.

## 3. Legacy v2 compatibility execution path

```text
source + exact compiler/toolchain identity
  -> native language frontend
  -> language-owned AST / semantic model
  -> typed semantic bridge
  -> Universum IR v1 producer
  -> structural + type + dominance + effect + ownership + ABI verifier
  -> canonical optimization pipeline
  -> verified executable module
       |-> Universum reference VM / interpreter
       |-> native target lowering -> machine object -> linker/runtime
       |-> WASM/WASI backend
       |-> explicitly qualified host/runtime bridge
```

The legacy v2 VM and any explicitly compatible native backend consume the v2 contract. New backends target Universum IR. Backend-specific lowering may choose different instructions, registers, calling conventions and object formats, but it cannot weaken source semantics or the verifier's invariants.

A backend must publish a capability matrix. It must reject a valid IR module when it cannot implement one of its required operations, effects, memory models, calling conventions or target features. Parsing, schema validation, IR verification, interpretation, native code emission, linking and successful execution are distinct evidence states.

## 4. IR execution model

### 4.1 Typed SSA and CFG

Each function is a control-flow graph of basic blocks. Every block has typed parameters; every instruction result has one stable value identity and one declared type/ownership class. A branch supplies arguments to its target block parameters. This is the sole canonical phi mechanism; legacy phi nodes are normalized into block arguments by adapters.

The verifier must check unique identities, definition-before-use, cross-block dominance, branch argument count/type, complete terminators, successor ownership, reachability policy and exception/suspension edges. A same-block earlier-definition check alone is not sufficient for v2.

### 4.2 Types and values

The core type algebra includes unit, booleans, fixed-width integers, floating-point and decimal values, text, bytes, tuples, records, enums, arrays, slices, vectors, options, results, references, pointers, functions, closures, trait/interface objects, dynamic values, tasks, actors, channels, SQL rows/relations, audio buffers and opaque foreign handles.

Type identity includes generic arguments and qualifiers. Layout-sensitive types carry size, alignment, field offsets and target data-layout constraints. No implicit lossy conversion is introduced by the IR. Every cast has an explicit conversion mode and a verifier rule.

### 4.3 Memory and lifetime

The IR can represent value, affine/linear, borrow-checked, ARC, tracing-GC, region/arena, manual and opaque-foreign memory models. These are semantic profiles, not interchangeable allocation strategies.

Operations such as move, borrow, end-borrow, retain, release, allocate, free, pin, unpin, bounds-check and resource-finalize are explicit. Borrow regions, aliases, escape rules and cleanup scopes are verifiable. Unsafe pointers, inline assembly, raw MMIO and unrestricted FFI require explicit unsafe capabilities and target contracts; they are not ambient language privileges.

### 4.4 Effects and authority

An effect states what an operation may do; it does not grant permission. Effects are explicit and composable, including pure computation, filesystem read/write, database read/write/transaction, process spawn, network, clock, entropy, hardware read/write, unsafe memory/FFI, audio offline and audio realtime.

Host capabilities are independently granted by the execution supervisor. A module cannot self-authorize. Effect tokens and memory tokens prevent optimizers from reordering observable operations across their dependencies. A backend must preserve exception behavior, evaluation order and side-effect order.

### 4.5 Errors, exceptions and control transfer

The IR represents `Result<T,E>`, language exceptions/unwind, panic/trap and non-returning failure as distinct semantic cases. `invoke` carries normal and exceptional successors. Cleanup actions execute on every applicable exit path. A frontend may normalize an exception model only when it can preserve catch ordering, stack unwinding, suppression and resource finalization.

### 4.6 Async and concurrency

Tasks, await/suspend/resume, cancellation, thread spawn/join, channels, atomic operations and actor mailboxes are explicit. The concurrency profile records the source memory model and scheduler assumptions. Atomic ordering, message ordering, actor isolation and cancellation semantics are not flattened into generic function calls.

### 4.7 SQL and domain extensions

SQL frontends lower query semantics to relational operations (scan, filter, project, join, aggregate, sort, limit), parameter binding and explicit transaction boundaries. A SQL module is not an arbitrary shell command or a string passed to a database without a typed query plan.

Audio operations carry sample format, channel count, frame count, timebase, latency and realtime class. An offline DSP operation cannot be relabeled realtime. Realtime operations must satisfy allocation, locking, callback and deadline constraints before a backend admits them.

Language- or domain-specific operations use versioned namespaces and registered semantics. The verifier must know the operation contract, type/effect rules and backend support. Unregistered extension opcodes are rejected.

## 5. Frontend preservation profiles

The language adapter records the semantics it preserves. At minimum:

| Language | Required semantic profile |
|---|---|
| C# | CLR value/reference types, generics, delegates, async/await, exceptions and GC identity |
| TypeScript | JavaScript runtime values, coercion, property access, prototype behavior, promises and exceptions; static types alone are insufficient |
| Go | goroutines, channels, defer/panic/recover, interface dispatch, escape/lifetime and Go memory model |
| Rust | ownership, moves, lifetimes, traits, drop order, panic strategy and explicitly isolated unsafe blocks |
| Kotlin | nullable types, JVM/Native representation, coroutine state, inline/value classes and exception behavior |
| Swift | value semantics, copy-on-write, ARC, exclusivity, generics, async/await and error propagation |
| PHP | dynamic value model, array/key behavior, references, generators, exceptions and runtime coercions |
| SQL | dialect, three-valued logic, NULL, collation, transaction isolation, parameter typing and query evaluation semantics |
| Bash | shell expansion, quoting, subshells, pipeline status, redirection, traps, environment and process/filesystem effects |
| Lua | table/metatable semantics, dynamic values, closures, coroutines and garbage-collector interactions |
| Zig | explicit allocators, error unions, comptime decisions, pointer/slice rules and target ABI |
| Haskell | lazy evaluation, purity, type classes, algebraic data types and explicit IO/effect sequencing |
| Erlang | process isolation, mailbox ordering, pattern matching, links/monitors, supervision and immutable values |
| Malbolge | exact instruction semantics, self-modifying memory behavior and bounded step/memory execution; transformations must not alter program behavior |
| Reaper | canonical `::` pipeline, explicit effects, type rules, bounded runtime semantics and stable diagnostics |
| C/C++ | integer/aliasing/undefined-behavior rules, object lifetime, exceptions, RAII, templates, atomics and ABI |
| Python | dynamic object model, exceptions, generators, async, reflection and host-runtime behavior |

Frontends should reuse authoritative compiler APIs or compiler IRs where practical (for example Roslyn, TypeScript compiler API, rustc MIR, Swift SIL, GHC Core/STG and BEAM metadata). A source parser without a semantic bridge is not a verified frontend.

## 6. Backend profiles

One verified module may have multiple backends, but each backend advertises only what it actually supports:

- **VHS reference VM:** deterministic semantics oracle for the verified opcode subset, with enforced memory, step, recursion and wall-time budgets.
- **Native AOT:** target-specific instruction selection, register allocation, spills, stack maps, relocations, object writing, linking and runtime ABI.
- **WASM/WASI:** only operations representable by the selected WASI/component profile and granted imports.
- **DAK DABI64:** custom ABI backend for the explicitly supported DAK x86-64 profile; it is not System V and must remain separately qualified.
- **JIT:** optional execution path with the same verifier, memory safety and capability checks as AOT.

Target profiles may include x86_64, AArch64, RISC-V and E2K. Listing a target is not evidence that its code generator, ABI, object writer or runtime is implemented.

The existing C17 source emitter is a transitional backend, not a substitute for direct machine-code generation. Existing DAK assembly/ELF finalization remains a qualified partial path, not a universal backend.

## 7. Migration of existing representations

| Existing representation | v2 migration rule |
|---|---|
| `vhs.ir.v1` | Verified adapter to typed SSA/block parameters; retain its conservative subset and explicit source maps |
| `reaper.ir.v1` | Adapter only; legacy codepoint spans require an explicit source-map bridge and may not be guessed as UTF-8 byte offsets |
| Python stack-bytecode IR | Dedicated VM adapter; never relabel it as VHS-IR |
| SemanticIR / HIR | Preserve as source-level analysis forms; lower to v2 after type/effect/ownership resolution |
| Typed IR / native MIR | Producers target the Universum IR block/value/type contract; v2 consumers use an explicit compatibility adapter |
| LIR / target machine IR | Backend-private lowering after v2 verification; not a competing cross-language interchange format |
| Resource IR v2 | Map handles, memory/effect tokens and cleanup scopes into the v2 core resource model |
| Plan IR | Remains planning/control metadata; only executable actions with explicit contracts may become v2 instructions |
| DABI64 / ELF / PE / Mach-O | Backend ABI and artifact layers downstream of v2, never source-language IRs |

No existing runtime is deleted until the same conformance corpus passes through the replacement path. Each migration records source digest, toolchain version, adapter version, IR digest, target ABI, tests and execution evidence.

## 8. Repository responsibilities

- **Reaper:** semantic authority, language profiles, Universum schema/opcode registry, compiler drivers, reference semantics and conformance governance.
- **Pytyliki:** bounded native v2 verifier, host/runtime ABI, target-aware primitives and independent verifier tests.
- **SAM:** language-pack adapters, frontend integrations and per-language fixtures for the polyglot catalog.
- **DAK:** OS/runtime integration, DABI64, kernel-facing service boundaries and target profiles.
- **VentuSample:** audio-domain IR operations, offline DSP lowering and separately qualified realtime paths.
- **OPlague:** Rust and inspection-domain adapters with read-only-by-default effects.
- **Kaskad:** mathematical/symbolic operations and numerical backends; proof claims remain distinct from executable results.
- **Ynifed:** YNI/YNF policy and decision-context adapters; snapshots are metadata, not executable code.
- **MEMENTO:** RIFT frontends and persistence/query adapters with explicit filesystem/database effects.

The repository-by-repository adoption inventory is [`ecosystem-adoption.v1.json`](../language-fabric/v2/ecosystem-adoption.v1.json); language frontend status is [`ecosystem-adapters.v1.json`](../language-fabric/v2/ecosystem-adapters.v1.json).

## 9. Mandatory conformance gates

A language/backend pair is marked executable only when all applicable gates pass:

1. Frontend identity, source digest and licensed toolchain provenance are recorded.
2. Positive, negative, malformed-input and boundary fixtures cover the declared source subset.
3. Type, control-flow, dominance, effect, memory/ownership, exception and ABI verification pass.
4. Differential tests compare values, errors, exit status, output ordering and observable side effects against the language's authoritative runtime.
5. Resource tests cover memory, steps, recursion, wall time, handles, cancellation and cleanup.
6. Deterministic replay produces the same normalized IR and result where the language contract permits determinism.
7. Native/VM parity tests pass for every operation advertised by both backends.
8. Security review confirms capability grants, FFI boundaries and sandbox policy.
9. Debug/source maps preserve the original source identity and byte spans.
10. CI publishes evidence tied to immutable commit, adapter, compiler and target versions.

A failed or unimplemented gate keeps the relevant language feature at `specified`, `partial` or `unsupported`; it must not be marketed as executable.

## 10. Delivery sequence

**Stage A — contract:** freeze v2 schema, opcode registry, language profiles and repository adoption manifests (this change).

**Stage B — verifier:** the initial Reaper verifier and bounded reference VM now execute a closed scalar/CFG slice (`const.int`, `const.bool`, `value.copy`, checked integer add, return and branch terminators), with type checks, UTF-8 source-span checks, SSA dominance, block arguments, effects, checked overflow, capability denial and step/wall-time limits. The independent fixed-storage C11 v2 verifier in Pytyliki, memory-token verification, full ownership transitions, exception cleanup and expanded opcode families remain next gates.

**Stage C — Reaper vertical slice:** connect the source compiler to the v2 producer and compare the same source-generated v2 fixtures across the reference VM and existing native slice. The current checked-add module is hand-authored IR and proves only that the first VM profile executes a verified module.

**Stage D — native ABI:** lower the verified scalar/control-flow subset to DABI64 and at least one standard host ABI; validate object/relocation/link/loader behavior.

**Stage E — language adapters:** onboard languages one by one, starting with the actual source-bearing folders in SAM and repositories. Do not mark a language complete until its semantic profile and differential corpus pass.

**Stage F — domain backends:** integrate DAK OS, Pytyliki native mechanisms, VentuSample audio graphs, OPlague inspection, Kaskad math, Ynifed policy and MEMENTO persistence.

**Stage G — optimization:** add dominance-based SSA transforms, inlining, specialization, constant propagation, effect-aware DCE, loop transforms, vectorization, register allocation and LTO with verifier checks after transformations.

The acceptance criterion is not the number of language names in a README. It is one canonical verified Universum IR module format, multiple proven frontend adapters, and multiple backends with measurable parity.
