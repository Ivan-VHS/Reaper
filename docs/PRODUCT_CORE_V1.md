# Reaper — Flow-First Programming Language Pipeline

**Signature feature:** one canonical language pipeline that turns `.rpr` source into typed, verified program intent and target artifacts through shared compiler services.

## The recognizable language flow

**Source → Tokens → Syntax → Resolved Model → Typed FlowIR → Effect Gate → Verifier → Verified Lowering → Target Pack → Artifact.**

The CLI, Studio, LSP, DAP and build integrations are clients of this pipeline. They must not grow parallel parsers, type systems, diagnostics or lowering rules.

## The product's defining core

- **Flow Frontend:** grammar, source profiles, lexer/parser and source spans.
- **Meaning:** symbol resolution, types, overloads, effects and semantic diagnostics.
- **FlowIR + Verifier:** canonical typed representation and invariant checks.
- **Effect Gate:** explicit capability/effect validation.
- **Lowering + Target Packs:** verified transformations, ABI, object format and runtime requirements.
- **Developer Services:** compiler sessions, incremental analysis and shared diagnostics.
- **Adapters:** CLI, Studio, LSP, DAP and build-system entry points.

## Canonical implementation authority

- [System architecture](ARCHITECTURE.md) — current compiler graph and ownership.
- [Unified modular-monolith target](MODULAR_MONOLITH_TARGET.md) — target architecture and migration sequence.
- [Application consolidation](docs/APP_CONSOLIDATION_V1.md) — common CLI/Studio/app behavior.
- [Core function architecture](docs/architecture/CORE_FUNCTION_ARCHITECTURE.md) — stable public operation surface.
- [100-point consolidation standard](docs/ARCHITECTURAL_CONSOLIDATION_100_V1.md) — evidence-based closure gate.

This file is the product-facing identity card; the linked specifications and implementation evidence remain normative. It does not claim complete native parity or a self-hosted compiler.

## Ownership boundaries

Reaper owns language and compiler semantics. DAK owns kernel/OS behavior and the DABI64 implementation; Pytyliki owns host characterization; VentuSample owns audio/DSP. Consumers use versioned contracts rather than private source imports.

## Verification

Use the repository's canonical `make verify-all` pipeline and inspect the exact commit's CI. Preserve separate maturity for the Python reference runtime, C17 compiler/backend, VM, packaging and self-hosting. A parsed construct is not proof of execution or backend parity.
