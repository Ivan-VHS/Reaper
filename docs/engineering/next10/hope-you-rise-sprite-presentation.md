# NEXT-10 — HopeYouRise Sprite and Animation Presentation

## Known / Inferred / Unknown

- **Known:** Reaper PR #913 provides a C17 combat API and HyrCombatFighterView; its contract explicitly leaves rendering and animation open.
- **Known:** Reaper owns game-domain and combat-to-motion policy. C17 is the required native implementation anchor. Pytyliki owns bounded device providers; DAK owns OS/window/device lifecycle; VentuSample owns audio/DSP.
- **Known:** The prior standalone hyr/ experiment is a separate 2D rectangle-renderer branch. This task is stacked on the current combat API and does not duplicate that world model.
- **Inferred:** A CPU ARGB8888 sprite path is the smallest useful presentation increment that can be tested without pretending a GPU provider exists.
- **Unknown:** Full root CMake/CTest result on the final head, Reaper .rpr runtime conformance, cross-compiler numeric parity, actual asset-decoder integration and measured frame-time limits.
- **Unknown:** Ponble executable source is not available through the connected GitHub account; the Reaper adaptation record identifies Ponble as metadata-only. No Ponble runtime behavior is assumed.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect combat API, branch and ownership | Read AGENTS, combat header, PR #913, CMake and presentation gaps | Keep branch stacked on combat API, not the older standalone world | High | Verified |
| 2 | Define public presentation ABI and bounds | Fixed-size caller-owned atlas, clip, player, event, fighter snapshot and surface types | Preserve combat ABI; reject malformed descriptors | High | Verified |
| 3 | Add regression tests and CMake target | Positive, negative, capacity, deterministic event, render and ordering tests are registered | Check expected outputs against straight-alpha ARGB8888 math | High | In progress |
| 4 | Implement atomic tick-based clip player | Event preflight; undersized buffer leaves player and output unchanged | Bound advance to 4096 ticks and reject counter overflow | High | Implemented / not yet verified |
| 5 | Implement nearest-neighbour atlas renderer | Camera, pivot, zoom, tint, flips, clipping and stable draw order | Validate every input before clearing target; reject aliasing | High | Implemented / not yet verified |
| 6 | Harden malformed buffers and fighter snapshots | Atlas/surface pitch, byte capacity, dimensions, handles and duplicate slots rejected | Use size/uintptr overflow checks and bounded pixel counts | High | Implemented / not yet verified |
| 7 | Add Reaper combat-to-motion policy | .rpr maps health, stun, posture and combat action to named motions | Keep unsupported actions explicit; no silent fallback | Medium | Implemented / Reaper execution not verified |
| 8 | Reconcile app contract, docs and install surface | README, application contract, docs index and CMake install agree with source | Do not imply GPU, decoding or skeletal animation support | High | In progress |
| 9 | Run exact-head verification | Strict C17, focused CTest, ASan/UBSan, root CI and Reaper source checks | Report each configuration separately; root suite may expose baseline failures | Medium | Pending |
| 10 | Review and integrate stacked branch | CI green and review findings resolved before integration into combat branch | Preserve PR #913 dependency; do not merge to main or bypass protection | Medium | Pending |

## Execution note

The public C17 presentation header, source, native regression suite and CMake registration have been added on feature/hope-you-rise-sprite-presentation-v1, based on feat/hope-you-rise-realtime-combat. The Reaper policy and documentation updates are being reconciled in the same branch. Verification remains pending until the exact head runs through the native workflow.
