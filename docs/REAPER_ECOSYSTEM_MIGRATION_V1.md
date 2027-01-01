# Reaper ecosystem migration — Reaper-only v2

**Coordinator:** Ivan-VHS/Reaper  
**Canonical implementation language:** Reaper (.rpr)  
**Portfolio scope:** 13 repositories; 29 legacy source/query/interchange/build formats  
**Status:** MIGRATION_IN_PROGRESS  
**Machine-readable baseline:** migration/reaper-ecosystem-adoption.v1.json  
**Reaper-only cutover:** migration/reaper-only-cutover.v1.json

## Decision

Reaper is the only implementation language for all 13 repositories. Product behavior, domain policy, compiler/runtime logic, application workflows, UI behavior, validation, generators, tests, build/package/install/release orchestration and repository automation must be implemented in Reaper.

This is a semantic migration, not a file-extension campaign. An unchanged source filename is not proof of conversion; a new .rpr wrapper is not proof that a wrapped foreign program has been migrated; a transpiled module is not proof of semantic parity.

The project-specific role of each repository is preserved. The implementation language is not. Existing C/C++, Python, C#, Rust, Zig, JavaScript/TypeScript, Java/Kotlin, Swift, Go, Lua, Ruby, shell, CMake and other foreign implementations are migration debt, not allowed native exceptions.

## What remains outside Reaper

The following are platform or interoperability contracts, not implementation languages:

- CPU instruction sets, calling conventions and register/exception conventions.
- Operating-system process, syscall, filesystem, memory, window, input, graphics and device ABIs.
- ELF, PE/COFF and Mach-O object/executable format specifications.
- Firmware handoff, interrupt entry, device registers and hardware wire protocols.
- Service wire protocols such as HTTPS, GitHub REST/GraphQL and OAuth/OIDC.
- Data/editorial/interchange formats such as JSON, YAML, HTML, CSS, Markdown, SQL schemas, media containers, image/audio codecs and package archive formats.

Reaper owns every parser, serializer, generator, validator, protocol client, effect/capability policy, error mapping and adapter used with those contracts. Media and device format specifications may be consumed; their foreign implementation libraries are not accepted target runtime dependencies. Assembly may be emitted as an intermediate or target artifact by Reaper, but no external assembler/linker may be needed by the final toolchain.

## Source surfaces and migration semantics

The legacy inventory includes Python, C/C++, C#, JavaScript, TypeScript, Rust, Go, Java, Kotlin, Swift, PHP, Ruby, Lua, Zig, Haskell, Erlang, Elixir, SQL, Bash, PowerShell, Assembly, HTML, CSS, JSON, YAML, Markdown, Dockerfile and Malbolge.

- Executable application logic is rewritten in Reaper using Reaper's own types, functions, modules, effects, ownership and tests.
- Language-specific semantics must be preserved rather than guessed away: ownership/drop behavior, ARC, exceptions, evaluation order, integer overflow, floating-point behavior, coercions, prototype/dispatch rules, async ordering, actor scheduling, database NULL/transaction semantics, shell argument boundaries, concurrency and error propagation.
- SQL becomes a typed Reaper query/transaction contract. Database dialect and transaction guarantees remain explicit protocol/data semantics.
- HTML/CSS remain document/style interchange formats. Reaper owns generators, validators, UI behavior and application policy; the browser is an OS/platform provider, not a source-language implementation host.
- JSON/YAML remain serializable data formats. Reaper owns their parsing policy, schema validation, transformations and generators.
- Markdown remains editorial/documentation content. Reaper owns structured checks and documentation tooling, not human prose.
- Dockerfile/container image formats remain delivery interchange until the Reaper build planner can reproduce the required image behavior without a foreign build engine.
- Assembly and machine code are target artifacts emitted/verified by Reaper. No hand-maintained assembler implementation or external assembler is a valid compiler backend.
- Malbolge remains an isolated, deterministic compatibility VM implemented in Reaper, with strict instruction and resource limits; it is never ambient host code.

The migration intake is inspect-only. It never invokes a discovered compiler, shell, package manager, foreign runtime, database statement or native library. Execution is admitted only through an explicit Reaper semantic model, verified IR, target backend, capability grant and resource budget.

## 13-repository ownership and legacy debt

