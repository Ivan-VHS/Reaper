# ADR-0002: Canonical IR and backend separation

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** compiler pipeline, VM and native backend

## Context

Frontend parsing, semantic analysis, IR verification, optimization and execution have different invariants. Coupling a backend to parser internals makes source changes leak into target-specific code and obscures semantic parity.

## Decision

The compiler stages communicate through explicit, versioned structures. Backends consume verified IR; optimizers must preserve its defined semantics; execution engines remain separate maturity tracks. Native C17 code does not independently redefine source-language semantics.

## Consequences

Each stage exposes validated inputs/outputs and bounded failure diagnostics. A new lowering or optimization pass needs precondition, postcondition and regression evidence. Unsupported constructs fail explicitly.

## Verification

Run stage-boundary tests, IR verifier tests, conformance tests and backend-specific checks on the same revision.
