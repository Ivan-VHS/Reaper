# Reaper-only implementation and migration contract v1

**Decision:** Reaper is the only implementation language for the Reaper project and its delivered toolchain.  
**Target state:** no Python, C/C++, CMake or other foreign-language implementation/runtime/tooling in the target product.  
**Current state:** migration required; this contract does not claim that the repository has already reached the target.

## 1. Non-negotiable architecture

All language, compiler, runtime, developer-tool, packaging, build, test, release and repository-automation logic is authored in Reaper (.rpr). Reaper owns the grammar, semantic model, diagnostics, typed IR, optimizer, bytecode, VM, standard library, native code generation, object writers, linker, loader, package format and developer protocols.

| Area | Sole implementation |
|---|---|
| Language and compiler sources | Reaper (.rpr) |
| Runtime and standard library | Reaper (.rpr) |
| CLI, REPL, formatter, test runner | Reaper (.rpr) |
| LSP, DAP, Studio and project tools | Reaper (.rpr) |
| Build, package, install and release orchestration | Reaper (.rpr) |
| Native backend and object/executable writers | Reaper (.rpr) emitting target binary formats |
| Platform integration | Reaper-authored adapters over documented binary/protocol interfaces |
| Build metadata, schemas and manifests | Versioned data contracts; no foreign-language build scripts |

Python, C, C++, C#, Rust, Zig, JavaScript/TypeScript, CMake, external assemblers/linkers and foreign-language runtimes are not alternate implementation options. A compatibility path is temporary migration debt, not a second product architecture.

## 2. Native does not mean C

Native execution is a Reaper compiler responsibility. The compiler lowers verified Reaper IR directly into target instructions and binary objects. It owns instruction selection, register allocation, stack/frame layout, relocations, symbol resolution, object serialization, executable layout, ABI lowering, loader/runtime dispatch and deterministic artifact identity.

The target OS, CPU ISA, executable format, firmware entry and system-call ABI are platform contracts. They are not permission to move language semantics into C/C++ or to invoke a foreign compiler. No external assembler, C compiler, CMake generator, foreign-language runtime or package manager may be required to compile, test, install or execute a Reaper product.

## 3. One authority, not parallel implementations

The canonical pipeline is:

~~~text
.rpr source
  -> Reaper lexer
  -> Reaper parser and recovery
  -> name/module resolution
  -> type + effect + ownership analysis
  -> typed Reaper IR
  -> verification
  -> optimization
  -> verified target lowering
  -> Reaper object / executable writer
  -> Reaper loader and runtime
~~~

CLI, REPL, Studio, LSP, DAP, package tools, test runner, formatter, documentation tools and integrations are clients of these shared services. They must not contain their own parser, type checker, runtime semantics or backend.

Reaper-authored self-host modules are the migration foundation. Legacy paths are retired only after replacements pass the same golden corpus, negative diagnostics, resource-limit tests, deterministic output checks and rollback tests.

## 4. Repository cutover phases

### R0 — Freeze and inventory

- Record every tracked source, generated source, build definition, workflow, tool, test, package entry point and release step across the complete 13-repository portfolio.
- Identify translated .rpr files that still contain py-import, py-stmt, py-ann, py-assign or equivalent host-language escape markers.
- Mark C/C++ sources and headers, Python metadata, CMake files, foreign-language projects and host-runtime shims as migration blockers.
- Record current behavior, callers, tests, data formats, protocol boundaries and ownership before changing code.
- Do not delete code or relabel extensions based on file counts alone.

### R1 — Canonical Reaper runtime

- Consolidate parsing, semantic analysis, typed IR, diagnostics, bytecode, VM, modules, effects, ownership, memory and resource accounting behind one Reaper API.
- Convert translated modules into idiomatic Reaper. Remove host-language escape markers rather than preserving them as comments or hidden execution hooks.
- Keep exactly one authoritative implementation for each semantic operation.
- Add Reaper-native positive, negative, boundary, recovery, concurrency and resource-exhaustion fixtures.
- Establish deterministic differential runs against the old behavior before retiring each compatibility surface.

### R2 — Reaper-owned native toolchain

- Complete direct binary code generation for every advertised target.
- Implement instruction selection, register allocation, stack and frame layout, relocations, symbol resolution, object/executable serialization, static linking and bounded loading in Reaper.
- Remove text-assembly/external-assembler paths from the production compiler pipeline.
- Implement system-call, process entry, file, console, clock, entropy, thread, synchronization and device adapters in Reaper against versioned binary contracts.
- Reconcile the broad runtime's supported features with actual native lowering and execution; never label a parsed construct as natively executable without end-to-end evidence.

