# Repository Realization System v1

This system makes declared capabilities accountable. It is a repository-local C11 audit and queue generator, not an unrestricted code generator.

## Required lifecycle

| State | Meaning | Minimum requirement |
|---|---|---|
| DECLARED | A capability has been promised or specified | Source document and a concrete next action |
| QUEUED | Work is admitted to the realization queue | Source document and actionable implementation step |
| PARTIAL | A measurable slice exists, but scope remains incomplete | Explicit boundary and remaining work |
| IMPLEMENTED | Implementation and verification assets exist | Both paths must exist in this checkout |
| VERIFIED | The named implementation passed its authoritative tests | Implementation path, test path and a ci:<workflow> receipt label |
| BLOCKED | A real dependency or platform boundary prevents progress | Specific blocker and source reference |
| DEFERRED | Work is intentionally postponed | Reason and source reference |
| REJECTED / DEPRECATED | Capability was cancelled or superseded | Reason; never present as shipped functionality |

DONE, READY, COMPLETE and SUPPORTED are not lifecycle states. Do not use them as substitutes for VERIFIED.

## Inventory format

.realization/features.v1.tsv is the machine-readable inventory. Every row has exactly six tab-separated columns: id, state, implementation, verification, evidence, next_action_or_blocker.

Use - when implementation or tests do not exist. Evidence must point to a file in this checkout; optional #anchor is allowed. Do not put tabs or line breaks inside fields. Feature IDs are stable lowercase identifiers.

## Automated behavior

tools/realization_gate.c:
1. validates manifest schema, lifecycle names, relative paths and evidence files;
2. rejects duplicate IDs and unsafe paths;
3. refuses IMPLEMENTED or VERIFIED when source or verification paths are absent;
4. refuses VERIFIED unless a ci:<workflow> receipt label is recorded;
5. exports every active, not-yet-verified row to a machine-readable queue with --queue;
6. blocks strict release mode (--release) while any active feature is not VERIFIED.

The workflow compiles the tool with strict C11 warnings, runs its built-in regression suite, audits the inventory and uploads the generated queue as an artifact. The workflow can run the stricter gate manually before publication or audit a published release afterward. A published-release event is post-publication and cannot undo or prevent publication; the project publishing workflow must invoke --release as a required prerequisite if publication itself is to be blocked.

The tool never executes arbitrary commands from the manifest, silently rewrites project code, or promotes a feature because a README mentions it. Project CI remains responsible for its actual build and domain-specific tests. A ci:<workflow> label is a named evidence pointer, not a remote GitHub API attestation; only enter it after that workflow passes for the implementation revision.

## Non-negotiable rules

- A roadmap row is not implementation evidence.
- A source file without a regression test is not IMPLEMENTED.
- A passing syntax/catalog test does not prove runtime behavior, physical hardware access, service integration or release readiness.
- PARTIAL must name the exact delivered boundary and next missing slice.
- BLOCKED must name the dependency, safety boundary or target platform preventing implementation.
- VERIFIED is revision-specific. A material source change invalidates old verification until the authoritative tests pass again.
- Mathematical proofs, security guarantees and hardware qualification retain their own domain evidence. CI success must never upgrade a theorem, security property or physical-hardware support claim by itself.
- New capabilities added to roadmaps, feature catalogues, public APIs or README claims must be registered in the manifest in the same change.

## Bootstrap status

The initial manifest is a first-pass import of known public maturity boundaries, not a claim that every historical roadmap entry has been enumerated. The repo-inventory-completeness row remains BLOCKED until the full roadmap, feature catalogue, public API, source export and test inventory have been reconciled.

## Commands

    realization-gate --self-test
    realization-gate --audit .realization/features.v1.tsv
    realization-gate --queue .realization/features.v1.tsv realization-queue.tsv
    realization-gate --release .realization/features.v1.tsv

Audit mode reports pending work without disguising it as shipped. Release mode is fail-closed.
