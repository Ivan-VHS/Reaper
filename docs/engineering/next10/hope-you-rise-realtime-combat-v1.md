# NEXT-10 — HopeYouRise real-time combat v1

## Known / Inferred / Unknown

**Known**
- Reaper owns game-domain policy and command contracts.
- Existing Game Forge delegates target-specific physics/render/audio mechanisms to Pytyliki or a trusted platform host.
- Reaper requires a meaningful C17 implementation anchor for executable-source changes.
- The user explicitly forbids Python for this task.

**Inferred**
- The first useful vertical slice is deterministic online action selection, attack-window timing and trusted-contact adjudication.
- A later physics adapter can feed continuous sensor frames and confirmed collision events into the Reaper policy.

**Unknown**
- Which Pytyliki target backend and numeric profile will be selected for the complete physics solver.
- The final DAK/platform host interface and its contact-receipt authentication mechanism.
- Production tick budget and maximum simultaneous combatants.

## Ten-stage forecast

| # | Outcome / acceptance gate | Dependency | Risk / contingency | Confidence | State |
|---:|---|---|---|---|---|
| 1 | Inspect ownership, game contracts, source languages and build/test layout | None | Stop before writing if ownership conflicts | High | Verified |
| 2 | Freeze the first-slice API, numeric bounds and failure rules | 1 | Keep physics execution outside Reaper | High | Verified |
| 3 | Implement bounded C17 decision, memory, timing and contact core | 2 | Keep arithmetic bounded and allocation-free | High | Verified |
| 4 | Add Reaper .rpr profile/intent/contact validators | 2 | Use existing grammar only | High | Source implemented; runtime unverified |
| 5 | Add C17 positive, negative, boundary and deterministic replay tests | 3 | Avoid Python test harnesses | High | Verified |
| 6 | Wire the independent native library and CTest target | 3, 5 | Preserve unrelated CMake targets | High | Verified |
| 7 | Build and run focused C17 tests on the branch | 6 | Python discovery disabled; run only the combat CTest | High | Verified — [GitHub Actions run](https://github.com/Ivan-VHS/Reaper/actions/runs/49736010314) |
| 8 | Review source/docs/manifest for ownership and capability consistency | 3–7 | Do not claim physics or adapter authentication | High | Verified |
| 9 | Open a focused PR; capture exact commit and CI evidence | 8 | Keep main unchanged; do not trigger unrelated Python workflows | Medium | Not opened — branch remains isolated |
| 10 | Publish the Reaper↔Pytyliki interface handoff and refresh roadmap | 9 | Requires Pytyliki/host follow-up | Medium | Predicted |

## Execution notes

- No Python source or tests were added or executed. The isolated workflow disables Python discovery with `CMAKE_DISABLE_FIND_PACKAGE_Python3=TRUE`.
- The C17 module adjudicates combat policy and verified contact outcomes; it does not implement collision detection or authenticate a physics adapter.
- The .rpr validators are source artifacts. They are not considered runtime-verified until a Reaper-native execution harness runs them.
