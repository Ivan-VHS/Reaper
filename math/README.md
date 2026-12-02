# Reaper mathematical and semantic specifications

Mathematical records in Reaper describe compiler semantics, graph algorithms, resource bounds and numerical transformations. Normative language behavior remains defined by the Semantic Core and conformance corpus, not by explanatory formulas alone.

## Canonical sources

- [Semantic Core v1](../docs/REAPER_SEMANTIC_CORE_V1.md) — normative language behavior.
- [Dependency-first flow v1](../docs/DEPENDENCY_FIRST_FLOW_V1.md) — typed dependency graph and deterministic ordering.
- [Compiler pipeline v1](../docs/COMPILER_PIPELINE_V1.md) — frontend, typed AST, HIR/MIR and optimization boundaries.
- [IR v1](../docs/REAPER_IR_V1.md) — canonical intermediate representation.

## Selective code traceability

Use `@math-ref MATH-REAPER-<DOMAIN>-<NNN>` only for non-trivial algorithms or semantic invariants. Each record must identify assumptions, preconditions, postconditions, complexity/resource bounds, implementation location and conformance fixtures. UI glue, simple adapters and accessors do not require theorem links.

For a typed acyclic dependency graph \(G=(V,E)\), a valid dependency-first order is a permutation \(\pi\) of \(V\) such that every edge \(u\to v\) has \(\pi(u)<\pi(v)\). Cycle detection is therefore a validity precondition, not a display option. The graph contract separately defines node/edge identity and the supported operations; an ordering routine does not execute operations or prove arbitrary program correctness.

Compiler transformations must preserve the observable semantics declared by the Semantic Core for the supported subset. Property-style tests should generate bounded valid/invalid graphs and source cases with deterministic seeds, then check invariants, rejection behavior and differential conformance. They remain finite executable evidence, not a universal proof.

## Evidence boundary

A formula, registry entry or IR schema is not implementation evidence. Link implementation status to source, versioned contract, test and exact CI revision. Keep language semantics, IR structure, VM behavior and native backend maturity separate.
