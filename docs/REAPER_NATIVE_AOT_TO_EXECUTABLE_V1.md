# Reaper — Direct source-to-executable native AOT v1

**Contract:** `reaper.native-expression.elf64.v1`  
**Product identity:** The Universal Language for Software & Systems Engineering  
**Target implemented by this increment:** `x86_64-unknown-linux-gnu`  
**Process ABI:** System V AMD64  
**Artifact:** static ELF64 `ET_EXEC`  
**Maturity:** bounded executable vertical slice; full-language and PE parity are not claimed.

## Product identity

Reaper is designed as one language and one compiler platform for five first-class areas: Product/AI/Data, Cloud/Distributed/Backend, Full-Stack/Developer Tools, Systems/OS/Security, and Enterprise/FinTech/Business Infrastructure.

Its differentiator is intended to be a shared semantic core rather than five DSLs: common parsing, typing, effects, ownership, IR verification, optimization policy, diagnostics, source maps, and target-qualified compilation. Domain libraries and platform runtimes remain explicit modules with versioned interfaces.

The engineering standard is evidence-led: deterministic builds, checked arithmetic, fail-closed lowering, explicit ABI/data layout, bounded resource use, source-to-machine provenance, capability-gated effects, and differential conformance. These are measurable release gates, not unsupported claims that Reaper is already the world's best language.

## Implemented vertical path

~~~text
.rpr expression
  -> native lexer
  -> expression AST with byte ranges
  -> verified typed HIR
  -> verified MIR
  -> target-bound LIR
  -> LIR-to-Canonical-Typed-IR-v1 adapter
  -> Canonical Typed IR verification
  -> verified target-specific x86-64 Machine IR v1
  -> x86-64 instruction encoding
  -> ELF64 ET_REL object
  -> startup object + relocation records
  -> in-tree ELF64 static linker
  -> static ELF64 ET_EXEC
  -> Linux process entry and exit status
~~~

The route is implemented in:
- `include/reaper/native_expression_elf64.h`
- `src/native_expression_elf64.c` / `src/native_expression_elf64_cli.c`
- `examples/native/aot_answer.rpr`
- `include/reaper/machine_ir_x86_64.h` / `src/machine_ir_x86_64.c`
- `include/reaper/native_x86_64_backend.h` / `src/native_x86_64_backend.c`
- `src/elf64.c` and `src/elf64_link.c`
- `tests/test_native_expression_elf64.c`
- `tests/run_native_expression_elf64.py`

It does not invoke a C compiler, textual assembler, external linker or dynamic interpreter for this executable route. The source frontend and typed stages run first; a verified target-specific x86-64 Machine IR normalizes scalar operations and source provenance before the encoder emits bytes that Reaper serializes and links into the process image.

## Exact source subset

The current source-to-executable profile is `reaper.expression.i64.v1`. It accepts signed i64 integer expressions with unary `+`/`-`, binary `+`/`-`/`*`, parentheses and normal parser precedence.

Each source expression is validated through the existing HIR, MIR and LIR verifiers. An explicit adapter lowers that verified LIR into Canonical Typed IR v1. Original UTF-8 byte ranges, source identity and line/column spans are retained for generated values, including the synthetic zero inserted for unary negation.

Unsupported names, calls, floating-point values, text, collections, statements, division and multi-function modules fail with diagnostics and no output image. The x86-64 backend performs checked arithmetic; overflow exits with status 1. Successful results are conveyed through the declared SysV AMD64 adapter and the Linux process exits with the low eight bits of the result.

## Object, linker and execution

The code object is ELF64 little-endian `ET_REL` for x86-64. A small startup object defines `_start`, a private `.bss` result slot, and relocations to the generated entry/result. Reaper's static linker resolves the startup-to-entry and startup-to-result references and emits a static `ET_EXEC` with separate executable and writable load segments. W+X sections remain rejected by the linker policy.

On Linux x86-64, the regression runner executes generated images directly and checks process exit status. On other build hosts, the object/image construction test still validates the emitted ELF format, while execution is skipped unless the host is the qualified target.

Run:

~~~sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-native-expression-elf64-tests --parallel
ctest --test-dir build -R '^native-reaper-source-to-elf64-image$' --output-on-failure
~~~

Build the public command-line driver and compile a source file:

~~~sh
cmake --build build --target reaper-native-aot --parallel
./build/reaper-native-aot examples/native/aot_answer.rpr -o build/answer.elf
./build/answer.elf
~~~

The sample exits with status 42. Negative CLI tests verify that unsupported operators, embedded NUL bytes, identical paths and symlink aliases are rejected without producing an executable or modifying the source.

On native Linux x86-64:

~~~sh
ctest --test-dir build -R '^native-reaper-(cli|source-to-elf64)' --output-on-failure
~~~

## Five-domain expansion

| Domain | Shared compiler foundation | Remaining domain-owned work |
|---|---|---|
| Product, AI, ML and Data | Common types, arithmetic, effects, target codegen | Tensors, model formats, inference/training runtime, data connectors, GPU backends |
| Cloud, Distributed and Backend | Common modules, typed calls, target ABI and linking foundations | Async/task execution, networking, RPC, durable messaging and distributed consistency |
| Full-Stack and Developer Tools | Shared source frontend, compiler APIs and native artifact pipeline | Full statement/function compilation, native UI libraries, LSP/DAP integration, WASM/browser target |
| Systems, OS and Cybersecurity | Explicit scalar IR, source provenance, ELF and static linking | CFG/SSA, memory/ownership analysis, atomics, MMIO/DMA effects, kernel ABI, drivers and secure runtime |
| Enterprise, FinTech and Business | Shared type/effect system and deterministic compilation goals | Decimal/fixed-point semantics, database/query runtime, transactions, audit and identity capabilities |

The five-domain Reaper-authored canaries and native ELF fixtures verify that domain profiles share one compilation base. They are not implementations of those domain runtimes.

## What is not yet complete

- A general-purpose target-neutral Machine IR with register classes, flags, scheduling constraints, calls, relocations and target-independent verification. The current x86-64 Machine IR v1 is target-specific and limited to scalar stack-slot operations.
- Full `.rpr` program lowering: statements, declarations, functions, calls, scopes, modules, collections, effectful operations and multi-block control flow.
- CFG/SSA construction and verification, dominator integration, phi resolution, optimization legality, ownership/lifetime dataflow and compiler-inserted drops.
- General liveness, physical register allocation, callee-save handling, spills, stack-frame layout and complete function ABI lowering.
- Multi-object source compilation and standard-library/runtime call lowering beyond the current startup adapter.
- Direct Windows COFF/PE32+ writer, Microsoft x64 ABI backend, import/export handling, base relocations, image construction and execution tests.
- Other qualified targets such as AArch64, RISC-V, E2K, WASM, Mach-O and GPU device code.
- Clean-room self-hosted compiler bootstrap and complete differential parity among reference runtime, VM and native outputs.

Windows x64 currently has a separate host-AOT route using a MinGW-w64 C compiler/linker for its qualified subset. That route is not the same as a direct Reaper Machine-IR-to-PE backend and must not be represented as such.

## Promotion gates

A source construct is native-supported only when the full chain exists: grammar and semantic analysis, typed IR, verified lowering, target code generation, object serialization, relocation/linking, executable validation, target execution and positive/negative/differential tests.

A target is promoted only with an exact triple, data layout, ABI, object format, linker contract, runtime entry, provenance and execution evidence. Parser support, metadata, successful cross-compilation or one scalar canary alone is not sufficient.