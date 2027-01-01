# Reaper — five-domain native code generation v1

**Contract:** `reaper.five-domain-native-codegen.v1`  
**Language identity:** Универсальный компилируемый системно-прикладной язык.  
**Primary workstream:** Language Engineering  
**Native boundary:** Hardware & Native Engineering, supporting only  
**Status:** Integration increment; domain coverage canaries are not full domain runtime implementations.

## 1. Decision

Reaper has five equally first-class engineering domains:

1. Product Engineering, AI, Machine Learning & Data Engineering.
2. Cloud, Distributed Systems & Backend Infrastructure.
3. Full-Stack & Developer Tools.
4. Systems Programming, OS & Cybersecurity.
5. Enterprise, FinTech & Business Infrastructure.

They are not five dialects and do not own separate compilers, type systems, runtimes or intermediate representations. Each domain is expressed in canonical `.rpr` and consumes the same versioned compiler graph:

```text
.rpr source
  -> lexer / parser / source spans
  -> name, type and effect analysis
  -> typed HIR
  -> canonical MIR / CFG / SSA
  -> verified lowering
  -> target LIR / Machine IR
  -> target ABI and object emission
  -> link / load / qualified execution
```

Domain APIs, runtime libraries and execution profiles remain separate modules behind versioned contracts. They may not create independent language semantics.

## 2. What “machine code for every line” means

Natural-language requirements are not CPU instructions. A sentence may describe:
- executable behavior, which becomes typed source and eventually machine instructions;
- a type, ABI, effect or resource contract, which becomes a compiler/verifier rule;
- a library or runtime capability, which becomes an implementation plus tests;
- a constraint or non-functional requirement, which becomes an acceptance test, build rule or target policy;
- rationale or documentation, which remains documentation and provenance.

There is no valid one-line-of-prose-to-one-opcode mapping. The complete traceability path is:

`requirement ID -> domain contract -> .rpr source / verifier rule -> typed IR -> target lowering -> machine bytes -> artifact and execution test`.

A declaration or compile-time-only contract need not emit a runtime instruction. It must still be represented and checked at the appropriate compiler stage.

## 3. Shared implementation layers

| Layer | Shared responsibility | Domain-specific contribution |
|---|---|---|
| Language | Grammar, names, modules, generics, types | Domain APIs and types |
| Semantics | Ownership, lifetimes, effects, errors, concurrency | Domain invariants and capability requirements |
| IR | Typed HIR, MIR, CFG/SSA, source maps | Domain operations lowered to common IR |
| Execution | Hosted, freestanding, kernel, async, compute profiles | Domain runtime libraries and target requirements |
| Target | Machine IR, ABI, object format, linker contract | Target-qualified domain entrypoints |
| Toolchain | Compiler, package graph, tests, diagnostics, debugger | Domain SDKs, fixtures and integration checks |

Compiler passes must declare preconditions, preserved invariants, typed failure behavior and an executed post-verifier. Unknown effects, unsupported ABI shapes and unsupported instructions fail closed.

## 4. Five domain contracts

### 4.1 Product, AI, ML and Data

Owns application composition, tensor/model/data APIs, training and inference orchestration, ETL and product lifecycle. CPU/GPU kernels are selected through explicit backend contracts. Model loading, GPU execution and data connectors require separately qualified implementations and are not established by the scalar codegen canary.

### 4.2 Cloud, Distributed Systems and Backend

Owns service composition, network protocol APIs, async task orchestration, RPC, messaging, storage and distributed consistency policy. Network and process effects require explicit capabilities. A scalar arithmetic object is not evidence of a working server, cluster or network stack.

### 4.3 Full-Stack and Developer Tools

Owns native UI, APIs, CLI, IDE/LSP/DAP clients, package/build/test workflows and WebAssembly targets. All clients consume shared compiler services. Native application UI does not require an HTML/CSS/JavaScript runtime; WASM is a separately selected output target.

### 4.4 Systems, OS and Cybersecurity

