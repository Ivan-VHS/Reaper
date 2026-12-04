# Ivan-VHS Ecosystem Coordination v1

This document defines a practical coordination contract for this repository and the Ivan-VHS projects it interoperates with. It is an engineering guide, not a claim that cross-repository integration, release automation, hardware execution, external adoption, or commercial success already exists.

## Operating principles

- Improve shipped capability, clarity, reliability, maintainability, usability and release readiness; do not inflate scope, prices, metrics or maturity labels.
- Treat each repository's canonical specification, source tree, schemas, tests and release artifacts as its own authority. Shared branding does not merge ownership.
- Prefer complete, coherent changes: implementation, tests, documentation, configuration, migration notes and evidence should land together when they belong to one feature.
- Integrate through versioned interfaces, pinned source revisions and explicit compatibility checks. Never rely on a floating branch or undocumented behavior.
- Automate repeatable checks and safe maintenance. Automation must be bounded, observable, permission-minimal, idempotent where possible, and stoppable.
- A plan, catalog, mock, policy contract or simulator is not a production implementation. Label the exact shipped and verified slice.
- Keep local-first behavior and user control. No hidden telemetry, privileged host mutation, destructive operation or release publication without a reviewed authorization path.

## Coordination map

| Repository | Owns | Integration evidence required |
|---|---|---|
| Reaper | Language semantics, conformance, compiler/runtime contracts and Reaper-authored system policy | Versioned semantic/API contract, conformance cases, backend-specific parity report |
| Pytyliki | Native processor/system inspection, bounded measurement and low-level verification utilities | Reproducible command, host/platform limits, structured output and test evidence |
| OPlague | Read-only device/package inspection, provenance and candidate matching | Sanitized fixture, parser/resource bounds, source attribution; no compatibility certification by ID match |
| VentuSample | Offline audio/DSP engine, deterministic generation and desktop integration | Seed/config, sample format, numerical bounds, deterministic regression fixture and export validation |
| DAK | OS integration, boot/release assembly, host desktop and cross-project federation | Pinned dependency commits, build/test matrix, QEMU evidence distinct from hardware qualification |
| Kaskad | Mathematical definitions, claim registry, proofs and computational evidence | Stable claim IDs, assumptions, exact implementation revision and clear proof-vs-test status |

## Cross-repository change protocol

1. Identify the owning repository and canonical contract before editing.
2. Record the dependency direction and exact version/commit in the integration manifest.
3. Make the smallest complete change that materially improves a real user or maintainer workflow.
4. Add regression tests for behavior and negative/boundary cases; test the failure path where practical.
5. Update the owning specification and downstream consumer documentation in the same coordinated change.
6. Run the repository's documented verification entry point on a clean checkout; record exact commands and outcomes.
7. Open linked PRs with a shared coordination label or reference, and merge only after dependent contracts are compatible.
8. After merge, update pins, regenerate derived artifacts, and verify the integrated state—not merely each repository in isolation.

## Release and maturity gates

A release candidate is ready only when:
- version and changelog are consistent with the shipped source;
- required CI and platform checks pass for the exact commit;
- installation/build instructions work from a clean checkout or clean environment;
- schemas, public APIs and migration notes are included for breaking changes;
- generated artifacts have reproducible provenance and checksums where applicable;
- security, licensing, attribution and user-data boundaries are reviewed;
- known limitations and unsupported hardware/platform paths are stated;
- release assets are tested and their contents match the declared scope.

Do not mark a release, publish binaries, or claim production readiness solely because a workflow file or release checklist exists.

## Automation and self-improvement

Automation may open focused maintenance PRs, update generated indexes, validate manifests, run tests, collect non-sensitive diagnostics and propose dependency upgrades. It must not auto-merge changes that alter semantics, ABI, permissions, firmware/device behavior, scientific claims or release artifacts.

For each recurring automation, specify: trigger, scope, allowed writes, required checks, logs/evidence, failure behavior, rollback and owner. A self-improvement loop is complete only when an observed friction point leads to a tested change and a measurable or explicitly qualitative acceptance criterion.

## Value, collaboration and sustainability

Make projects easier to adopt and maintain through reliable onboarding, stable interfaces, useful examples, accessible documentation, distributable builds, contributor pathways and clear licensing. Treat revenue, adoption, external recognition and ecosystem growth as outcomes to earn and measure—not as status labels or fabricated forecasts.

**Coordination is successful when independently owned repositories compose through verified contracts and produce a more useful, dependable system than they do alone.**
