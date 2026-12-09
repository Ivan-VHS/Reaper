# Quality and Clarity Assurance Standard

**Status:** repository engineering standard  
**Applies to:** every maintained source, test, interface, data contract, document, build definition and user-facing artifact in this repository  
**Repository:** Ivan-VHS/Reaper

**Rule:** a check is evidence only for the exact revision, configuration, platform and inputs that were actually checked.

## 1. Purpose

Keep the repository correct, internally consistent, understandable and reproducible. Quality work covers implementation, architecture, contracts, data, documentation, interfaces and supported media. It must remove root causes rather than conceal symptoms, and it must not damage established behavior or erase domain evidence.

This standard complements the repository's existing coding agreement, architecture contract, security rules, project-specific quality profiles and CI workflows. It does not replace or duplicate them.

## 2. Required remediation cycle

For every confirmed issue:

1. **Locate and classify it.** Record the affected path, component, interface, user workflow, supported configuration and severity.
2. **Reproduce it.** Preserve the failing input, observed output, environment and exact revision. Distinguish a reproducible defect from a suspicion or design preference.
3. **Trace the root cause.** Inspect callers, dependencies, schemas, generated sources, fixtures and relevant history. Identify downstream contracts that could be affected.
4. **Correct the cause.** Prefer the smallest coherent fix. Do not add silent fallbacks, broad exception swallowing, arbitrary retries, duplicated state or compatibility-breaking shortcuts.
5. **Add regression evidence.** Include the normal case plus applicable negative, malformed-input, boundary, concurrency, recovery, determinism and compatibility cases. A regression test should fail against the reproduced defect and pass after the correction.
6. **Reconcile dependent artifacts.** Update the owning specification, schema, generated source of truth, documentation, examples, indexes, manifests and downstream consumers as needed. Remove stale or contradictory material rather than creating parallel copies.
7. **Verify proportionately.** Run focused tests first, then relevant package/build/integration/conformance/security/accessibility checks. A full-repository audit must be distinguished from changed-file lint.
8. **Review and report.** Inspect the complete diff. Record exact commands, results, commit SHA, platform/configuration and remaining limitations. Mark unexecuted checks as NOT RUN, not PASS.

Do not close an issue solely because a warning disappeared, a test was weakened, a file was renamed, or a planned feature was documented.

## 3. Defect and consistency coverage

Review applicable cases across:
- compile, parse, type, runtime, integration and packaging errors;
- incorrect behavior, crashes, hangs, data loss, races, leaks and recovery failures;
- invalid assumptions, incomplete requirements, missing acceptance criteria and unsupported claims;
- mismatched schemas, stale references, identifier drift, duplicated sources of truth and inconsistent versioning;
- boundary, overflow, units, precision, ordering, determinism, resource limits and permission/capability checks;
- API/ABI, file-format, localization, accessibility and backwards-compatibility regressions;
- unclear instructions, unreadable output, ambiguous states, misleading errors and stale examples;
- visual or signal degradation where the repository actually produces or consumes such media.

Unknown, unsupported, unavailable, simulated, experimental and verified states must remain distinct. Never convert missing evidence into a success state.

## 4. Clarity, readability and factual precision

For every changed user-facing or engineering-facing text, specification, diagnostic, error, API description or workflow:

- identify its audience and the decision or action it must support;
- use one canonical term for each concept; define unavoidable specialized terms;
- state actor, action, object, preconditions, result and failure behavior where relevant;
- make scope, units, defaults, limits, timeouts, ownership, permissions and version assumptions explicit;
- use examples that match current executable behavior and current paths;
- remove accidental repetition, filler, vague intensifiers and redundant explanations;
- replace ambiguous pronouns, undefined references and overloaded terms;
- separate requirements, recommendations, observations, hypotheses and future plans;
- verify that headings, tables, lists, diagrams and navigation reveal the actual structure;
- reconcile translations and localized UI strings with the canonical terminology and fit constraints.

A linter can detect mechanical defects, but it cannot certify semantic clarity. Ambiguity, factual correctness, completeness and reader comprehension require a documented review against the actual implementation and user task.

## 5. Visual, image and signal integrity

Apply this profile only to artifacts the repository really creates, displays, measures or transports. Do not impose arbitrary media checks on unrelated modules.

For images, screenshots, diagrams and rendered interfaces, verify against a named target or reference:
- effective resolution and scale; sharpness and legibility at intended display size;
- foreground/background contrast, focus, detail retention and visible boundaries;
- clipping, blur, aliasing, compression defects, rendering artifacts and image corruption;
- consistency of labels, alignment, safe areas, typography and state indication;
- fidelity between the approved source, generated output and captured evidence.

For audio, DSP, sampled data or other measurable signals, verify where applicable:
- sample rate, channel layout, bit depth, units, ranges and buffer/frame boundaries;
- clipping, DC offset, discontinuities, dropouts, unintended modulation and aliasing;
- signal-to-noise ratio, peak/RMS or other relevant measures with stated measurement method;
- deterministic processing, latency, phase/timing behavior and output integrity;
- exact reference vectors and tolerances, including platform-dependent limits.

For every metric, record the measurement method, units, reference profile, threshold and tolerance. Never infer quality from a screenshot's existence or from a successful export alone.

## 6. Diagnostic design

Diagnostics must be deterministic where possible, actionable, contextual and safe. They should identify the failed invariant, location or input, expected condition, observed condition and recovery guidance without leaking secrets or corrupting evidence.

The names `adjudicate_clarity()`, `verify_signal_integrity()`, `probe_edge_definition()` and `assert_resolution_compliance()` are candidate operation names, not a mandate to add fake APIs. Introduce an operation only when a real subsystem owns the responsibility, its input/output contract is defined, callers need it, and unit, boundary and integration tests prove its behavior. Prefer extending a canonical existing diagnostic to adding a duplicate.

## 7. Definition of done

A correction is complete only when:
- the root cause and affected scope are recorded;
- the behavior is covered by regression evidence;
- relevant dependent contracts and documentation agree with the implementation;
- the targeted checks pass on a recorded revision, or the exact blocker is documented;
- no unrelated behavior, protected data, domain evidence or public contract was changed inadvertently;
- the complete diff has been reviewed and remaining risks are explicit.

A repository-wide quality claim requires a repository-wide check. A changed-file workflow, sample build, screenshot or isolated test must be reported only for the coverage it actually provides.

## 8. Reaper-specific application

Apply this standard to the language front end, canonical grammar and AST/IR, type and contract checks, runtime/backend boundaries, diagnostics, module composition, CLI, editor/tooling and cross-language conformance. Preserve the frozen/stabilized Python reference boundary and the declared native-runtime migration gates. Prove semantic compatibility with fixtures and differential/conformance evidence; a parse success or a matching example is not enough. Keep application policy and orchestration in Reaper and bounded native mechanisms behind versioned Pytyliki contracts. For text clarity, verify that compiler/runtime diagnostics identify source span, category, cause, and an actionable correction without inventing certainty. For actual visual/audio outputs, use the relevant media profile and a pinned reference; do not make all Reaper components depend on media diagnostics.