### R3 — Reaper-only developer and delivery system

- Rewrite CLI, REPL, formatter, test discovery/runner, fuzz orchestration, benchmarks, LSP, DAP, Studio, package manager, installer, documentation generator, build planner, repository validator and release tooling in Reaper.
- Replace CMake with a Reaper build graph and Reaper-native build/test/package/release commands.
- Replace Python package metadata and Python-oriented workflows with Reaper package, bootstrap and release manifests.
- Replace shell, PowerShell, JavaScript, Rust, C# and other workflow helpers with Reaper modules.
- Use host facilities only through small, versioned OS contracts; no host-language business logic or native-language shim is accepted.

### R4 — Verified bootstrap and clean-room release

- Bootstrap from a signed, target-specific Reaper stage-0 executable containing source commit, compiler version, ABI profile, input digest and provenance.
- Build stage 1 with stage 0; build stage 2 with stage 1; compare normalized artifacts deterministically.
- Run the complete Reaper-native test suite with Python, C/C++, CMake, external assemblers/linkers and foreign application runtimes absent.
- Produce and verify installable target artifacts, packages, rollback data and release provenance using Reaper-owned code.
- A bootstrap executable is a binary trust root, not an ongoing foreign-language source dependency.

### R5 — Retirement

- Remove C/C++ implementations only after Reaper replacements are implemented, linked, tested and shipped.
- Remove Python compatibility modules, Python package metadata, Python workflow steps and translated-host markers only after Reaper-native replacements pass.
- Remove CMakeLists.txt, cmake/**, CTest dependencies and CMake workflows only after Reaper build/test/package/release commands cover their responsibilities.
- Remove foreign-language project files, native shims, assemblers and host runtimes after adapter and rollback parity is proven.
- Update docs, examples, editor integrations, manifests and repository maps.
- Run the Reaper-authored tracked-tree inventory gate; no foreign implementation or build system may remain.

## 5. Acceptance gates

| Gate | Required evidence |
|---|---|
| Language authority | One Reaper grammar, semantic model, diagnostic catalog and typed IR |
| Runtime parity | Golden programs match across Reaper reference VM and native runtime |
| Native coverage | Every advertised construct has positive and negative native tests |
| ABI safety | Versioned, bounded, capability-gated Reaper adapters |
| Tooling parity | Reaper-native CLI, REPL, formatter, test runner, LSP, DAP and Studio |
| Build independence | Clean build with no Python, C/C++, CMake or external assembler/linker |
| Bootstrap | Verified stage-0 provenance and deterministic stage-1/stage-2 rebuild |
| Delivery | Reaper-native package/install/rollback/release and artifact verification |
| Retirement | Tracked-tree scan contains no forbidden implementation or build files |
| Evidence integrity | Every completion claim links to an executable test, build, artifact or migration receipt |

A partial backend remains PARTIAL. A workflow that merely omits Python while compiling C is not Reaper-only. A Reaper file containing translated Python escape markers is not idiomatic Reaper. A C file called a "native shim" is still a C implementation and must be retired under this contract.

## 6. Portfolio synchronization

The canonical portfolio baseline is migration/reaper-ecosystem-adoption.v1.json. Every repository exposes:

- reaper/portfolio_adoption_v1.rpr — domain-specific Reaper-only ownership profile;
- reaper/tests/portfolio_adoption_v1_tests.rpr — executable policy/conformance checks;
- docs/REAPER_FIRST_ARCHITECTURE_V1.md — repository-specific migration and acceptance policy.

All 13 profiles remain IN_PROGRESS. Creating or updating a policy, wrapper or adapter is not proof that the product has been fully migrated.

Special ownership invariants are preserved:

- HopeYouRise remains the reusable game engine; Potreby remains a separate game that consumes it.
- Audio authoring, DSP and playback ownership remains with VentuSample; HopeYouRise does not acquire a duplicate audio engine.
- DAK owns its operating-system and system-service domain, while Reaper owns the programming-language and compiler implementation that generates its target binaries.
- SAM owns merge/delivery policy; GitHub REST/GraphQL remain wire contracts, not foreign implementation hosts.

## 7. Change control

Every migration change must state: source paths replaced, Reaper modules added, contracts changed, parity fixtures run, native targets exercised, foreign dependencies removed, remaining blockers and rollback route. No mass deletion, renamed extension, generated-source disguise or "no Python" claim substitutes for a working Reaper implementation.