Owns language-level systems contracts: explicit layout, pointers, ownership, atomics, FFI, target ABI, sections, entrypoints, memory effects and sandbox declarations. Pytyliki owns bounded generic native mechanisms; DAK owns OS/kernel/boot/device policy. Reaper owns language semantics, compiler lowering and the versioned target interface, not peer-owned kernel implementation.

### 4.5 Enterprise, FinTech and Business Infrastructure

Owns decimal/fixed-point types, transaction/query contracts, persistence APIs, audit, identity, permissions and business workflow semantics. Decimal precision, atomicity, idempotency and audit guarantees require dedicated semantic/runtime tests; they must not be inferred from integer machine-code generation.

## 5. Native backend integration

This increment integrates the existing C17 backend as a real root-CMake target:

- `reaper_elf64_writer`: deterministic ELF64 ET_REL serialization.
- `reaper_native_x86_64_backend`: verified Canonical Typed IR v1 to x86-64 machine instructions and ELF64 object.
- `reaper-native-x86-64-backend-tests`: positive, negative, malformed-input, deterministic-output and object-header checks.
- `run_native_x86_64_backend.py`: links and executes generated object fixtures on native Linux x86-64.

Qualified native target in this increment: `x86_64-unknown-linux-gnu`, System V AMD64 host entry adapter, ELF64 ET_REL.

The current direct C backend remains bounded to one parameter-free function, one basic block, i64/u32 scalar operations and return. It rejects unsupported targets, signatures, CFG shapes, types and opcodes. It does not establish general `.rpr` source-to-object parity.

The Reaper-authored x86-64 encoder and straight-line LIR lowering remain separate source-level building blocks. Their current accepted instruction/LIR subsets are described in:
- [Native AOT x86-64 encoder](NATIVE_AOT_X86_64_ENCODER_V1.md)
- [Native AOT x86-64 LIR](NATIVE_AOT_X86_64_LIR_V1.md)
- [Direct Typed IR to x86-64 ELF64 backend](NATIVE_TYPED_IR_X86_64_BACKEND_V1.md)

## 6. Five-domain conformance canary

`selfhost/five_domain_native_codegen.rpr` sends one bounded scalar canary for each of the five domain identities through the same Reaper-authored Typed IR -> HIR -> MIR -> LIR -> x86-64 byte-emission path. It checks:
- target identity;
- non-empty machine bytes;
- one machine-source provenance range per IR operation;
- exactly five successful domain cases.

The native C backend test independently emits ELF64 objects for the same five domain identities and the execution harness verifies the returned scalar values. These tests establish shared-pipeline integration only. They do not implement AI models, distributed services, GUI frameworks, kernels, databases or financial engines.

## 7. Acceptance

On any build host:
```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-native-x86-64-backend-tests --parallel
ctest --test-dir build -R "native-reaper-x86-64-typed-ir-elf64" --output-on-failure
python -m pytest tests/test_self_hosting.py -q
```

On native Linux x86-64 with Python available, CTest also runs the generated-object execution fixture:
```sh
ctest --test-dir build -R "native-reaper-x86-64-emitted-object-execution" --output-on-failure
```

A target is supported only with its exact triple, data layout, ABI, object format, linker/runtime contract and positive/negative execution evidence. Cross-compilation or metadata presence alone is insufficient.

## 8. Explicit non-claims and next gates

This increment does not claim:
- complete `.rpr` source-to-machine-code compilation;
- full CFG/SSA, liveness, physical register allocation, spills or general call lowering;
- complete ELF static/dynamic linking, loader or process startup;
- PE/COFF, Mach-O, AArch64, RISC-V or E2K backend parity;
- full no-std/freestanding standard library or bootable kernel production;
- AI training/inference, distributed transactions, native UI, database or FinTech runtime completion;
- self-hosting parity or retirement of the Python compatibility runtime.

Next compiler gates: canonical source frontend integration, CFG/SSA lowering, ownership/drop insertion, register allocation, calls and relocations, full ABI lowering, object/linker integration, source-map parity, target-specific execution runners and differential conformance. Domain gates remain independently owned and are added only with executable implementations and tests.
