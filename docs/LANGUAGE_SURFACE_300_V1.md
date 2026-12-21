# Reaper language surface — 300 components

**Contract:** `reaper.language-surface/v1`  
**Canonical registry:** [`language/features.json`](../language/features.json)  
**Owner:** Reaper  
**Inventory size:** 300 components across eight language domains

## Purpose

This inventory turns the 300-item language map into stable, machine-checkable Reaper feature records. It complements, rather than replaces, the normative [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md), implemented [grammar profile](REAPER_LANGUAGE_GRAMMAR_V1.md), typed compiler contracts, and conformance corpus.

Every item has a stable ID (`REAPER-LANG-001` through `REAPER-LANG-300`), a domain, a maturity status, acceptance gates, and evidence paths when an implementation or specification already exists. The original Russian component names are preserved in the registry.

## Domain map

| Domain | Components | Coverage boundary |
|---|---:|---|
| Language core, syntax and grammar | 50 | Lexer/parser, token model, expressions, declarations, scopes, flow composition and future grammar constructs |
| Type system and contracts | 30 | Inference, fixed-width checks, Result/error models, effects, capabilities and future type-system rules |
| Semantics, memory and execution | 45 | Reference runtime, VM, memory accounting, FFI, concurrency, snapshots and native execution contracts |
| Compiler frontend and analysis | 35 | AST, semantic IR, diagnostics, source spans, type analysis and planned compiler analyses |
| Mid-end, optimization and backends | 40 | Typed IR, lowering, constant folding, host C17 AOT and target-specific backend gates |
| Standard library and primitives | 35 | Runtime primitives, collections, I/O, data formats, concurrency and proposed cross-platform APIs |
| Tooling, ecosystem and packages | 35 | CLI, build workflow, formatter, LSP/DAP, CI, dependency and package-management roadmap |
| Verification, AI-native features and governance | 30 | Conformance, AST diffs, capability policies, formal methods, agent interfaces and language governance |
| **Total** | **300** | **Stable, versioned inventory; not a claim that all 300 are implemented** |

## Maturity contract

- `implemented`: an executable implementation and tests exist for the named, bounded slice. It does not imply every target or backend supports the whole concept.
- `partial`: working code or an integration exists, but semantics, backend parity, resource guarantees, or coverage remain incomplete.
- `specified`: a versioned or architectural contract exists; a complete end-to-end implementation is not claimed.
- `planned`: retained as a target capability; no implementation is claimed.

The validator checks unique IDs, all 300 contiguous ordinals, exact domain counts, dependency acyclicity, valid status labels, and the existence of all cited evidence paths. It deliberately does not promote a status merely because a design document or reserved token exists.

## Current implementation boundary

The current Reaper source tree already contains a lexer and parser, a Python reference runtime, a bytecode VM, conservative type analysis, source-mapped IR, typed HIR/MIR/LIR contracts, limited native C17 lowering, explicit Result values, bounded streaming, runtime memory accounting, capabilities/effects, opt-in FFI, formatter, LSP and DAP services, and conformance tests.

That does not make the entire language surface complete. The grammar document explicitly distinguishes accepted productions from reserved words, and the typed compiler pipeline documents unfinished CFG/SSA, borrow checking, full generic inference, register allocation, object writing, linking and loading. The per-item evidence and next gates in the registry preserve those distinctions.

## Validation

From the repository root:

```sh
python tools/validate_features.py language/features.json --summary
python -m unittest tests.test_feature_registry -v
```

A successful registry validation means the inventory is internally consistent and cited files exist. It is not a compiler conformance result for every component. A language feature becomes `implemented` only after its own parser/semantic contract, positive and negative fixtures, source diagnostics, runtime/backend coverage where applicable, and CI evidence are present.

## Evolution rules

1. Keep stable feature IDs; do not recycle an ID when a feature is renamed or split.
2. Add dependencies only when the prerequisite is real and acyclic.
3. Use `partial` for incomplete implementations; do not label reserved syntax as executable.
4. Attach code, tests and specification paths to every maturity claim.
5. Promote a component only after the acceptance gates listed for its domain pass.
6. Version grammar, semantic, IR and ABI changes independently when compatibility can be affected.
