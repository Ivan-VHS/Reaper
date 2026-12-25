# Reaper — Verse-derived language product portfolio v1

This document records the 44 line-derived Reaper product directions in `applications/verse_product_registry.rpr`.

## Scope

The registry defines one independently identified product direction for each unique source line L01–L44. It does not claim that the 44 compiler tools, DSLs, runtime services or applications are already implemented.

The status `specified-not-implemented` distinguishes a traceable product proposal from a shipped feature.

## Native ownership

- Reaper `.rpr` is the canonical language for application behavior, domain logic, policies, workflow and orchestration.
- Low-level memory, processor, device, DSP kernel and native ABI mechanisms belong to Pytyliki through explicit versioned contracts.
- Do not add permanent Python, C/C++, Rust, JavaScript/TypeScript, shell or other language runtimes for new product behavior.
- Existing native and Python paths remain bootstrap/compatibility material until parity and retirement gates are met.
- New semantics require a Semantic Core change, grammar contract and conformance evidence.

## Registry contract

Each row contains product identity, originating line, stable slug, product kind, source concept, Reaper implementation surface and maturity. The module exposes deterministic lookup, line filtering and uniqueness validation.

## Chorus reprise

L21–L24 are not duplicated. Their repeat is a second evolution pass over policy selection, federation, backpressure/stability and governance. The pass must refine the original four products and add tests, not new duplicate IDs.

## Per-product completion gate

1. Domain specification and explicit effects.
2. Versioned API and serialized contracts.
3. Reaper-native implementation or delegated Pytyliki contract.
4. Resource limits and failure semantics.
5. Conformance, malformed-input, boundary and replay tests.
6. Source maps, diagnostics and documentation where relevant.

## Current status

- Portfolio entries: 44.
- Registry source: `applications/verse_product_registry.rpr`.
- Executable implementations for all 44: not claimed.
- Compiler/backend parity: unchanged by this catalog.
