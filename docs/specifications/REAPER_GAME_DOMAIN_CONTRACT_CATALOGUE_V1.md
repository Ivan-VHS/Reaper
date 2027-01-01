> **Authority:** This document describes Reaper-authored game-domain policy/contracts only. HopeYouRise owns the reusable native game engine; Potreby owns the consuming game. Delivery order is governed by RPR-012 and HYR/POT tasks in the [sovereign roadmap](../SOVEREIGN-ROADMAP.md).

# Reaper Game-Domain Contract Catalogue v1

**Contract:** `reaper.game-engine-roadmap/100-v1`  
**Owner:** Reaper  
**Source module:** `backend/game_engine_roadmap_100.rpr`  
**Input:** the supplied `Game_Engine_Roadmap_0_to_100.xlsx`

## Language rule

All game-domain source, policies, validators and orchestration contracts in this track are authored in **Reaper (`.rpr`) only**. Do not add C/C++, Python, Rust, C#, shader-language or scripting-language implementations of the game logic to this track. Reaper owns the canonical domain model, validation, deterministic policy, task ordering and conformance contracts.

A Reaper source file cannot itself create a window, access a GPU/audio device, open sockets, perform durable writes or execute a process unless an explicitly versioned and trusted host adapter provides that mechanism. The mechanism boundary is not a second source-language implementation: it is an external capability with a Reaper contract, resource bounds and target-specific tests.

## Scope and record count

The source workbook contains **101 records**, `ENG-000` through `ENG-100` (the inclusive 0–100 range). The Reaper module preserves the stage ID, percentage, title, category, predecessor, acceptance criterion and original source status, then adds a stable Reaper domain key, mechanism owner and evidence-based maturity.

The original status column is retained as source metadata only. In particular, a source status of `Готово` does not prove that a corresponding game-engine mechanism exists in Reaper.

## Ownership

| Owner | Responsibility |
|---|---|
| `reaper` | `.rpr` domain contracts, catalog, deterministic rules, validation, diagnostics and conformance fixtures |
| `pytyliki` | Qualified native mechanisms that require CPU/GPU acceleration, real-time memory/scheduling, device access or other low-level execution |
| `platform-host` | OS window/input, audio devices, file durability, sockets, process creation, install/release and platform services |

Every public game operation must declare the effect and capability it requires. A catalog entry is not an executable permission.

## Evidence-based maturity

| State | Meaning |
|---|---|
| `specified` | A Reaper domain contract already exists. It does **not** mean the engine mechanism is implemented. |
| `delegated` | The mechanism belongs to Pytyliki or a trusted platform host and still needs implementation and target qualification. |
| `reference_policy` | Only a read-only policy/recommendation exists; no system setting is applied. |
| `partial` | A restricted declarative contract exists; it does not perform the host action. |
| `planned` | The existing Reaper game-domain contracts do not yet cover this exact requirement. |

Current mapping of the 101 roadmap records: **31 specified**, **41 delegated**, **3 reference-policy**, **24 planned**, **2 partial**. The two partial records are ENG-040 (fixed-point 2D OBB solver implemented; broader 2D/3D coverage remains) and ENG-042 (OBB SAT narrow phase implemented; other shapes and CCD remain). These are contract-maturity counts, not a game-engine completion percentage. These are contract-maturity counts, not a game-engine completion percentage.

## Domain mapping

- **Core/build:** Reaper runtime foundation, resource lifetime and diagnostics contracts. The new source layer removes the previous native-build-language assumption.
- **Platform/input:** Reaper input timeline and fixed-tick policy; actual OS and controller polling remains a platform-host adapter.
- **Math/ECS:** Reaper world identity, entity/component contracts and deterministic scheduling; low-level memory/layout mechanisms require qualification.
- **Rendering:** Reaper render-intent and resource contracts; GPU command submission and presentation are delegated.
- **Physics/combat:** Reaper owns collision/step semantics and acceptance criteria; Reaper now has a fixed-point OBB solver with deterministic source-level fixtures; broad-phase, more shape types, CCD, 3D and target lockstep qualification remain open.
- **Animation:** Reaper owns graph/state and frame-event semantics; GPU skinning and presentation require a qualified mechanism.
- **Audio:** Reaper owns graph, event and routing contracts; real-time device callbacks and codecs are delegated.
- **Assets/UI:** Reaper owns resource and presentation policy; durable storage, native UI and OS dialogs require host adapters.
- **Netcode/scripting:** Reaper owns replay, input and sandbox policies; authenticated transport and matchmaking require a trusted network host.
- **Optimization/release:** Reaper owns metrics and read-only recommendations; profiling instrumentation, crash collection and release publishing require evidence and host tooling.

## Verification

The Reaper module exposes:
- `game_engine_roadmap_100_catalog()`
- `game_engine_roadmap_100_find_in(rows, code)`
- `game_engine_roadmap_100_validate_catalog(rows)`
- `game_engine_roadmap_100_count_maturity(rows, maturity)`
- `game_engine_roadmap_100_validate()`

The Reaper source fixture is `tests/game_engine_roadmap_100.rpr`. The executable pure-logic layer is `backend/game_engine_logic.rpr`, with a second fixture at `tests/game_engine_logic.rpr`. It adds bounded Reaper algorithms for fixed-step timing, 2D collision tests, motion suffix recognition, hit priority/hitstop, animation-frame advancement, render/audio intent validation, replay ordering, rollback policy, snapshot envelopes, script quotas, AI admission, achievements and telemetry. Run it with the repository's existing Reaper reference runner in tree-walk and VM modes; the business logic and fixture remain Reaper source. The fixture checks the 101-record index, stable endpoints, lookup, maturity counts and fail-closed duplicate detection. It does not prove GPU/audio/physics/network mechanisms or full native backend parity.

## Next implementation gates

1. Implement the missing Reaper `.rpr` domain modules and deterministic algorithms for the planned requirements.
2. Add positive, negative, boundary and deterministic replay fixtures for each module.
3. Define versioned adapter contracts for OS input, memory, rendering, audio, storage and network.
4. Qualify each delegated mechanism on its target; reject claims based only on a catalog entry or mock adapter.
5. Advance maturity only when source, tests and target evidence are present.
