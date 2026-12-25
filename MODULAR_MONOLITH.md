# Reaper — Modular Monolith Contract

**Status:** target architecture and migration gate; not a claim that every item is already implemented.

## Product boundary

Reaper is one language, semantic core and compiler toolchain. Its canonical source language is **Reaper** (`.rpr`); `.ka` remains a separately documented source profile over shared semantics. Studio, CLI, LSP and DAP are clients of the same compiler services, not parallel compilers.

## Canonical in-process modules

1. **Source Frontend** — lexing, parsing, source profiles and spans.
2. **Meaning** — names, types, effects, overloads and stable diagnostics.
3. **FlowIR** — canonical typed transformation/control-flow representation.
4. **Verifier** — invariants, capability use, bounds and target constraints.
5. **Lowering** — verified IR to a selected backend.
6. **Target Packs** — versioned ABI, object format, linker and runtime requirements.
7. **Developer Surfaces** — Studio, CLI, LSP and DAP over shared services.

These are bounded modules inside one compiler product. Do not create competing compiler pipelines or duplicate language rules in frontends.

## Monolith rules

- Keep one normative language specification, one semantic implementation and one conformance corpus.
- Make all frontends call shared parsing, diagnostics and compiler APIs.
- Keep filesystem, process, network, device and other effects explicit and capability-gated.
- Keep target-specific behavior in versioned backend/ABI packs; host discovery belongs to Pytyliki.
- Duck owns OS/kernel behavior; VentuSample owns audio/DSP; SAM owns merge actuation; other products own their domain data.
- Cross-repository integration uses versioned schemas and public APIs, never peer private source imports.
- Preserve supported source profiles, diagnostics, ABI and artifact compatibility.

## Build and verification gate

Use one canonical compiler build graph. Required checks: parser/type/effect unit tests, FlowIR verifier tests, stable diagnostic tests, backend conformance fixtures, source-profile compatibility, golden compile artifacts and one source-to-artifact vertical slice for each supported target. A Studio preview is not proof of executable target support.

## Migration sequence

1. Inventory compiler, runtime, language, framework and tooling files with explicit owners and canonical-source links.
2. Identify duplicate grammar, semantic, diagnostics and lowering paths.
3. Consolidate only proven duplicates behind the canonical compiler APIs.
4. Reduce Studio/CLI/LSP/DAP to adapters over the same service layer.
5. Remove superseded paths only after consumer, API, ABI and conformance evidence is recorded.

## Acceptance invariants

- Reaper is the only owner of Reaper language semantics and compiler behavior.
- No second compiler is hidden inside an application or editor.
- Unverified IR cannot reach lowering or execution.
- External effects and target capabilities are explicit.
- Reaper remains named **Reaper** in code, documentation and tooling.
