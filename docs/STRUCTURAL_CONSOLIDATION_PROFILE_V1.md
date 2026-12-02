# Structural consolidation profile — Reaper

**Status:** planned adoption profile; no compiler/runtime rewrite is claimed by this document.  
**Canonical method:** SCJA-1 in DAK, docs/STRUCTURAL_CONSOLIDATION_STANDARD_V1.md. Merge the canonical DAK standard before adopting this cross-repository reference.

## Ownership map

| Area | Canonical owner | Consolidation rule |
|---|---|---|
| Source lexing, parsing and semantic diagnostics | Reaper frontend | Share token/source utilities without losing grammar-specific behavior or source offsets. |
| Canonical typed IR, HIR/MIR/LIR and bytecode VM | Compiler/runtime pipeline | Preserve stage contracts, type information, evaluation order and deterministic lowering. |
| Span and SourceMap | Canonical source provenance layer | Maintain source byte offsets and mappings through every transformation; do not regenerate approximate spans downstream. |
| Modules and dependency graph | Module loader | Keep one canonical import/export and cycle policy with explicit versioning and bounded resolution. |
| Resources and effects | Runtime capability/resource boundary | Centralize quotas and explicit effect admission without treating quotas as a security sandbox. |
| Native interoperability | Versioned DABI/host ABI boundary | Keep native loading opt-in, size/version checked, capability-gated and ownership-explicit. |

## Required actions

1. Inventory duplicated parsing, validation, IR serialization, diagnostic formatting and compatibility shims before merging responsibilities.
2. Consolidate shared semantics in Reaper-native modules; keep compatibility implementations only while they are required for parity and name their retirement gates.
3. Preserve separation between frontend, typed IR, lowering, VM/AOT backend, modules and host ABI. Similar data structures at different compiler stages are not automatically duplicates.
4. Join Pytyliki native services only through typed, versioned contracts. Keep low-level hardware and memory mechanisms in Pytyliki.
5. Absorb a helper into a canonical owner only after its callers, error behavior, Span/SourceMap behavior and golden outputs have been characterized.
6. Never introduce implicit file, process, network, clock, device, shell or native-library effects as a shortcut to tighter integration.

## Acceptance evidence

- Golden IR, diagnostics, spans, source maps, module graphs and deterministic replay remain equivalent where compatibility is required.
- Positive, negative, malformed-input, boundary and resource-limit cases cover each moved responsibility.
- Native ABI changes have explicit version/size validation and compatibility evidence.
- Reaper-native code and tests remain the target for new language/runtime behavior; Pytyliki is used for native mechanisms. Do not add Python test scaffolding for Duck/Reaper product behavior.
- CI results are tied to the exact PR head; unexecuted checks remain unverified.

Keep compiler-stage boundaries even when the internal implementation becomes denser.
