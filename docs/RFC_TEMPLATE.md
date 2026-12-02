# RFC-NNNN: <short title>

- **Status:** Draft | Proposed | Accepted | Rejected | Superseded
- **Author:** <GitHub handle>
- **Created:** YYYY-MM-DD
- **Target release:** <SemVer or none>
- **Affected contracts:** <schema / ABI / IR identifiers>
- **Supersedes:** <RFC IDs or none>

## Summary

One paragraph describing the change and the intended user-visible or compiler-visible result.

## Motivation

Describe the concrete defect, interoperability gap, safety boundary or new requirement. Link reproducible examples and current behavior.

## Scope and non-goals

### In scope
- <specific language, semantic, IR, runtime or toolchain change>

### Out of scope
- <explicitly excluded behavior>

## Normative proposal

Specify exact syntax, types, state transitions, graph rules, diagnostics, binary effects and compatibility behavior. Include EBNF or schema excerpts where needed. Examples are not normative semantics.

## Ownership and affected repositories

| Repository | Owned responsibility | Required change |
|---|---|---|
| Reaper | Semantic Core, typed IR, Plan IR and policy | <change or none> |
| Pytyliki | C11 native validation, .ptl/KREMNIY, target/layout/object contracts | <change or none> |
| DAK | Kernel, driver, privilege and platform adapters | <change or none> |
| Repository OS | Ontology, lifecycle, provenance and package/artifact evidence | <change or none> |

## Compatibility and migration

State whether this is patch-, minor- or major-compatible. Define version bumps independently for language semantics, schema, ABI, object format profile and toolchain. Give a migration path and rejection policy for unknown versions.

## Security and determinism

Document capability effects, allocation, boundedness, privilege transitions, device access, network access, repeatability and deny-by-default behavior.

## Conformance plan

List positive, negative, boundary, fuzz, determinism, ABI/object and cross-repository fixtures. Every negative fixture must assert a stable diagnostic code. Include exact commands and CI workflows.

## Implementation and evidence

List source paths, tests, CI links, artifact hashes and outstanding gates. Distinguish specified, implemented, compiled, tested and released states.

## Alternatives considered

List plausible alternatives and why they were rejected.

## Open questions

Only unresolved decisions that block acceptance.

## Acceptance checklist

- [ ] Normative specification and schema updated
- [ ] Positive and negative corpus updated
- [ ] Diagnostics and source spans stable
- [ ] Reaper / Pytyliki / DAK ownership reviewed
- [ ] ABI, object and target impact reviewed
- [ ] Cross-repository CI passes
- [ ] Documentation and migration guidance updated
- [ ] Release notes and provenance evidence prepared
