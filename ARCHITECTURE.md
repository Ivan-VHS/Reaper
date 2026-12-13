# Reaper — Flow Compiler Architecture

## Product identity

**Reaper is a programming language, semantic core and compiler toolchain.** Its defining idea is explicit composition: source expresses ordered transformations, contracts and effects; the compiler explains and verifies those semantics before execution or code generation.

The new architecture is **Flow Compiler**. Its canonical pipeline is:

`Source → Tokens → Syntax → Resolved Model → Typed FlowIR → Verified Lowering → Target Artifact`

The `::` composition operator and the `.rpr` source profile remain central language identities.

## Domain vocabulary

| Canonical name | Responsibility |
|---|---|
| **Flow Frontend** | Lexing, parsing, source profiles and source-span preservation. |
| **Meaning** | Name resolution, overload selection, type rules and semantic diagnostics. |
| **FlowIR** | Typed, explicit intermediate representation for transformations and control flow. |
| **Effect Gate** | Declares I/O, state, process, device and network effects before execution. |
| **Verifier** | Checks IR invariants, capability use, bounds and target constraints. |
| **Lowering** | Converts verified IR to the selected backend representation. |
| **Target Pack** | Versioned ABI, object format, linker and runtime requirements for a target. |
| **Studio** | Editor, debugger, LSP and visual views over compiler services. |

## Ownership boundaries

- **Reaper owns** the language grammar, type system, standard library, IR, diagnostics, compiler, debugger protocols and language package formats.
- **Pytyliki owns** live host characterization. Reaper may consume a validated `hardware-profile.v1` as optional compilation input; it must not duplicate processor probing or benchmark collection.
- **Duck owns** kernel and OS policy. Reaper owns the Duck target backend and DABI64 code-generation contract, but not the kernel implementation.
- **VentuSample owns** DSP and audio runtime. Reaper may provide an expression or automation language integration; it must not grow a second audio engine.
- **Ynifed owns** decision/archive semantics and domain query meaning. Reaper may compile its declared language profile, but Ynifed-specific business rules stay in Ynifed.

## Execution model

Replace the idea of a universal mutable system singleton with explicit compiler sessions. A `CompileSession` owns immutable inputs, target profile, capability grants, diagnostics and artifacts. Services receive the narrow context they need. This preserves determinism and makes parallel compilation possible without hidden global state.

Use a small set of typed result forms: success, diagnostic failure, unsupported target, denied effect and resource limit. Effects are explicit and checked at the boundary; parsing a program must never perform its declared I/O. Diagnostic codes are stable API and shared by CLI, Studio, LSP and tests.

Backends are capability-driven. A target advertises ABI and instruction features as validated facts; optimizations may use only features declared by the target contract. Runtime CPU discovery belongs elsewhere. AOT is the default; any future JIT must be a separate, sandboxed execution mode with explicit policy and measurements.

## First vertical slice

1. Freeze a compact FlowIR v1 schema and verifier invariants.
2. Route one real `.rpr` source program through the full frontend, type checker, verifier and one backend.
3. Make CLI, Studio and LSP consume the same diagnostic/result model.
4. Test deterministic compilation, source-span stability, effect rejection and malformed IR fuzz cases.
5. Audit the repository's broad framework/catalogue modules; retain only language features with executable semantics and tests.

## Invariants

- One grammar and one semantic definition per language construct.
- No backend accepts unverified IR.
- No ambient authority: effects require explicit capabilities.
- A target profile is input data, not a hidden machine probe.
- Documentation examples are compile-and-run conformance tests.

This document defines the target architecture, not a claim that all paths already conform.


## Ivan-VHS portfolio architecture

This repository follows the [Ivan-VHS System Architecture v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md). Its local layer and ownership map is recorded in [docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md](docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md), with the machine-readable profile at [.vhs/repository-architecture.v1.json](.vhs/repository-architecture.v1.json). These are architecture and path maps, not claims that every planned capability is already implemented.
