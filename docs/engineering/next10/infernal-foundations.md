# NEXT-10 — Infernal Foundations v1

Updated: 2026-12-13  
Scope: Reaper policy/Repo Fabric and DAK native primitives

| # | Stage / outcome | Reason and dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Freeze ownership and public contracts | Current AGENTS and architecture establish split | Design and task manifests agree | Existing protocol may overlap; reuse RMSP | High | Verified by repository inspection |
| 2 | Add Reaper policy smoke | Policy contracts are now executable | Python unittest discovers the four policies | Interpreter grammar mismatch; simplify functions | High | In progress (committed; CI pending) |
| 3 | Add Reaper policy modules | Offline, crypto, Splinter and power policies are authored | Smoke test passes reference engine | Policy syntax/runtime gaps; narrow contract | Medium | In progress (committed; CI pending) |
| 4 | Add C17 Repo Fabric API | Existing SHA-256 implementation is now a CMake leaf dependency | Digest and callback tests pass | Provider algorithm remains external; CI pending | High | In progress (committed; CI pending) |
| 5 | Add DAK native API tests | Tests define bounded native behavior | CTest builds new target | Build graph may need target-local includes | High | Ready |
| 6 | Implement DAK CRDT and CAS | Depends on API/test shape | Merge and NIST SHA-256 vectors pass | Numeric overflow; reject at boundary | Medium | Predicted |
| 7 | Implement Splinter and Power Governor | Depends on fixed-capacity/API contracts | Debt and telemetry boundary tests pass | Avoid production fault injection and hardware writes | Medium | Predicted |
| 8 | Integrate DAK Reaper policies | Shared policy language, DAK owns OS contracts | Runner validates RPR modules | Runner invocation may be unavailable; leave isolated contract tests | Medium | Predicted |
| 9 | Run CI and full verification | Depends on implementation | Required GitHub Actions checks are green | Remote tests may be queued; inspect actual statuses | Medium | Predicted |
| 10 | Review and deliver PRs | Depends on clean tests and diff | Two reviewable PRs, no main edits | Protect branch, leave merge to owner | High | Predicted |

## Current execution state\n\nThe four Reaper policy modules, smoke test, C17 Repo Fabric API, and native C tests are committed on `feat/phantom-crypto-splinter-power`. CI is the verification gate; test results remain pending until Actions completes. The verifier callback is an explicit provider boundary, not an included asymmetric signature implementation.\n\n## Known / Inferred / Unknown

Known: Reaper has an existing SHA-256 implementation; DAK has RMSP v1, a bounded event journal and host telemetry. DAK CMake uses C11; Reaper CMake uses C17.

Inferred: The four first-slice primitives can remain independent and testable without connecting live network, trusted key storage or hardware register access.

Unknown: Which trusted signature provider will be selected for installed artifacts; which durable storage implementation will back offline operation journals; target PMIC/CPU capabilities and available hardware qualification.

## Reforecast rule

After each completed implementation or CI result, update statuses, record the exact evidence and refill the ten-slot horizon. Do not mark provider- or hardware-dependent stages complete without their provider or target evidence.
