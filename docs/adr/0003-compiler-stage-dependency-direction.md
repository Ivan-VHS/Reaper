# ADR-0003: Compiler-stage dependency direction

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** frontend, semantic core, IR, optimizer, execution and tooling

## Context

A compiler needs stable one-way dependencies to prevent cycles between parser, semantic model, optimizer and runtime.

## Decision

Use the direction:

`source -> frontend -> semantic core -> verified IR -> optimizer -> execution/backend`

Tooling consumes public compiler interfaces. Standard-library declarations bind to semantic and effect contracts, not to a specific backend implementation. External federation adapters sit outside the compiler core and use versioned JSON or explicitly opted-in native ABI.

## Consequences

No stage imports a downstream implementation detail. Shared utilities remain small and dependency-light. A stage-boundary change includes an ownership update and dependency-graph review.

## Verification

The repository architecture registry, dependency-graph checks and tests must reject cycles and invalid stage transitions.
