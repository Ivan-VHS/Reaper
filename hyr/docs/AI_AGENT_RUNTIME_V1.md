# HYR Agent Runtime v1

**Contract:** `hope-you-rise.ai-runtime/v1`  
**Implementation:** ISO C17, caller-owned storage  
**Owner:** HYR runtime; Reaper owns game policy  
**Status:** native deterministic primitives and conformance tests added; external inference providers remain adapters.

## Scope

This module adds engine-neutral agent primitives without introducing a second ECS, world model, game loop, renderer or scripting runtime. It borrows the existing `HyrHandle` identity and tick model. All operations are bounded by explicit capacities or work budgets; no agent primitive allocates memory, starts threads, opens sockets or calls a model.

| Capability | HYR API | Contract |
|---|---|---|
| Behavior Trees | `hyr_bt_validate`, `hyr_bt_tick` | Flat bounded graph; sequence, selector, inverter, condition and action leaves; cycle and arity checks |
| GOAP | `hyr_goap_plan` | 64-bit fact state, preconditions/add/delete effects, positive action costs, minimum-cost bounded search |
| Utility AI | `hyr_utility_choose` | Caller-computed Q16.16 scores; stable action-ID tie break |
| Agent scheduler | `hyr_ai_schedule` | Round-robin fairness, generation-qualified slots, due-tick gate and per-call decision budget |
| Navigation | `hyr_nav_find_path` | Deterministic four-way A* over a bounded walkability grid |
| LLM/RL bridge | `hyr_ai_admit_proposal` | External candidate admission only: schema, exact tick, actor generation and legal-action allowlist |

## Determinism and authority

- AI selection is a simulation input, never a privileged authority.
- Host-side LLM/RL inference may run asynchronously outside the fixed tick. It submits only a versioned action ID proposal.
- HYR admits a proposal only for the exact actor generation and target tick and only when the action is in the game's legal-action set.
- Missing, stale, malformed or illegal proposals use the caller's deterministic fallback. No free-form text, executable payload, filesystem path, URL or arbitrary tool call enters the simulation.
- Tie breaks are stable. The scheduler is tick-driven, not wall-clock-driven. Navigation uses a fixed neighbour order and row-major cell IDs.
- Reaper remains authoritative for game-specific combat and gameplay policy. HYR evaluates reusable agent structures but does not decide which actions are legal for a particular game.

## Fixed resource ceilings

| Resource | Ceiling |
|---|---:|
| Behavior graph nodes | 64 |
| GOAP actions per plan | 32 |
| GOAP explored states | 256 |
| Utility options per selection | 256 |
| Navigation cells | 4,096 |
| Scheduled agents | 128 |
| External legal actions | 256 |

Callers provide the GOAP and navigation scratch buffers. Output arrays are caller-owned. Functions preflight output capacity and return `HYR_AI_BUFFER_SMALL` without partially writing the result.

## Compatibility patterns borrowed as analogues

HYR exposes the smallest stable seams corresponding to common engine ecosystems rather than importing their code or licenses:

- Godot-style scene/editor and GDExtension boundary: the existing scene command model and host adapter remain canonical.
- Unreal-style behavior trees, utility selection and data-oriented agent scheduling: provided as bounded native C interfaces.
- O3DE-style modular providers: optional SDL2 and image-codec targets are build-time opt-ins.
- Bevy-style composition: agents are caller-owned records and systems, not an opaque object hierarchy.
- Recast-style navigation and crowd libraries: A* is implemented here; richer navmesh baking and ORCA/RVO steering remain future provider capabilities.
- Gymnasium/PettingZoo-style learning: a future adapter may export observations/transitions, but training, Python, model weights and inference are deliberately outside the C17 runtime.

These are architecture analogues, not claims of API, performance or feature parity with the referenced engines.

## Build and verification

Standalone build:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Optional SDL2 presenter and PNG/JPEG/WebP decoding:

```sh
cmake -S hyr -B build/hyr -DBUILD_TESTING=ON \
  -DHYR_ENABLE_SDL2_HOST=ON -DHYR_ENABLE_IMAGE_CODECS=ON
```

The AI fixtures cover BT short-circuit and cycle rejection; minimum-cost GOAP selection and search-budget exhaustion; deterministic utility ties; scheduler cursor behavior; stale external proposals and fallback; A* path reconstruction and bounded work.

Passing these fixtures does not certify LLM quality, RL training, a GPU renderer, a navmesh baker, networking, console deployment or full commercial-game readiness.
