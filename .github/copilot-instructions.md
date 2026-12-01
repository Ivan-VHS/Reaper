# GitHub Copilot code review instructions

Read `AGENTS.md`, `CONTRIBUTING.md`, the relevant language specification, module contracts and tests before reviewing. Review the proposed diff against its base; report regressions introduced by this change, not unrelated baseline debt.

## Finding quality

- Report only concrete, actionable defects. Anchor each finding to the smallest changed line range and explain a triggering source program or execution path, the impact, and why this diff causes it.
- Use `[P1]`, `[P2]` or `[P3]` in finding titles. Reserve P1 for serious semantic, security, data-integrity, ABI or compatibility failures; use P2 for normal defects and P3 only for substantive low-impact issues.
- Do not invent test results, language features, compiler parity or runtime behavior. State uncertainty and missing evidence explicitly.
- Avoid style-only comments, speculative refactors, duplicate findings and generic requests to add tests. Do not approve or merge a pull request.

## Reaper-specific review

- Treat the formal language specification, Semantic Core and conformance suite as the authority for language meaning. The Python reference/bootstrap runtime and native compiler are implementations to compare against that authority, not substitutes for it.
- Check grammar, evaluation order, typing, effects/capabilities, error behavior, resource limits and compatibility together. Keep flow-first and classic syntax profiles coherent where both are affected.
- Preserve canonical typed IR and its source provenance: HIR/MIR/LIR boundaries, `Span`, byte offsets, SourceMap and diagnostics must remain consistent through every affected compiler stage.
- Treat diagnostic identifiers and serialized formats as public contracts. Never silently repurpose an existing diagnostic or change an ABI/layout without a versioned migration.
- Check the native backend against the same semantic and conformance cases as the reference implementation. Do not infer native-AOT parity from reference-runtime tests.
- Keep FFI, file, process, network, clock, device and shell effects explicit and capability-gated. Check recursion, instruction, heap, text and open-resource budgets.
- For Pytyliki, DAK, OPlague, VentuSample or Kaskad integration, inspect the owning repository's contract and consumer tests. Do not duplicate domain policy or claim a cross-repository change is complete when only one side changed.
