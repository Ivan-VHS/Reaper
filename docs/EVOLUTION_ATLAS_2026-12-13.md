# Reaper — Flow Verification Frontier 2026

> **Status:** design/content proposal dated 2026-12-13. This document does not claim the proposed capabilities are already implemented or released.

![Reaper — Flow Verification Frontier 2026](EVOLUTION_ATLAS_2026-12-13.svg)

## Purpose and decision

Reaper remains the programming language, semantic core and compiler toolchain. The next improvement is a precise verification frontier: every feature has an explicit implementation state at each stage, and successful parsing is never mistaken for type, lifetime, effect or backend correctness.

**Design thesis:** Make language guarantees explicit, composable and testable across every backend.

## Proposed capability package

### 1. Semantic Status Matrix

Create a machine-readable capability matrix for grammar, name resolution, type checking, effect checking, borrow/lifetime analysis, FlowIR verification, lowering, runtime and editor support. Mark constructs `implemented`, `partial`, `diagnostic_only`, `unsupported` or `planned`.

**Acceptance direction:** CLI, Studio, LSP, DAP and release notes consume the same status source; parser-only tests never imply backend parity.

### 2. Ownership and Lifetime Track

Develop a staged ownership model: explicit value ownership, lexical borrows, borrow-conflict checks, escape analysis, region/lifetime constraints and diagnostics. Keep each rule independently testable and publish the soundness boundary for the supported subset.

**Acceptance direction:** Do not claim a complete borrow checker, dependent-type system or static memory-safety guarantee until the full source-to-runtime path is proven.

### 3. Module and Dynamic-Call Contracts

Build an import graph with canonical module identity, version constraints, exported types and effect summaries. Resolve dynamic calls through declared interfaces or explicit closed target sets; diagnose unresolved targets before execution or lowering.

**Acceptance direction:** Import resolution and effect analysis are deterministic and never execute imported code.

### 4. Effect Gate and Capability Manifests

Represent I/O, filesystem, process, network, device and state effects in typed IR. A declaration describes intent; a separate host policy grants capabilities. Runtime checks remain mandatory at privileged boundaries.

**Acceptance direction:** A source-level effect annotation never grants an OS permission or access token.

### 5. Backend Conformance Frontier

Use the Python reference runtime as behavioral oracle for the supported language slice. Test C17/native and DABI64 targets against shared vectors, and mark unsupported constructs instead of silently approximating them.

**Acceptance direction:** Target claims are scoped to tested constructs, ABI versions and runtime features.

## Versioned contracts to define

- `FlowIR v1` defines typed values, control-flow blocks, explicit effects, source provenance and verifier invariants.
- `module-contract.v1` defines identity, exports, dependency versions, target constraints and effect summaries.
- `capability-manifest.v1` is declarative only; the host owns grant, revocation and runtime enforcement.
- `backend-conformance.v1` maps every feature to frontend, verifier, lowering, runtime and test status.
- Diagnostic codes remain stable API shared by CLI, Studio, LSP, DAP and tests.

## Verification and quality gates

1. Differential tests between the Python reference runtime and every supported native subset.
2. Negative tests for invalid borrows, escapes, effect violations, unresolved imports and dynamic dispatch.
3. Verifier property tests for CFG edges, value ownership and invalid IR rejection.
4. Module graph tests for cycles, version conflicts, duplicate identities and reproducible resolution.
5. Backend tests proving unsupported constructs fail explicitly rather than emit partial artifacts.
6. LSP/DAP tests for diagnostic stability, source spans and quick-fix applicability.
7. Security tests proving effect declarations cannot manufacture host capabilities.

## Non-negotiable boundaries

- Reaper owns grammar, typing, IR, diagnostics and compiler behavior.
- Duck owns kernel policy; Reaper owns only its target/ABI contract.
- VentuSample owns DSP and audio runtime; Reaper may integrate automation syntax, not a second audio engine.

**Cross-repository ownership:** Pytyliki provides optional read-only host facts; Duck owns DABI64 runtime enforcement; Ynifed owns decision/query-domain semantics. Reaper provides reusable language services without taking over their business rules.

## Visual and product surfaces

The companion SVG is an architectural map for documentation, release notes and review discussion. It is deliberately labeled as a proposal. Before publishing product screenshots or feature claims, replace conceptual elements with captures from a verified build. Keep diagrams accessible, version-controlled and consistent with source contracts.

Recommended follow-on visual set:
- component map showing ownership and data flow;
- state-machine view for the primary lifecycle;
- diagnostic/evidence example with realistic values;
- storyboard for the main desktop/CLI workflow;
- verification map showing which claims are actually covered.

## Delivery sequence

1. Publish the status matrix and FlowIR verifier invariants.
2. Complete one end-to-end vertical slice with effect and import checks.
3. Extend the slice to lifetime diagnostics and a qualified native backend; publish parity evidence.

## Release readiness checklist

- [ ] Each proposed feature has an owner and bounded acceptance criterion.
- [ ] Existing canonical contracts and project terminology are reused where possible.
- [ ] No unsupported capability is described as shipped, stable or production-ready.
- [ ] Negative tests cover missing, stale, malformed and ambiguous inputs.
- [ ] The diagram matches the implementation boundary and has accessible text.
- [ ] CI, independent review, rights/licensing and release evidence are checked before public release.
- [ ] The default branch remains unchanged until review and required checks pass.

## Change policy

This atlas is additive. It does not silently replace existing architecture, licenses, API contracts, release workflows or safety policy. If an existing normative document conflicts with a proposal here, resolve the conflict explicitly and update the canonical source first.

---
*Prepared for the Reaper repository by the Ivan-VHS ecosystem content pass.*
