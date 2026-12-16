# NEXT-10 — HopeYouRise Real-Time Combat

## Known / Inferred / Unknown

- **Known:** Reaper owns game-domain semantics and has a C17 implementation-anchor rule. The repository already has CMake/CTest native test targets. The existing game-engine policy intentionally separates Reaper domain policy from host/device authority.
- **Known:** The supplied combat manifesto requires continuous coordinates, timed attack windows, contextual action decisions, defensive movement, environmental geometry, opponent memory and group-aware behavior.
- **Inferred:** A bounded deterministic 2.5D kernel is the safest first executable slice; rendering, animation and platform facilities should remain separate adapters.
- **Unknown:** Native Reaper execution parity for the new policy, target-specific numeric equivalence, performance at the maximum fighter count and the eventual renderer/animation backend.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Select owner, languages and boundary | AGENTS, language profile, game policy and CMake inspected | Re-route physics backend if ownership rules require it | High | Verified |
| 2 | Freeze combat contract and bounds | Q16.16, tick, action phase, handles and capacity rules recorded | Keep first slice smaller than full manifesto | High | Verified |
| 3 | Add public C17 combat API | Header compiles under strict C17 warnings | Keep ABI additive and versioned | High | Verified |
| 4 | Implement fixed-tick state, movement and geometry | Standalone native test proves movement, hit windows and obstacle bounds | Add checked arithmetic if future target bounds grow | High | Verified |
| 5 | Implement agent reaction and short-term memory | Deterministic replay and a repeated-dodge counter-response are covered by native tests | Keep policy deterministic; do not infer intent beyond observations | Medium | Verified |
| 6 | Connect CMake library, CTest and install surface | Library, native regression target, CTest registration and install header are wired; initial GitHub C17 build exposed and the duplicate source tail was removed; rerun for the corrected head is queued | Keep the C17 leaf isolated from unrelated core targets | High | In progress |
| 7 | Add Reaper domain policy source and application contract | `.rpr` policy, application contract and no-effect boundary are committed; Reaper execution remains unverified | Native Reaper conformance may remain unverified without an allowed native runner | Medium | In progress |
| 8 | Harden geometry and lifecycle regression coverage | Strict C17 regression suite plus AddressSanitizer/UndefinedBehaviorSanitizer pass, including repeated-dodge adaptation | Expand tests only for reproducible defects | High | Verified |
| 9 | Record limitations and ownership for rendering/animation/replay | README, application contract and combat v1 specification distinguish implemented, delegated and future work | Avoid implying full 3D or renderer support | High | Verified |
| 10 | Review branch diff and open focused PR | Focused draft PR #913 is open; corrected head is committed; CI rerun is queued and must pass before marking ready | Keep PR draft until native build, project checks and Reaper conformance are resolved | High | In progress |

## Execution note

The native C17 slice and regression suite are committed to the feature branch. The focused executable passes with `-Werror` and with AddressSanitizer/UndefinedBehaviorSanitizer. CMake/CTest target wiring is committed. The first GitHub Native C17 build caught a duplicated post-function fragment in the uploaded source; the fragment was removed in commit `c6006f1`. The corrected-head Native C17 workflow is queued, so CI is not yet verified. Reaper reference-source execution and cross-target parity are not claimed. No Python implementation, test, generator or build step is used.