| Repository | Reaper-owned responsibility | Current legacy debt to replace | Allowed external contracts |
|---|---|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Language, compiler, IR, VM, standard library, toolchain and orchestration | C17 runtime/compiler helpers, CMake/CTest, C-derived emitter, GAS/external assembler route, Python metadata/workflow and translation markers | CPU ISA, OS ABI, executable formats, firmware/device protocols |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Hardware inspection policy, benchmark orchestration, diagnostics and evidence validation | C11 hardware core and Rust EDAC adapter | Processor, memory, OS device and hardware-register contracts |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Device workbench, driver lifecycle, inspection admission and package policy | Rust/Slint desktop host and foreign-language PnP/driver workflow code | Windows PnP, driver, process and device-handle ABI |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Audio authoring, DSP, mixing, generation, manifests, quality gates and delivery | C++20/C11 DSP, Qt host and native plugin callbacks | Audio-device, real-time scheduling, stream and media-format contracts |
| [DAK](https://github.com/Ivan-VHS/DAK) | OS policy, package/image manifests, services, system automation and applications | C11 kernel/driver/boot code and C++20/Qt desktop/services | CPU ISA, boot/firmware, syscall, driver and executable-format ABI |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Mathematical definitions, exact models, reproducible experiments and research workbench | C/C++ numerical kernels and foreign research harnesses | Numeric representation, filesystem/time and scientific interchange contracts |
| [SAM](https://github.com/Ivan-VHS/SAM) | Merge eligibility, queues, audit, reconciliation and GitHub action admission | C#/.NET host and foreign-language GitHub workflow helpers | GitHub REST/GraphQL/webhooks, HTTPS and OAuth/OIDC protocols |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Curriculum, handbook semantics, reader state, learning policy and offline workflows | Native desktop/filesystem implementation and foreign reader/document helpers | OS filesystem, windowing, input, accessibility and document formats |
| [Potreby](https://github.com/Ivan-VHS/Potreby) | Game rules, combat, fighter/arena data, AI, match flow, progression and replay | C++20 combat/rendering and C11 primitives; AST-transpiled modules still need parity proof | OS process/input/graphics, GPU presentation and asset format contracts |
| [DIND](https://github.com/Ivan-VHS/DIND) | Animation, compositing, storyboard, shot plans, AI job policy and production orchestration | Native codecs/rendering providers and foreign compositing workflows | Media codec/container/color-space formats, GPU and frame-sync protocols |
| [Noi](https://github.com/Ivan-VHS/Noi) | Offline media workstation, media library, look development, review and export | C++20 media/frame kernel, FFmpeg/FFplay integration and foreign workflow tools | OS file/display/audio ABI, codec and GPU presentation protocols |
| [Builder-UPT](https://github.com/Ivan-VHS/Builder-UPT) | Build graph, dependency planning, execution admission, safety, receipts and release policy | External compiler/build-tool orchestration and foreign process/build scripts | OS process/pipe/job ABI, executable formats and package/signature formats |
| [HopeYouRise](https://github.com/Ivan-VHS/HopeYouRise) | Reusable game-engine policy, deterministic simulation, rendering/input integration and engine validation | C17 engine runtime, C#/.NET editor, optional Zig kernels and 12 Python compatibility/tool files | OS window/input, GPU/presentation, CPU ISA and device protocols |

**Identity boundaries:** HopeYouRise is the reusable game engine; Potreby is a separate consuming game. VentuSample owns audio authoring/DSP/playback; HopeYouRise must not duplicate an audio engine. Each repository keeps its own domain responsibility while the implementation, runtime and tooling converge on Reaper.

## Tracked inventory baseline — 2027-01-01

The current machine-readable register records tracked-file counts from each repository's main tree:

| Repository | .rpr | .py |
|---|---:|---:|
| Pytyliki | 364 | 0 |
| Reaper | 3,170 | 0 |
| OPlague | 471 | 0 |
| VentuSample | 346 | 0 |
| DAK | 6,258 | 0 |
| Kaskad | 295 | 0 |
| SAM | 302 | 0 |
| Kungen | 201 | 0 |
| Potreby | 4,066 | 0 |
| DIND | 402 | 0 |
| Noi | 97 | 0 |
| Builder-UPT | 63 | 0 |
| HopeYouRise | 51 | 12 |

These are extension counts, not implementation-completeness scores. Potreby reports 1,613 Python source files converted to Reaper (.rpr) by AST transpilation in commit 7b6cbdd. The .py paths are absent on main, but semantic/runtime parity across the converted modules remains unqualified. HopeYouRise still has 12 tracked Python files. Reaper itself has 3,170 .rpr files but also substantial C/C++/CMake legacy and a partial self-host backend.

## Execution and safety contract

A source format becomes an executable Reaper capability only after all relevant gates pass:

1. Inventory the complete tracked surface, owner, build path, behavior and existing tests.
2. Build a bounded Reaper frontend or importer with exact file identity, diagnostics and source spans.
3. Specify and implement types, evaluation order, numeric behavior, memory/lifetime rules, concurrency, errors and effects.
4. Lower into verified typed Reaper IR with source maps, ownership/effect facts and resource bounds.
5. Emit target binary artifacts through Reaper or use a documented external protocol/opaque data artifact—not a foreign language runtime.
6. Pass positive, negative, malformed-input, boundary, deterministic replay, fuzz and differential tests against the legacy baseline.
7. Retire the old implementation only after a clean checkout builds, tests, installs, runs and releases without it.

A language is not migrated merely because it has an extension entry, syntax highlighting, a parser, an installed compiler, a generated wrapper, a successful compile of one sample or a zero file-extension count.

## Portfolio cutover horizon

1. Freeze the 13-repository / 29-format inventory and validate each entry against the schemas.
2. Implement Reaper-native intake and diagnostics with stable codes, exact paths and source digests.
3. Convert actual application behavior per owning repository, starting with the largest semantic debt; compare output against the old behavior.
4. Complete typed Reaper IR verification for types, control flow, dominance, effects, ownership, concurrency and resource bounds.
5. Replace compiler/runtime/tooling/build/test/package/release implementations with Reaper modules.
6. Implement direct binary target code generation, object/executable writers, linker/loader and platform ABI adapters in Reaper.
7. Bootstrap Reaper from a signed stage-0 artifact and prove deterministic stage-1/stage-2 rebuilds.
8. Execute cross-repository parity, packaging, clean-checkout and retirement checks; remove legacy code only when evidence allows it.

Each stage is refreshed from repository evidence. Work advances on each owning repository's reviewable branch. No branch protection, independent review, required CI or licensing boundary is bypassed.

## Reaper-native migration surface

The JSON registry remains the versioned interchange manifest. The Reaper-authored adoption profiles in each repository define domain ownership and target policy. Reaper's source-side inventory classifier is located at selfhost/reaper_only_cutover.rpr, with conformance cases in selfhost/reaper_only_cutover_tests.rpr. The current classifier checks supplied tracked path/content records; the Reaper-native Git tree enumerator and clean-room invocation remain implementation work.

The per-repository profile/test/doc trio is policy and ownership evidence, not proof that the tracked foreign source has already been rewritten. All 13 profiles intentionally remain MIGRATION_IN_PROGRESS.
