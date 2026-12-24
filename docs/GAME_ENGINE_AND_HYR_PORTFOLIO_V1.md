# Game Engine & HopeYouRise Portfolio v1

**Contract:** ivhs.game-engine-portfolio/1  
**Status:** consolidation of existing implementation, policy and roadmap evidence. This is not a claim that the full 0–100 engine is finished.

## 1. Product and runtime names

- **HopeYouRise** is the game product.
- **HYR** is its standalone C17 game-engine runtime.
- **Reaper** is the programming language, compiler/toolchain and owner of Reaper-native game policies, validators, deterministic combat decisions and versioned game-domain contracts.
- **DAK** is the operating system and host/platform owner. It owns platform services, session authority, device access and user-space presentation providers.
- **Potreby** is a separate fighting-game product. It reuses selected HYR technology through a bounded adapter; it is not another name for HopeYouRise.

A game product, reusable runtime, language policy and OS host are different ownership layers.

## 2. Canonical ownership

| Area | Owner | Responsibility |
|---|---|---|
| HYR world, entity lifecycle, fixed-step clock, AABB candidate query, state hash and software fallback renderer | HYR | Standalone C17 runtime in the hyr/ directory |
| HopeYouRise combat rules, attack/cancel windows, action admission and game-domain policy | Reaper | .rpr contracts and tested policy libraries |
| Sprite/animation presentation policy and render intent | Reaper + HYR presentation boundary | Deterministic clips, atlas descriptors, render packets and validation |
| Window, clock source, controller/device input, output surfaces, session and capability checks | DAK host services | Versioned user-space adapters |
| Privileged scheduling, memory, process and device mechanisms | DAK native/kernel mechanisms | Explicitly authorized host providers only |
| Potreby match state and game-specific combat resolution | Potreby / DAK project | Potreby owns the authoritative match state; HYR is a clock/render projection |

No Reaper policy or render packet is itself a device permission. The host independently validates capabilities, generations, bounds and lifecycle.

## 3. Existing Reaper implementation

The following work is already present on Reaper main; do not recreate it as parallel modules:

- hyr/ — independently buildable C17 static library with src/hyr.c, src/render.c, public headers and tests/test_hyr.c.
- stdlib/hope_you_rise.rpr — Reaper-native engine descriptors, deterministic math, scene/resource descriptors and render packets.
- hyr/backend/hope_you_rise.rpr — Reaper policy adapter for HYR.
- applications/hope_you_rise/combat_policy.rpr — HopeYouRise domain/combat policy.
- games/hope_you_rise/fighter_core.rpr and presentation.rpr — deterministic fighter and presentation contracts.
- docs/HOPE_YOU_RISE_*.md, docs/HYR_ENGINE_V1.md and docs/HYR_ECOSYSTEM_ADAPTERS_V1.md — integration, presentation, combat, delivery and ecosystem contracts.
- examples/hope_you_rise_minimal.rpr and examples/hope_you_rise_pipeline.rpr — contract examples.
- Root CMakeLists.txt adds hyr/ as an independently buildable engine target.

