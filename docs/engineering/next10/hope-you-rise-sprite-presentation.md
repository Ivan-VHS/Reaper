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
| 3 | Add regression tests and CMake target | Nine focused native scenarios cover timing, event atomicity, loop overflow, drawing, alpha, ordering, clipping and invalid buffers | Strict C17 and UBSan focused runs pass locally against an API-compatible combat header fixture; root CMake is blocked before HYR by pre-existing lexer/lower/harw/ir errors | High | Focused tests passed; root target pending |
| 4 | Implement atomic tick-based clip player | Event preflight; undersized buffer leaves player and output unchanged; overflow cannot mutate the player | Nine focused tests pass under strict C17 and UBSan | High | Focused verification passed |
| 5 | Implement nearest-neighbour atlas renderer | Camera, pivot, zoom, tint, flips, clipping and stable draw order | Nine focused tests pass under strict C17 and UBSan; ASan runtime unavailable in local container | High | Focused verification passed |
| 6 | Harden malformed buffers and fighter snapshots | Atlas/surface pitch, byte capacity, dimensions, handles, duplicate slots and loop counter overflow are rejected | Negative tests and UBSan pass; full repo build stopped before new target due unrelated source errors | High | Focused verification passed |
| 7 | Add Reaper combat-to-motion policy | .rpr maps health, stun, posture and combat action to named motions | Keep unsupported actions explicit; no silent fallback | Medium | Implemented / Reaper execution not verified |
| 8 | Reconcile app contract, docs and install surface | README, application contract, docs index and CMake install agree with source | Documentation checks pass; no GPU, decoding or skeletal support is claimed | High | Implemented |
| 9 | Run exact-head verification | Strict C17 and UBSan focused tests pass locally; Markdown and several policy/security scans pass; full CI fails on existing repository lexer/lower/harw/ir issues, unformatted root TOMLs, privacy regression and a Windows CTest config issue; Reaper runtime conformance remains unverified | ASan runtime unavailable locally; don't mask baseline failures | Medium | Partial; CI blockers documented |
| 10 | Review and integrate stacked branch | CI green and review findings resolved before integration into combat branch | Preserve PR #913 dependency; do not merge to main or bypass protection | Medium | Pending |

## Execution note

The public C17 presentation header, source, nine-scenario native regression suite and CMake registration are committed on feature/hope-you-rise-sprite-presentation-v1, based on feat/hope-you-rise-realtime-combat. Reaper policy, application contract, README, documentation index, specification and plans are committed too. Exact source/test files pass a strict C17 compile with -Werror and a UBSan run locally using an API-compatible combat-header fixture. ASan could not run because the local runtime could not reserve shadow memory. GitHub's full native build is blocked by pre-existing compilation errors in lexer.c, lower.c, harw.c and ir.c before the HYR presentation target is reached. The changed-file workflow fails earlier because Taplo detects pre-existing formatting differences in pyproject.toml and kontexa/pyproject.toml, not because of changed TOML. Other existing privacy/fuzz Python tests and the Windows CTest invocation also fail. Reaper .rpr runtime conformance and cross-target parity remain unverified. PR #914 remains a stacked draft until these upstream repository-wide blockers are addressed.
