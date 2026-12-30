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

## Approval and merge policy

- Never merge a pull request manually. GitHub Auto-Merge owns the merge operation after the repository's configured requirements are satisfied.
- When repository-level Copilot auto-approval is explicitly enabled and Copilot approvals are configured to count toward merge requirements, submit an `APPROVE` review only when this review finds no unresolved P1/P2 defects, the diff respects this repository's contracts, and every applicable required CI/status check has completed successfully.
- If a P1/P2 defect exists, request changes and explain the exact trigger and impact. If CI is pending/failed, required evidence is missing, or review confidence is insufficient, do not approve; leave a clear comment describing the blocker.
- Never treat an approval assessment, a green unrelated workflow, or an absence of findings as a substitute for required test evidence.
- Do not dismiss human review requirements, branch protection, required status checks, merge queues, or code-owner controls to make auto-merge succeed.

## Shared Ivan-VHS / Infernal Systems context

Before reviewing or implementing changes, read the root [IVAN_VHS_STYLE_MANIFESTO.md](../IVAN_VHS_STYLE_MANIFESTO.md), [SYSTEM_CONTEXT.prompt](../SYSTEM_CONTEXT.prompt), AGENTS.md and CONTRIBUTING.md. Prefer integration over new subsystems; preserve local ownership, safety, ABI/API, license and resource contracts. Require explicit side effects, deterministic behavior where applicable, bounded inputs, real test evidence and synchronized documentation. Use idiomatic host-language style; the shared visual doctrine never overrides a repository's versioned design tokens. Do not include private identity or biometric data in commits. Do not make style-only review findings or weaken the existing approval/merge policy.


## Reaper APEX — universal participation and infrastructure review

Use [Reaper APEX](../docs/REAPER_APEX_UNIVERSAL_EVOLUTION_SYSTEM_V1.md) and its machine policy at [reaper-apex.policy.v1.json](../.architecture/reaper-apex.policy.v1.json) for every engineering task with code, architecture, build, automation, testing, system or integration impact, including work whose main language is not Reaper.

Reviewers and agents must verify that the change:
- records the canonical Reaper scan and the destination repository/owner scan at appropriate depth;
- has exactly one primary workstream and identifies the domain owner;
- includes a real Reaper contribution or an evidence-backed no-op rationale;
- identifies the enabling layers actually touched (frontend, semantics, IR, verifier, optimizer, lowering, codegen/backend, ABI/FFI, runtime, standard library, loader, host/kernel boundary, build/tooling and tests);
- preserves the host stack, domain ownership and versioned compatibility boundaries;
- tests the semantic path end to end at the applicable maturity level, rather than inferring native support from parser, VM or governance checks;
- reports precise maturity, test commands, target profile, unverified behavior and remaining blockers.

A source-language feature must be evaluated across specification, lexing, parsing, resolution, typing, effects/capabilities, semantic model, canonical IR, verifier, optimization, execution, native lowering, ABI/runtime calls, tooling, conformance and migration. Check the actual changed vertical slice; do not demand unrelated layers and do not allow a missing required layer to be hidden by a host-language shim.

The APEX contract does not override local ownership. Keep kernel and privileged OS mechanisms in DAK, assigned low-level native mechanisms in Pytyliki, audio/DSP implementation in VentuSample, and other declared domain engines in their owners. Reaper may supply language-facing APIs, policy, contracts, code generation and integration tests. Do not approve claims of full self-hosting, backend parity, direct object emission, hardware access or kernel execution without fresh path-specific evidence.

The governance workflow validates only that policy/document/instruction wiring exists. It is not a compiler/runtime/backend/OS test and must never be reported as one. Preserve all existing approval, branch protection, required check, CODEOWNERS and Auto-Merge rules.
