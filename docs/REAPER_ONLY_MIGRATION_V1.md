# Reaper-only implementation and migration contract v1

**Decision:** Reaper is the only implementation language for the Reaper project and its delivered toolchain.  
**Target state:** no Python implementation/runtime/tooling, no C or C++ implementation/runtime, and no CMake build dependency.  
**Current state:** migration required; this contract does not claim that the repository has already reached the target.

## 1. Non-negotiable architecture

All language, compiler, runtime, developer-tool, packaging, test, release, and repository-automation logic is authored in Reaper (.rpr). Reaper owns the grammar, semantic model, diagnostics, typed IR, optimizer, bytecode, VM, native code generation, object writers, linker, loader, package format, and developer protocols.

The permitted implementation stack is:

| Area | Sole implementation |
|---|---|
| Language and compiler sources | Reaper (.rpr) |
| Runtime and standard library | Reaper (.rpr) |
| CLI, REPL, formatter, test runner | Reaper (.rpr) |
| LSP, DAP, Studio and project tools | Reaper (.rpr) |
| Build, package, install and release orchestration | Reaper (.rpr) |
| Native backend and object/executable writers | Reaper (.rpr) emitting target binary formats |
| Platform integration | Reaper-authored ABI adapters over documented OS binary interfaces |
| Build metadata and schemas | Versioned data contracts; no foreign-language build scripts |

Python, C, C++, CMake, external assemblers, and foreign-language runtimes are not alternate implementation options. A compatibility path is temporary migration debt, not a second product architecture.

## 2. Native does not mean C

Native execution is a Reaper compiler responsibility. The compiler lowers verified Reaper IR directly into target instructions and binary objects. It owns instruction selection, register allocation, stack/frame layout, relocations, symbol resolution, object serialization, executable layout, ABI lowering, and deterministic artifact identity.

The target OS, CPU ISA, executable format, firmware entry and system-call ABI are platform contracts. They are not permission to move language semantics into C or to invoke a foreign compiler. No external assembler, C compiler, CMake generator, Python interpreter, or language runtime may be required to compile or execute a Reaper program.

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
  -> Reaper object writer / executable writer
  -> Reaper loader and runtime
~~~

CLI, REPL, Studio, LSP, DAP, package tools, test runner, formatter, documentation tools and integrations are clients of these shared services. They must not contain their own parser, type checker, runtime semantics or backend.

The existing Reaper-authored bootstrap compiler and self-host modules are the canonical migration foundation. Legacy paths are retired only after the replacement passes the same golden corpus, negative diagnostics, resource-limit tests, and deterministic output checks.

## 4. Repository cutover phases

### R0 — Freeze and inventory

- Record every tracked source, generated source, build definition, workflow, tool, test and packaging entry point.
- Identify translated .rpr files that still contain py-import, py-stmt, py-ann, or equivalent host-language escape markers.
- Mark C/C++ sources and headers, Python package metadata, CMake files, and foreign-language scripts as migration blockers.
- Do not delete code based on file counts alone.

### R1 — Canonical Reaper runtime

- Consolidate parsing, semantic analysis, typed IR, diagnostics, bytecode, VM, modules, effects, ownership and resource accounting behind one Reaper API.
- Convert every surviving translated module into idiomatic Reaper. Remove host-language escape markers rather than preserving them as comments or hidden execution hooks.
- Keep one authoritative implementation for each semantic operation.
- Provide Reaper-native conformance fixtures for positive, negative, boundary, recovery and resource-exhaustion cases.

### R2 — Reaper-owned native toolchain

- Complete direct binary code generation for each supported target.
- Implement object and executable serialization, relocation handling, symbol resolution, static linking, bounded loading, process entry and runtime services in Reaper.
- Keep target-specific behavior behind versioned Reaper ABI contracts.
- Reconcile the wider runtime's supported features with the compiler's emitted instruction and object subset; never label a parsed feature as natively executable without end-to-end evidence.

### R3 — Reaper-only developer and delivery system

