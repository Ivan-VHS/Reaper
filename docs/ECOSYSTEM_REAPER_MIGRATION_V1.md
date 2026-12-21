# Reaper ecosystem migration v1

**Date:** 2026-12-18  
**Scope:** the 10 repositories currently visible to the connected GitHub account under `Ivan-VHS`.  
**Target:** Reaper (`.rpr`) as the canonical language for portable application/domain logic across the ecosystem.

## Executive baseline

A recursive Git tree inventory of the default `main` branches found **9,450 tracked files** and **4,310 files with source-code extensions** across the 10 accessible repositories. The source-extension count includes tests, examples, scripts, developer tools, generated or vendored material where tracked; it is an inventory baseline, not a claim that all 4,310 files are production application logic.

| Repository | Tracked files | Code-extension candidates | Existing .rpr |
|---|---:|---:|---:|
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | 1,213 | 564 | 27 |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | 2,555 | 1,517 | 766 |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | 728 | 276 | 12 |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | 704 | 273 | 10 |
| [DAK](https://github.com/Ivan-VHS/DAK) | 2,897 | 1,354 | 235 |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | 604 | 102 | 13 |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | 210 | 98 | 28 |
| [MEMENTO](https://github.com/Ivan-VHS/MEMENTO) | 131 | 48 | 10 |
| [SAM](https://github.com/Ivan-VHS/SAM) | 187 | 72 | 19 |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | 221 | 6 | 1 |
| **Total** | **9,450** | **4,310** | **1,121** |

Source-extension totals include: Python 1,473; C 759; C/C++ headers 358; C++ 143; Rust 24; Go 15; Java 8; TypeScript 6; JavaScript 26; Lua 14; Swift 49; shell 50; PowerShell 11; assembly 39; SQL 8; Reaper `.rpr` 1,121; KA profile 1. Some counts overlap with code-support files such as headers and build/test tooling.

## Reaper implementation boundary — do not overclaim

The current Reaper repository explicitly distinguishes its broad reference runtime from the narrower end-to-end compiler:
- The reference execution path is currently Python-hosted and is the compatibility implementation for the wider supported language surface.
- The current Reaper compiler pipeline is a bounded slice: bindings, reassignment, `emit`, integer arithmetic/comparisons, `when/otherwise` and `loop while`.
- Function declarations/calls, lists, imports/exports and other parsed constructs are not yet accepted by the current end-to-end compiler pipeline.
- The native C17 emitter emits a limited subset and still delegates machine-code generation and process ABI to the host C compiler. It is not yet a general native machine-code backend, linker, loader or cross-target ABI implementation.
- The feature matrix marks multiple host, hardware, native and standard-library areas as partial, specification-only or pending.

Normative references: [Feature matrix](FEATURES.md), [Semantic Core](REAPER_SEMANTIC_CORE_V1.md), [Compiler Pipeline](COMPILER_PIPELINE_V1.md), [Hardware Language Boundary](HARDWARE_LANGUAGE.md).

**Consequence:** no bulk extension renames, no deleting working host implementations, and no claiming a file is migrated merely because it has a `.rpr` extension. Every port must compile/run on the exact target path and pass behavior-parity tests.

## Target architecture

1. **Reaper owns portable domain logic:** deterministic transformations, rules, validation, policy, state machines, application workflows and orchestration where the language/runtime has the required features.
2. **Host adapters are explicit and narrow:** OS calls, filesystem/network/database access, UI frameworks, audio callbacks, GPU/driver/MMIO, boot and kernel operations remain behind versioned interfaces until corresponding Reaper effects, ABI and target backends are implemented and qualified.
3. **Reaper is the source of truth for semantics:** versioned grammar, semantic contract, typed AST, IR, diagnostics and conformance cases must agree across the reference runtime, VM and native path.
4. **No shadow reimplementation:** once a Reaper module becomes authoritative, legacy code is reduced to a tested adapter or removed only after the parity gate passes.
5. **Repository identity/history stays intact:** migrate within each existing repository; no repository deletion, archival or history rewrite is part of this initiative.

## Migration waves

### Wave 0 — inventory and ownership
- Classify each candidate file: first-party source, test, example, build/tooling, generated, vendored, platform adapter or documentation.
- Record entry points, dependencies, public APIs, data formats, side effects and owners.
- Exclude third-party/generated artifacts from automatic rewriting; preserve provenance and license notices.

### Wave 1 — compiler/runtime prerequisites
- Complete canonical source maps and diagnostics across compiler paths.
- Implement and qualify functions, parameters, calls, lexical scopes, collections, imports/exports and error propagation in the shared Reaper pipeline.
- Define explicit effect/capability contracts for filesystem, process, network, database, UI, audio and hardware boundaries.
- Establish a versioned, self-contained Typed AST/IR producer-consumer path and backend conformance.
- Expand native target code generation, object emission, relocation/linking, ABI and runtime support before replacing low-level host code.

### Wave 2 — low-risk portable logic
Port small pure modules first: parsers, validators, policy rules, data transformations, math, deterministic state transitions and orchestration. Keep old implementations available during differential testing.

### Wave 3 — integration and host adapters
Port cross-module workflows and add Reaper-to-host adapter contracts. Do not implement host operations as hidden ambient authority. Test real OS, network, database, UI and audio integration on their supported platforms.

### Wave 4 — native and platform-specific code
Migrate C/C++/Rust/Go/Swift/Java and assembly only when Reaper's target backend, ABI, memory model, effects and hardware capabilities cover the actual use case. Until then, retain the smallest possible native adapter with a Reaper-owned contract.

### Wave 5 — retirement
Delete or archive a legacy implementation only when all of the following hold:
- Reaper implementation passes positive, negative, boundary and regression tests.
- Differential tests match the old behavior or an approved behavior change is recorded.
- Public API, file formats, persistence and compatibility are preserved.
- Security review, performance benchmark and platform integration pass.
- Release/rollback path is documented and CI evidence is attached.

## Required gate for every migrated module

- A module-level migration record identifies the old path, new `.rpr` path, source commit, Reaper feature requirements, host capabilities and rollback path.
- Reaper source is checked by the exact runtime/compiler path used in production; unsupported constructs fail closed.
- Conformance tests cover normal, empty, boundary, invalid and failure inputs.
- Differential tests compare old and new implementations before old code is retired.
- Static analysis, security, resource limits and performance tests are run.
- All relevant CI checks pass; results are linked in the PR.

## GitHub Actions rule

A `.rpr` file under `.github/workflows/` is a Reaper source file, **not** a native GitHub Actions workflow. GitHub Actions workflow definitions must remain valid YAML under `.github/workflows/*.yml` or `.yaml`. An Actions job may invoke Reaper through an explicitly provisioned host/runtime, but a Reaper script does not become a workflow by being placed in that directory.

## Repository migration priorities

### Pytyliki
- Inventory: 1213 tracked files; 564 source-extension candidates; 27 existing `.rpr` files.
- Languages/signals: C 268, headers 120, Python 111, Swift 11, TypeScript 3.
- First migration focus: C core and Python tooling are separate tracks; begin with portable validators and policy logic, preserve C ABI/runtime boundaries.

### Reaper
- Inventory: 2555 tracked files; 1517 source-extension candidates; 766 existing `.rpr` files.
- Languages/signals: Reaper 766, Python 459, C 174, headers 78, MJS 17.
- First migration focus: The language/compiler repository is the first migration dependency: expand the shared Typed AST/IR pipeline and retire Python reference components only after backend parity.

### OPlague
- Inventory: 728 tracked files; 276 source-extension candidates; 12 existing `.rpr` files.
- Languages/signals: Python 219, Rust 20, Reaper 12, C 4, plus Swift/JS tooling.
- First migration focus: Move domain policies and deterministic analysis first; retain Rust/C hardware and platform adapters until Reaper ABI and effect contracts qualify them.

### VentuSample
- Inventory: 704 tracked files; 273 source-extension candidates; 10 existing `.rpr` files.
- Languages/signals: Python 81, C++ 78, headers 45, C 23, headers 12, Lua 6.
- First migration focus: Translate pack orchestration, metadata, validation and deterministic DSP planning first; keep audio callbacks, DSP kernels and host plug-in interfaces native until parity is demonstrated.

### DAK
- Inventory: 2897 tracked files; 1354 source-extension candidates; 235 existing `.rpr` files.
- Languages/signals: Python 524, C 236, C++ 64, Reaper 235, Go 9, Java 6.
- First migration focus: Separate OS policy/orchestration from boot, kernel, driver, MMIO and ABI code; do not replace boot/runtime primitives before native target and linker support.

### Kaskad
- Inventory: 604 tracked files; 102 source-extension candidates; 13 existing `.rpr` files.
- Languages/signals: Python 32, MJS 20, C 16, Reaper 13, Swift 7.
- First migration focus: Start with research/workbench domain rules, catalogues and validators; preserve native bridge and UI adapters as explicit host boundaries.

### Ynifed
- Inventory: 210 tracked files; 98 source-extension candidates; 28 existing `.rpr` files.
- Languages/signals: Reaper 28, Python 29, C 18, Swift 7.
- First migration focus: Move decision, catalog and application policy logic; retain embedded C and Swift desktop boundary code pending target-specific Reaper support.

### MEMENTO
- Inventory: 131 tracked files; 48 source-extension candidates; 10 existing `.rpr` files.
- Languages/signals: C 14, Swift 7, Python 5, Reaper 10, C++ 1.
- First migration focus: Port Rift domain contracts and deterministic state transitions first; preserve C/Swift host integration until the Reaper persistence and native ABI adapters are qualified.

### SAM
- Inventory: 187 tracked files; 72 source-extension candidates; 19 existing `.rpr` files.
- Languages/signals: Reaper 19, Python 10, Go 6, C 6, SQL 4, TypeScript 3.
- First migration focus: Port routing, policy and queue semantics first; retain Go network/service host and SQL schema/migration artifacts until Reaper networking and DB adapters pass integration tests.

### Kungen
- Inventory: 221 tracked files; 6 source-extension candidates; 1 existing `.rpr` files.
- Languages/signals: Python 3, JavaScript 1, shell 1, Reaper 1.
- First migration focus: Documentation/governance-heavy; move validators and build helpers only where Reaper has equivalent deterministic file/process capabilities.

## Completion semantics

This baseline establishes a controlled migration programme and per-repository audit trail. It does **not** claim that 4,310 files have already been rewritten. Migration completion must be reported per file/module and per CI evidence, not inferred from repository-wide intent.
