# HYR engine consolidation — portfolio work order v1

**Task:** 2027-01-01-hyr-engine-consolidation  
**Primary owner:** HopeYouRise (HYR C17 runtime)  
**Coordinator:** Reaper  
**Required scope:** all 13 Ivan-VHS repositories

## Outcome

Consolidate the reusable engine runtime and its game-engine research in HopeYouRise while keeping one authority per capability. The work order links distinct supporting contributions from each portfolio repository. It does not authorize copying one project's implementation into another.

## Canonical ownership

- HopeYouRise owns reusable engine runtime, simulation, rendering primitives, animation and engine-native test fixtures.
- Reaper owns deterministic language policies, versioned game-domain contracts and the portfolio/global verification gate.
- Duck owns OS/session/window/input/surface/device providers in user space.
- Potreby owns its authoritative fighting-game match state and content.
- VentuSample owns creative audio, samples, DSP and all audio-device rendering.
- Remaining projects supply target evidence, device-safety boundaries, mathematical or visual review, build receipts and curriculum/production integration.

## 13 repository contributions

| Repository | Task artifact | Acceptance role |
|---|---|---|
| Pytyliki | docs/HYR_CPU_REFERENCE_BENCHMARK_PROFILE_V1.md | Repeatable read-only CPU measurement profile |
| Reaper | docs/HYR_ENGINE_CONSOLIDATION_PORTFOLIO_V1.md and portfolio-work-order.json | Source-policy integration and portfolio orchestration |
| OPlague | docs/HYR_GRAPHICS_DEVICE_EVIDENCE_BOUNDARY_V1.md | Safe graphics-device/driver evidence boundary |
| VentuSample | docs/HYR_GAME_AUDIO_CUE_HANDOFF_V1.md | Semantic cue handoff while audio stays owned by VentuSample |
| DAK / Duck | docs/HYR_HOST_INTEGRATION_RECONCILIATION_V1.md | User-space host transaction and capability boundary |
| Kaskad | docs/07-applied-models/HYR_Q16_16_REPRODUCIBLE_NUMERIC_PROFILE_V1.md | Exact numeric model and property obligations |
| SAM | docs/engineering/HYR_PORTFOLIO_DELIVERY_RECEIPT_V1.md | Delivery receipt and protected-ref reconciliation |
| Kungen | docs/curriculum/hyr-frame-and-timing-literacy-module.md | Learning module for timing and movement observation |
| Potreby | 04-GDD-and-Roadmaps/HYR_READ_ONLY_PRESENTATION_HANDOFF_V2.md | Authoritative game state to read-only engine presentation |
| DIND | integrations/hope-you-rise/hyr-animation-handoff.v1.json | Animation/timebase interchange contract |
| Noi | docs/HYR_CPU_REFERENCE_FRAME_REVIEW_V1.md | Pixel-conformance and visual review workflow |
| Builder-UPT | examples/hope-you-rise-engine.json | Declarative native CMake/CTest build plan |
| HopeYouRise | docs/HYR_ENGINE_PORTFOLIO_DELIVERY_V1.md | Runtime implementation and native test/CI entry point |

## Verification semantics

implemented means the repository-local artifact and task record exist on its default branch. It does not mean an integration test, CI workflow, hardware backend or complete product has passed.

verified requires exact test/check evidence and the observed workflow conclusion. The central portfolio gate must read the same task ID in all 13 remote task records and fetch every declared deliverable path from the default branch.

## Completion

The task remains open until:
1. all 13 repositories have the same task ID in .portfolio/task.json;
2. every local task record points to real repository-relative deliverables;
3. the 13-row work order and all remote files pass tools/portfolio_work_order_gate.py;
4. relevant build/test workflows report their actual result.

Never mark a blocked, missing or unobserved check as complete.