- Rewrite CLI, REPL, formatter, test discovery/runner, fuzz orchestration, benchmarks, LSP, DAP, Studio, package manager, installer, docs generator, build planner and release tooling in Reaper.
- Replace CMake with a Reaper build graph and Reaper-native build commands.
- Replace Python package metadata and Python-based workflows with Reaper package, bootstrap and release manifests.
- Make host scripts thin OS entry shims only where an OS requires them; keep all decisions and application logic in Reaper.

### R4 — Verified bootstrap and clean-room release

- Bootstrap from a signed, target-specific Reaper stage-0 executable with source commit, compiler version, ABI profile, input digest and provenance.
- Build stage 1 with stage 0; build stage 2 with stage 1; compare normalized artifacts deterministically.
- Run the complete Reaper-native tests with Python, C/C++, CMake, external assemblers and foreign application runtimes absent.
- Produce and verify installable artifacts and a provenance manifest using Reaper-owned code.
- A bootstrap executable is a binary trust root, not an ongoing foreign-language source dependency.

### R5 — Retirement

- Remove obsolete C/C++ sources and headers only after their Reaper replacements are implemented, linked, tested and shipped.
- Remove Python compatibility modules, Python markers, pyproject.toml, Python test harnesses and setup workflows only after Reaper-native replacements pass.
- Remove CMakeLists.txt, cmake/** and CMake workflows only after Reaper build/test/package/release commands cover their responsibilities.
- Remove duplicate/obsolete paths and update all docs, examples, editor integrations, manifests and repository maps.
- Run the Reaper-only inventory gate on the final tracked tree; no foreign implementation or build system may remain.

## 5. Acceptance gates

| Gate | Required evidence |
|---|---|
| Language authority | One Reaper grammar, semantic model, diagnostic catalog and typed IR |
| Runtime parity | Golden programs match across reference VM and native runtime |
| Native coverage | Every advertised construct has positive and negative native tests |
| ABI safety | Versioned, bounded, capability-gated host adapters |
| Tooling parity | Reaper-native CLI, REPL, formatter, test runner, LSP, DAP and Studio |
| Build independence | Clean build with no Python, C/C++, CMake or external assembler installed |
| Bootstrap | Verified stage-0 provenance and deterministic stage-1/stage-2 rebuild |
| Delivery | Reaper-native package/install/rollback/release and artifact verification |
| Retirement | Tracked-tree scan contains no forbidden implementation or build files |
| Evidence integrity | Every completion claim links to an executable test, build, artifact or migration receipt |

A partial backend remains PARTIAL. A workflow that merely omits Python while compiling C is not Reaper-only. A Reaper source file containing Python escape markers is not idiomatic Reaper. A C file that is called a native shim is still a C implementation and must be retired under this contract.

## 6. Initial repository baseline

The Git tree inspected for this migration contained 6,568 tracked blobs, including 3,164 .rpr files, 528 .c files, 247 .h files, 4 additional C++ family source/header files, 23 CMake build-definition files, and zero .py/.pyi files. The absence of Python files does not establish Python independence: the repository still contains Python package metadata, Python-oriented workflow steps, and translated Reaper modules with host-language escape markers.

This baseline is an inventory snapshot, not a live status counter. Re-run the Reaper-owned inventory gate against the active Git tree before each retirement decision.

## 7. Ownership boundaries

- Reaper owns language semantics, compilation, execution, toolchain, target lowering, package/build/test/release logic.
- Platform ABI adapters expose OS mechanisms; they do not parse or interpret Reaper source.
- Applications such as HopeYouRise consume Reaper as an engine/toolchain and keep application-domain behavior in their own Reaper modules.
- Hardware characterization remains an explicit versioned input from its owning subsystem; Reaper does not silently probe host hardware.
- Audio authoring and DSP remain outside Reaper's language core and belong to VentuSample; Reaper provides ordinary language and integration contracts only.

## 8. Change control

Every migration PR must state: source paths replaced, Reaper modules added, contracts changed, parity fixtures run, native targets exercised, foreign dependencies removed, remaining blockers, and rollback route. No mass deletion, renamed extension, generated-source disguise, or no-Python claim is accepted as a substitute for a working Reaper implementation.
