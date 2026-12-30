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


## Modular-monolith realization contract

Reaper is one compiler and language-toolchain product with one canonical compiler graph. The frontend, resolver, typed FlowIR, verifier, lowering and target pack are internal stages of one compiler—not parallel compilers or separately authoritative language services.

- Keep grammar, type/effect semantics, diagnostics, FlowIR and target contracts in one canonical implementation.
- Studio, CLI, LSP, DAP, package tooling and integrations are clients/adapters over shared compiler services; they must not fork parsing, type checking or lowering rules.
- Keep target-specific code behind explicit backend/ABI boundaries. Cross-repository integrations consume versioned contracts and never become a second owner of Reaper semantics.
- Compose native code through the existing root CMake graph and Reaper-native build/test entrypoints. Each implementation source has one build owner; avoid duplicate compilation and shadow runtimes.
- Retire legacy paths only after differential tests, diagnostics/API compatibility checks and deterministic artifact comparisons pass.

A monolithization change is complete only when all compiler frontends and tools exercise the same semantic core and the supported target suites pass without a parallel implementation path.


## Implementation map and verification evidence

**Document status:** language/toolchain architecture reference. Reaper's grammar, semantic services, IR, backends and clients have separate maturity gates; one passing subsystem test must not be generalized to the complete compiler.

| Concern | Implementation or contract | Verification source |
|---|---|---|
| Native compute boundary | [native/compute/src/reaper_compute.c](native/compute/src/reaper_compute.c), [native/compute/include/reaper_compute.h](native/compute/include/reaper_compute.h) | [native/compute/tests/test_compute.c](native/compute/tests/test_compute.c) |
| Language bootstrap smoke path | [tests/bootstrap_smoke.rpr](tests/bootstrap_smoke.rpr) | [tests/README.md](tests/README.md) |
| Port and adapter conformance | [ecosystem/ports/v1](ecosystem/ports/v1/) | [ecosystem/ports/v1/tests/ports_conformance.rpr](ecosystem/ports/v1/tests/ports_conformance.rpr) |
| Reaper-native bridge contract | [native/embedded/ril/integration/reaper](native/embedded/ril/integration/reaper/) | [bridge_contract_test.c](native/embedded/ril/integration/reaper/bridge_contract_test.c), [smoke_test.c](native/embedded/ril/integration/reaper/smoke_test.c) |
| Native build composition | [CMakeLists.txt](CMakeLists.txt), [Makefile](Makefile) | Repository test entry points listed in [tests/README.md](tests/README.md) |

These links identify testable slices, not a claim that all language constructs, runtime modes or target backends are complete. The source tree and test paths were checked on 2026-12-30; this editorial change did not run the tests. A release statement must cite CI for the exact revision and the exact target profile.

## Failure modes and boundary conditions

| Condition | Required compiler/toolchain behavior |
|---|---|
| Invalid token or malformed syntax | Emit a source-located diagnostic; do not construct a successful typed program. |
| Unresolved name, overload or type mismatch | Stop the affected semantic path and preserve a stable diagnostic code. |
| Undeclared effect or missing capability | Reject the operation instead of granting ambient host authority. |
| Invalid target or ABI profile | Reject lowering/package generation before writing an artifact. |
| Backend or runtime not available | Report the missing target capability; do not silently substitute a different execution model. |
| Partial or experimental backend | State the supported subset and keep its tests separate from claims about the full language. |

The compiler decision path is:

```mermaid
flowchart TD
    A[Reaper source] --> B[Lex and parse]
    B -->|syntax valid| C[Resolve and type-check]
    B -->|syntax error| X[Diagnostic]
    C -->|semantics valid| D[Build typed FlowIR]
    C -->|semantic error| X
    D --> E[Verify effects, bounds and target]
    E -->|verified| F[Lower and package for selected target]
    E -->|rejected| X
    F --> G[Run target-specific conformance tests]
```

A successful parse is not proof of executable semantics; a generated artifact is not proof that its target runtime or host integration is available. Preserve the exact language name **Reaper**, and keep application behavior, compiler semantics and host privileges under their respective owners.