HopeYouRise Fighter v1 is already merged as [Reaper PR #916](https://github.com/Ivan-VHS/Reaper/pull/916). This confirms that the deterministic combat-policy and widescreen presentation slice is in the repository. It does not prove that all host, GPU or game-release providers are complete.

## 4. HYR implementation boundary

Current runtime evidence supports:

- C17 static library and standalone CMake build;
- caller-owned, bounded world/entity state;
- fixed-step advancement and canonical deterministic state digest;
- AABB broad-phase candidate queries;
- bounded software rectangle fallback renderer;
- Reaper-side combat and sprite-presentation policy contracts.

Separate implementation/qualification gates remain:

- full collision response/physics solver (AABB candidates are not contact confirmation);
- decoded texture/asset streaming and complete production sprite content;
- native GPU device, swapchain, shader, window and surface providers;
- full scene/save editor and production import/cooking tools;
- authenticated online transport and qualified rollback networking;
- target-specific performance and release qualification.

The blueprint describes future 2D, 2.5D and 3D paths. The present HYR C17 runtime must not be advertised as a complete universal 2D/2.5D/3D renderer or physics engine. 3D projection, PBR, advanced camera and 3D physics remain roadmap work until implementation, tests and host evidence exist.

## 5. Consolidated engine roadmap: 0–100

The source blueprints and Reaper_Game_Engine_Roadmap_0_to_100.xlsx are planning inputs. The stages below are a dependency order, not a completion percentage.

| Stage | Scope | Required evidence |
|---|---|---|
| 0–10 | Platform boundary, clock, bounded memory, fixed-point math, build and diagnostics | C17 build, resource-limit and deterministic-clock tests |
| 11–20 | World/entity lifecycle, ECS/scene ownership, serialization and resource identities | Generation/stale-handle, schema and bounds tests |
| 21–30 | Keyboard/controller adapters, action mapping, input buffer and command sequencing | Provider conformance and ordering boundary tests |
| 31–40 | 2D software/sprite rendering, render packets, then qualified 2.5D/3D backends | Golden-image, renderer/provider and frame-time tests |
| 41–50 | Orthographic/rail/perspective camera rigs and camera event policy | Camera bounds, determinism and visual regression tests |
| 51–60 | Broad/narrow phase, push/hurt/hit geometry and response solver | Independent collision fixtures; never damage from broad-phase candidates alone |
| 61–70 | Animation clips, frame data, combat states, hitstop and event timing | Tick-accurate transition and replay-parity tests |
| 71–80 | Bounded CPU policy, navigation and adaptive decision models | Deterministic AI fixtures and bounded-compute tests |
| 81–90 | Game UI, localization, effects and presentation polish | Accessibility, layout and visual regression tests |
| 91–100 | Authoring tools, replay, netcode providers, headless tests, packaging and release | CI, soak tests, replay reproducibility and target-specific evidence |

Use the dedicated roadmap and 2D/2.5D/3D blueprint for the detailed task breakdown. The 100-tool game-development catalog is comparative research, not an instruction to import every external framework or dependency.

## 6. Cross-project integration

### Reaper → HYR
Reaper supplies versioned domain contracts and deterministic policy. HYR exposes bounded runtime operations and render intent. A policy result is an input to the runtime, not a privileged effect.

### DAK → HYR
DAK supplies host clock, ordered input, session/capability validation, window/surface lifecycle and presentation callback through a user-space boundary. HYR is not linked into the DAK kernel and does not poll hardware or create windows itself.

### Potreby → HYR
Potreby uses a pinned HYR integration for its fixed-step clock and synchronized presentation/world projection. Potreby's match/combat state remains authoritative. HYR broad-phase pairs are diagnostic candidates only; they do not apply damage or replace Potreby's hitbox/hurtbox rules. A Reaper policy may choose CPU intent, but the action still enters Potreby's normal input and combat path.

## 7. Build and verification

Standalone HYR:

~~~sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
~~~

The integrated Reaper validation suites and HopeYouRise Fighter v1 test are separate gates. Run the focused test from the Reaper repository root:

~~~sh
python -m unittest tests.test_hope_you_rise_fighter -v
~~~

A passing policy test does not establish a native GPU/window backend, complete renderer, online play or shipped game.

## 8. Integration rules

1. Keep HYR deterministic, bounded and buildable without Reaper or DAK.
2. Keep game-domain decisions and contracts in Reaper; native mechanisms remain in their owning runtime/host.
3. Treat Potreby and HopeYouRise as separate games with separate authoritative match states.
4. Use versioned ABI/schema contracts, caller-owned buffers, explicit limits and stale-generation checks.
5. Do not promote design documents, roadmap rows, mocks or catalogs to implemented status without code and reproducible test evidence.
6. Keep audio engines and audio production modules outside Reaper, DAK, Potreby and HYR. No audio runtime module is added by this consolidation.
7. Keep imported code/assets subject to provenance and compatible-license review.

## 9. Canonical source map

- hyr/ — standalone HYR C17 runtime.
- stdlib/hope_you_rise.rpr and hyr/backend/hope_you_rise.rpr — Reaper descriptors and adapter.
- games/hope_you_rise/ and applications/hope_you_rise/ — combat and presentation policy.
- docs/HYR_ENGINE_V1.md, docs/HOPE_YOU_RISE_REAPER_INTEGRATION_V1.md and docs/HYR_ECOSYSTEM_ADAPTERS_V1.md — ownership/adapter boundaries.
- docs/REAPER_GAME_ENGINE_ROADMAP_100_V1.md — language-owned engine policy roadmap.
- [DAK game runtime and HYR host integration](https://github.com/Ivan-VHS/DAK/tree/main/docs).
- [Potreby game source and engine roadmaps](https://github.com/Ivan-VHS/Potreby/tree/main/04-GDD-and-Roadmaps).
