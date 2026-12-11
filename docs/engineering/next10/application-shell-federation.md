# NEXT-10 — Reaper application shell federation

## Outcome
Add a reusable Reaper shell-policy core and app-owned shell route contracts for Omni, Pomni, LoLo, PePe, Hyper-kinetic Charge, Judo, Reaper Studio Experience, VHS Foundry and MEMENTO; provide a bounded C17 layout helper and regression tests. Native rendering remains a host responsibility.

## Ten-stage horizon

| Stage / outcome | Reason and dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1. Inspect language syntax and existing Studio contracts | Required before selecting APIs | Uses constructs already present in language docs and tests | Runtime limitations; keep contracts pure | High | Verified |
| 2. Register shared shell components and authorization | Common semantics precede app routes | Unit fixtures cover known/unknown components and effect policy | Keep system/kernel operations out of app shell | High | Ready |
| 3. Add nine app-specific page/action contracts | Depends on shared authorization | Every app rejects unknown page/action | Existing domain APIs may need narrower follow-up | High | Ready |
| 4. Add shell conformance fixtures | Detects boundary regressions | Positive and negative assertions for each app | Runtime not available in current runner | Medium | Ready |
| 5. Add C17 responsive layout helper | Supplies bounded geometry to native hosts | Boundary tests for widths, invalid inputs and reduced motion | Host breakpoints may differ; keep outputs data-only | High | Ready |
| 6. Run Reaper parser/reference-runtime checks | Validates actual semantics | CLI reports PASS for new .rpr fixtures | Network unavailable for local clone; report unrun if blocked | Medium | Blocked |
| 7. Run C17 build/test | Validates native geometry | CMake build and CTest pass | Requires C compiler and local source checkout | Medium | Blocked |
| 8. Wire application shells into host manifests | Only after host APIs are inspected | No speculative render API; adapters use versioned routes | Avoid broad host redesign | Medium | Predicted |
| 9. Accessibility and adaptive layout review | Depends on shell host integration | Keyboard, high contrast and reduced motion checks | Needs real screenshots and host build | Low | Predicted |
| 10. Release maturity and parity review | Final gate | Reaper and host evidence recorded separately | Do not upgrade maturity without evidence | High | Predicted |

## Known / Inferred / Unknown

- **Known:** Reaper source uses `.rpr`; its reference runtime remains authoritative; C17 native backend is partial. Existing Reaper Studio policy is a host-independent shell contract. Six starter applications exist under `applications/`.
- **Inferred:** A shared authorization and component catalogue can reduce policy drift while each app keeps its domain-specific routes.
- **Unknown:** Whether every external app host currently imports arbitrary local Reaper modules, and whether its visual renderer can consume these contracts. No native GUI connection is asserted in this increment.

## Verification record

The GitHub API permits branch commits and PR creation. A local Git clone was unavailable in this execution environment because `github.com` DNS could not be resolved; tests must be run in CI or a connected checkout before merge.
