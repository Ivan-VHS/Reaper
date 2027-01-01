# Reaper — System Core

**Reaper** is the programming language, semantic core and compiler toolchain. Its canonical source profile is `.rpr`; explicit composition uses `::`. The main developer surface is **Reaper Studio**. Game and graphics workloads such as **HopeYouRise** are Reaper applications/consumers, not a reason to duplicate compiler semantics or hide platform/GPU mechanisms inside the language core.

## One compiler graph

```text
Source → Tokens → Syntax → Resolved Model → Typed FlowIR
       → Verified Lowering → Target Pack → Artifact
```

## Compact compiler model

| Core part | Responsibility |
|---|---|
| **Flow Frontend** | Lexing, parsing, source profiles and source spans. |
| **Meaning** | Resolution, overloads, types, effects and stable diagnostics. |
| **FlowIR** | Typed, explicit transformations and control flow. |
| **Effect Gate** | Declared I/O, state, process, device and network effects. |
| **Verifier** | IR invariants, capability use, bounds and target constraints. |
| **Lowering** | Converts only verified IR to a backend representation. |
| **Target Pack** | Versioned ABI, object format, linker and runtime requirements. |
| **Studio / LSP / DAP / CLI** | Clients of shared compiler services, never parallel compilers. |

## Execution and target model

- **Reaper owns** the language grammar, type system, standard library, IR, diagnostics, compiler, debugger protocols and language package formats.
- **Pytyliki owns** live host characterization. Reaper may consume a validated `hardware-profile.v1` as optional compilation input; it must not duplicate processor probing or benchmark collection.
- **DAK owns** kernel and OS policy. Reaper owns the DAK target backend and DABI64 code-generation contract, but not the kernel implementation.
- **VentuSample owns** offline DSP authoring, music/SFX generation, loudness and content packs. The narrow HopeYouRise `hyr_audio` game-playback mixer is an application-scoped runtime exception, not a general Reaper audio engine. The physical device and callback remain host-owned.
- **Ynifed owns** decision/archive semantics and domain query meaning. Reaper may compile its declared language profile, but Ynifed-specific business rules stay in Ynifed.

Backends consume validated target facts and use only declared ISA/ABI capabilities; runtime hardware discovery belongs to Pytyliki. AOT is the default. Any future JIT is a separate sandboxed mode with explicit policy and measurement. HopeYouRise owns game-domain content and orchestration as an application; rendering, windows, input and GPU calls are provided through explicit native backend adapters and versioned contracts.

## Ownership and product

Reaper owns grammar, type system, standard library, IR, diagnostics, compiler, debugger protocols and language package formats. Pytyliki owns live host characterization; DAK owns kernel/OS policy and DABI64 implementation; VentuSample owns offline audio authoring/DSP; HopeYouRise HYR owns only its game playback mixer; DAK/platform hosts own physical audio devices; OPlague owns supported driver lifecycle; Ynifed owns decision/archive semantics. Reaper can provide their language/tooling integration without absorbing their domain engines.

## Verification and invariants

Every language feature needs grammar/API, implementation, positive and negative tests, stable diagnostics, docs and reproducible target evidence. Compile documentation examples. Fuzz malformed source and IR; test deterministic builds and effect rejection.

### Shared developer-service contract

The reference frontend exposes one source entrypoint, `reaper.typecheck.check_source`, and one already-parsed-AST entrypoint, `check_tree`. CLI checks, LanguageService/LSP, BackendService/Studio and module validation use these APIs rather than owning separate parse/type-check sequences. Cross-layer exception mapping uses `reaper.diagnostics.diagnostic_from_error`. The adapter contract and compatibility gates are documented in [Compiler Service Unification v1](docs/COMPILER_SERVICE_UNIFICATION_V1.md).

This unifies the supported reference semantic path only. Language Platform v2, Quarry IR, the VM bytecode path, native C17 AOT and self-hosted compiler stages retain separate maturity and conformance gates.

- One grammar and semantic definition per construct.
- No backend accepts unverified IR.
- No ambient authority; effects require explicit capabilities.
- Target profiles are validated inputs, not hidden machine probes.
- Exact language name: **Reaper**.

This document defines the target architecture, not a claim that all paths already conform.


## Ivan-VHS portfolio architecture

This repository follows the [Ivan-VHS System Architecture v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md). Its local layer and ownership map is recorded in [docs/REAPER_ARCHITECTURE_PROFILE_V1.md](docs/REAPER_ARCHITECTURE_PROFILE_V1.md), with the machine-readable profile at [.vhs/repository-architecture.v1.json](.vhs/repository-architecture.v1.json). These are architecture and path maps, not claims that every planned capability is already implemented.
