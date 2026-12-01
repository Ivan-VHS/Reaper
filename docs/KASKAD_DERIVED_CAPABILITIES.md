# Kaskad-derived mathematical capabilities for Reaper

**Status:** implementation roadmap; proposals become implemented only when the compiler/runtime and tests demonstrate them.

## Product goal

Bring Kaskad's mathematical precision into Reaper's own typed IR, diagnostics and deterministic tooling. Reaper is the execution and language layer; Kaskad remains the source of research definitions and evidence. Use Reaper-native implementations and examples, not Python scaffolding.

## Proposed compiler capabilities

### 1. Typed mathematical IR annotations

Attach optional, versioned metadata to IR nodes: domain/codomain, scalar or aggregate type, dimensions/units, preconditions, source span, provenance and proof-obligation IDs. Metadata must not silently alter runtime semantics.

### 2. Exact constant evaluation

Add a deterministic compile-time evaluator for supported integer/rational expressions with explicit overflow and division semantics. Keep exact values distinct from floating-point approximations and report when an operation leaves the exact domain.

### 3. Invariant-aware diagnostics

Introduce diagnostics for domain mismatch, dimension mismatch, invalid range, unchecked narrowing, overflow risk, missing precondition and unsupported proof obligation. Diagnostics carry stable codes, spans and actionable context.

### 4. Claim/evidence links

Allow a module or IR transformation to reference a versioned evidence record. The compiler may validate schema, dependency existence and source revision; it must never infer theorem truth from a successful build.

### 5. Deterministic counterexample tests

Create small Reaper-native fixtures for boundary values, zero cases, invalid domains, non-commuting operations and failed preconditions. Record seeds only when generation is genuinely randomized; prefer deterministic vectors.

## Compatibility and architecture

- Preserve canonical IR and SourceMap/Span as the source of diagnostic locations.
- Keep HIR/MIR/LIR responsibilities distinct; metadata must survive lowering or be explicitly discarded with a diagnostic.
- Keep classic, flow-first, MOST and DSL modes interoperable without changing their existing meaning.
- Preserve `ok/err` and Result semantics; validation failures must remain typed.
- Do not couple compiler correctness to network access or a live Kaskad service.
- Reaper remains the implementation language for Reaper-side code and examples.

## Delivery slices

1. Define a versioned mathematical metadata schema and IR invariants.
2. Implement parser/type-checker diagnostics for one narrow family (domains and dimensions).
3. Add exact integer/rational constant-folding for a documented subset.
4. Add golden IR/Span vectors and deterministic negative fixtures.
5. Add an evidence-link validator and compatibility tests across lowering stages.

## Acceptance

Every new diagnostic has a stable code and source span; exact and approximate values are not conflated; metadata round-trips through supported IR stages; unsupported semantics fail explicitly; all examples and tests are native Reaper artifacts.
