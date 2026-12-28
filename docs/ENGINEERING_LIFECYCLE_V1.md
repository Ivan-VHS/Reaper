# Engineering lifecycle and trust contracts v1

**Owner:** Reaper platform  
**Implementation:** `reaper/operations/lifecycle_metrics.v1.rpr`  
**Conformance:** `tests/lifecycle_metrics.v1.rpr`  
**Execution:** Reaper reference runtime and bytecode VM

## Scope

This module provides pure, deterministic policy functions used by build and release tooling, telemetry adapters, issue intake and project-site publication. It does not perform Git, HTTP, filesystem, email, issue-tracker or telemetry uploads. Those effects stay in separately permissioned host adapters.

The contracts cover:

- Loss coefficients and rates as integer basis points; nearest-rank percentiles for bounded latency samples.
- Bounded retry decisions that require transient failures and idempotent operations.
- Correlation-ID shape checks for trace, span and event records.
- Explicit opt-in for anonymous aggregate telemetry, with purpose declaration, opt-out precedence and retention ceilings.
- User-requested crash-report exports only after redaction, without memory dumps and within a byte ceiling.
- Developer feedback submission with separate consent for contact details and log attachments.
- Bug-reproduction readiness using project version, reproduction steps, expected/actual results and a size-limited minimal fixture.
- Release readiness requiring every required check to pass, no pending or failed checks, verified artifact digest and signature, and policy approval.
- Project-site publication after build, link, accessibility, license and security checks.

## Privacy model

No policy authorizes covert user tracking, keylogging, screen capture, content capture or background collection. Telemetry is permitted only when the user has opted in to a declared purpose and the adapter sends anonymous aggregate counters within the configured retention period. Opt-out always overrides opt-in.

Crash-report policy is an export preflight, not a capture or upload implementation. Raw memory dumps are excluded by this baseline. A host adapter must still redact secrets and sensitive paths, show the exact report to the user, and perform the upload only after a direct user action.

## Reaper language and packaging

The functions are authored in `.rpr`, loaded as a normal Reaper module and included in the package data. CI checks the source and test program, then executes the same assertions on both the reference runtime and bytecode VM. This extends the language's reusable standard-library surface without inventing new grammar or pretending that the reference runtime is a native compiler.

## Domain ownership

The shared rules are adapted at domain boundaries:

- Pytyliki: bounded native telemetry counters and queue/buffer budgets.
- DAK: Duck OS session privacy and diagnostic export.
- VentuSample: offline audio render quality and pack-release checks.
- Potreby: deterministic game simulation, replay parity and aggregate match analytics.
- OPlague: read-only device evidence quality, inspection confidence and user-requested redacted export.
- Kaskad: computational reproducibility and the separation of finite computation from proof.
- SAM: aggregate delivery health and safe merge eligibility; no branch-protection bypass.
- Kungen: learning-progress privacy and handbook publication checks.
- DIND: render state transitions, output verification and redacted diagnostic export.

## Deliberately outside this module

Actual GitHub operations, issue creation, deploys, signing-key custody, certificate issuance, cloud storage, data deletion, payment/subscription processing and telemetry transport require concrete host services and credentials. They are not simulated by Reaper functions. Existing repository build/release pipelines remain the authoritative build and artifact producers; these contracts are gates and evidence checks, not substitutes for those implementations.
