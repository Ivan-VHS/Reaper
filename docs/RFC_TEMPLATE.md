# RFC-XXXX: <concise title>

- **Status:** Draft | Proposed | Accepted | Rejected | Deferred | Superseded
- **Owner:** <maintainer or domain>
- **Created:** YYYY-MM-DD
- **Target release:** <SemVer or none>
- **Affected contracts:** <IDs and versions>
- **Compatibility:** Patch | Minor | Major | New contract

## Summary

One-paragraph description of the change and the behavior it standardizes.

## Motivation and problem

Describe the concrete defect, missing capability, interoperability issue or requirement. Include evidence and affected users/components.

## Scope

### In scope

- <explicit behavior>

### Out of scope

- <behavior not changed or not claimed>

## Normative design

Describe the grammar/EBNF, typing, evaluation order, IR/schema fields, lifecycle transitions, resource limits and failure semantics affected by this RFC. Identify the normative source of truth; do not duplicate an existing grammar without updating its authority.

## Diagnostics and determinism

List stable diagnostic identifiers, triggering conditions and required paths. Define ordering, canonical serialization, hash inputs and any platform-dependent behavior.

## Compatibility and migration

Describe source, IR, schema, ABI and toolchain compatibility. Include old/new examples, versioning decision, migration steps and deprecation policy.

## Security and resource model

State capabilities, trust boundaries, effects, allocation behavior, quotas, isolation and failure containment. A declaration or Plan IR request must not itself grant authority.

## Alternatives considered

Compare viable alternatives and explain the selected design.

## Implementation and conformance

List implementation locations, positive fixtures, negative fixtures, expected diagnostic codes, determinism checks and required CI jobs. Mark unimplemented work as planned/experimental.

## Rollback

Explain how the change can be disabled or reverted without corrupting persisted data or published contracts.

## Open questions

- <question, owner and evidence needed>
