# Reaper + Pytyliki migration target

> **Source-language policy update (11 December 2026):** the [Reaper-only source migration standard](REAPER_ONLY_SOURCE_MIGRATION_V1.md) supersedes this document wherever it describes Pytyliki as a permanent owner-authored source implementation. Pytyliki ABI and hardware contracts remain compatibility boundaries; their repository-owned executable behavior is migrated to Reaper.

**Migration workstream:** `RPR-PYT-MIGRATION-2026` · **Slice:** `MIG-02`  
**Status:** target contract; implementation and runtime parity are not yet complete.

## Complete language specification

The full source-to-runtime language specification is [Reaper Language Complete Specification v1](REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md). It is the consolidated architecture and migration reference; the existing Semantic Core v1, grammar profile and conformance corpus remain normative for the currently implemented source-language slice. This migration target does not upgrade any partial component to implemented status.

## Stream processing extension

The proposed ten-stage stream-processing profile is specified in [Reaper Stream Processing v1](REAPER_STREAM_PROCESSING_V1.md). Reaper owns its syntax, typed flow graph, stage semantics and conformance fixtures. Pytyliki may provide only bounded native primitives through a separately versioned contract; it does not parse `.rpr` or establish language semantics. The companion [Pytyliki native primitive target](https://github.com/Ivan-VHS/Pytyliki/blob/main/docs/REAPER_STREAM_NATIVE_PRIMITIVES_V1.md) remains `specified`, not shipped. Existing `pytyliki.c-abi.v1` and DABI64 boundaries are unchanged.

## Canonical ownership

Reaper is the sole source language for application and domain behavior: typed business logic, policies, orchestration, compiler semantics, modules, effects, deterministic workflows, contracts, and user-space service decisions.

Pytyliki is the native implementation counterpart: processor, memory, compute, DSP, device and platform primitives, plus the bounded native execution interface that Reaper calls through a versioned ABI.

Do not create a third application-language layer. New source-level product logic and executable tests must use Reaper or Pytyliki. Markdown, LaTeX, schemas, data, build metadata and declarative workflow configuration are not application-language implementations.

## Current bootstrap state — do not rewrite history

The current repository still contains a Python reference runtime, a partial native C17 compiler/backend, Python-based tooling/tests, and an optional Node.js adapter. The current project contract accurately records these as the existing baseline.

These components are migration sources, not the target. They must remain explicitly marked as bootstrap/compatibility while the Reaper-authored frontend, canonical IR, VM, standard library and Pytyliki native backend reach parity. Do not delete or rename them before the replacement passes the relevant golden, differential, runtime, CLI, LSP/DAP and regression suites.

## Component disposition

| Existing component | Target owner | Required transition |
|---|---|---|
| Lexer, parser, AST, diagnostics, spans | Reaper | Reaper-authored self-hosting frontend; byte-exact `Span` and `SourceMap` parity |
| Canonical typed IR, bytecode, verifier, VM | Reaper + Pytyliki | Reaper-owned semantics; Pytyliki native execution/backend with stable versioned ABI |
| Runtime, effects, modules, resources, standard library | Reaper | Reaper source modules and deterministic effect/resource contracts |
| Native compiler and platform backend | Pytyliki | Replace standalone C17 implementation track only after parity and ABI qualification |
| CLI, REPL, formatter, LSP, DAP, debugger, Studio | Reaper | Reaper-owned command and editor behavior; Pytyliki only for native host primitives |
| Python tools and Python/Node compatibility suites | Reaper or Pytyliki | Port each validator/fixture to the target toolchain, then retire the wrapper |
| C17 architecture registries and system ABI | Pytyliki | Preserve stable IDs and layouts; move canonical implementation ownership to Pytyliki |

## Non-negotiable language and safety rules

- Do not use Python, C/C++, JavaScript/TypeScript, Rust, Lua, Java, Go, PowerShell or shell programs as permanent product/runtime or test implementations.
- Existing C17 code is a bootstrap migration source. Target native ownership belongs to Pytyliki; C/C++ is not an additional final product language.
- Reaper remains the canonical owner of grammar and semantic meaning. Pytyliki must not silently fork Reaper syntax or reimplement domain policy.
- No hidden network, shell execution, process spawning, filesystem mutation, device access or privileged effects. Effects stay explicit and capability-gated.
- Preserve DABI64, canonical IR, source provenance, exact diagnostics, deterministic replay, quotas and error contracts.

## Acceptance gates before retiring bootstrap code

1. Reaper builds its frontend and required runtime from Reaper-authored sources.
2. Golden token, parser, AST, `Span`, IR and bytecode vectors match the established semantics.
3. Tree/VM/native execution agrees on positive, negative, overflow, resource-limit and failure-path tests.
4. The Pytyliki backend qualifies the host ABI and target builds; no implicit C ABI or host-layout serialization is introduced.
5. CLI, REPL, formatter, LSP/DAP, debugger and Studio workflows have equivalent tests.
6. Reaper/Pytyliki-only CI passes on clean checkouts without Python or Node runtimes.
7. The project contract, README, installation instructions and migration notes describe only evidence-backed maturity; removed bootstrap components are listed in the release notes.

**Completion statement:** this file defines the destination and gates for MIG-02. It does not claim self-hosting or language removal has already occurred.