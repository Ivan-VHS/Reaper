# ADR-0004 — Rupture is an isolated symbolic frontend

**Status:** Accepted as architectural direction; profile admission remains gated  
**Date:** 2026-12-02

## Context

The Rupture corpus uses compound prefixes, punctuation relations, type-shaped numeric names, qualified mathematical symbols, operation-family declarations, hyphenated action chains and total::: assembly forms. The current Reaper Semantic Core defines one canonical :: pipeline and a shared type/effect/IR contract. Stream Processing is a separate specified proposal. Reinterpreting these symbols inside .rpr would introduce ambiguity and risk changing existing source meaning.

## Decision

1. Rupture is profile reaper-rupture, contract reaper.rupture.v1.
2. Proposed extension .rrpt remains unregistered until executable frontend and conformance gates pass.
3. The lexer uses a profile-local symbol catalog and longest-match tokenization with exact token/source provenance.
4. Hyphen is a separator only in action-chain and assembly-name productions.
5. Numeric type-shaped lexemes are candidates until representation, arithmetic, layout and ABI descriptors exist.
6. Mathematical names are registry descriptors, not implicit theorem/algorithm implementations.
7. Operations/actions require typed signatures, effects, ownership and resource contracts.
8. total::: creates a manifest, not a process launch.
9. All executable meaning lowers through existing Reaper Typed AST/IR/verifier; no private runtime/IR.
10. Profile admission requires positive/negative conformance, source maps, diagnostics and editor support.

## Consequences

Rupture preserves its symbolic visual surface without altering .rpr tokenization or the global operator catalog. Unknown descriptors fail closed. The first implementation may deliver catalogs and structural validators while lexer/parser/AST/lowering remain explicit milestones. Native execution is limited to a backend-qualified subset.

## Rollback

Disable profile selection and retain the contracts as experimental artifacts. Existing .rpr/.rflow, Semantic Core, operator catalog, IR and ABI remain unchanged.
