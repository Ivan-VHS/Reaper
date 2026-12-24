# HopeYouRise — Architecture & Repository Organization Standard

> **Project:** HopeYouRise / HYR  
> **Owner split:** HYR runtime + Reaper game policy + DAK host services  
> **Document:** Architecture & Repository Organization Standard  
> **Version:** 1.0  
> **Status:** proposed consolidation of existing contracts; not a claim that every planned subsystem is implemented  
> **Source adaptation:** Potreby Repository Architecture 2.0  
> **Primary invariant:** one authoritative owner for every state transition, resource, effect and versioned contract.

---

## 0. Purpose and scope

This standard adapts the engineering discipline of Potreby to the actual HopeYouRise architecture already represented in Reaper. It does **not** copy Potreby's 2D-only engine layout or move all game systems into one runtime. HopeYouRise is an engine/game workstream with a standalone HYR runtime, Reaper-owned game policy and presentation rules, and explicit host integration boundaries.

The existing repository establishes these facts:

- `hyr/` is an independently buildable C17 engine runtime. Its owned surface includes world/entity lifecycle, fixed-step world advancement, AABB collision-candidate queries, a software-rendering fallback and canonical world-state hashing.
- Reaper owns game-facing decisions and contracts: combat actions, attack/cancel policy, contact adjudication, presentation policy, animation selection, diagnostics and orchestration.
- The native C17 combat and presentation libraries are separately bounded leaves with their own public headers and tests.
- DAK is the host boundary for monotonic time, normalized input, session services, output surfaces and presentation. Game code does not run in the DAK kernel.
- VentuSample remains the separate audio/DSP owner. HopeYouRise may consume approved audio events or content packs through an explicit provider; it must not grow a second audio engine.
- Reaper `.rpr` policy sources are checked through the reference runtime and bytecode VM. Those checks do not prove native GPU, device, window or platform integration.

This document consolidates repository organization, source-of-truth rules, module ownership, deterministic timing, combat, rendering, assets, replay, testing, CI, delivery and change review. It adds a Reaper-native policy contract in `applications/hope_you_rise/architecture_policy.rpr` and a matching bounded C17 validation leaf. The two surfaces enforce the same ownership, event-flow, fixed-tick and replay-scope boundaries.

### 0.1. Confirmed behavior vs open work

| Area | Current evidence in the repository | Boundary that remains open |
|---|---|---|
| HYR world runtime | Standalone C17 library, bounded entity lifecycle, fixed-step update, AABB candidate query and state hash | General rigid-body response, navigation and full physics solver |
| Combat | Reaper policy plus native C17 combat leaf; fixed-tick attack timing, movement, contact policy, bounded decisions and regression tests | Authenticated contact provenance is still a host-adapter obligation; cross-target bit-identical behavior is not established |
| Presentation | Reaper presentation policy and native CPU sprite/clip renderer | Native GPU, window/swapchain, texture decoding and platform presentation |
| Graphics math | Reaper-native vector/matrix/camera/projection and render-intent contracts | A contract or draw packet is not a GPU submission |
| Asset delivery | Versioned package/chunk descriptors, dependency/budget checks and deterministic stream ordering | Complete production asset cooker and end-to-end streaming provider |
| Replay | Deterministic seed/input/revision envelope and state-hash diagnostics | Persistent replay writer/reader, compatibility migration and full recovery workflow |
| Host | DAK integration contracts | Qualified physical input, clock, process/session, window and display providers |
| Audio | Ownership assigned to VentuSample; content/provider boundary documented | Integrated runtime playback provider |

A source file, manifest, policy descriptor, passing parser test or roadmap entry is not proof that a native provider exists. Every status in this document must remain tied to implementation and tests.

### 0.2. Requirements language

- **MUST** — required for correctness, safety, compatibility or deterministic state.
- **SHOULD** — the default engineering approach; deviations require a recorded reason.
- **MAY** — optional when the owning subsystem has a real consumer.
- **MUST NOT** — prohibited architecture or process behavior.
- **TBD** — unresolved value that must not be turned into an undocumented constant.

---

## 1. Architectural position

### 1.1. Bounded owners, not a universal monolith

Potreby's useful principle is one clear source of truth per concern. For HopeYouRise, this means a small number of independently testable owners connected through explicit contracts—not copying HYR into Reaper or moving platform/audio responsibilities into the game policy layer.

The principal ownership layers are:

1. **HYR runtime** — authoritative world state, entity lifecycle, fixed-tick advancement, bounded spatial queries and software-rendering primitives.
2. **Reaper policy** — gameplay decisions, combat rules, action admission, interpretation of trusted contact evidence, animation/presentation policy and versioned application contracts.
3. **DAK host** — wall-clock measurement, input devices, session lifecycle, window/surface ownership, device/presentation services and capability enforcement.
4. **VentuSample audio** — sound generation, DSP, audio assets and playback runtime behind an explicit interface.
5. **Build, data and evidence tools** — schema validation, package validation, replay comparison, tests, CI and release reporting.

The dependency direction is contract-driven. A lower-level runtime must not reach upward into Reaper policy or call the host operating system directly. Presentation and audio observe decisions; they do not adjudicate hits or change world state.

### 1.2. Canonical sources of truth

| Concern | Authoritative owner/source | Must not be replaced by |
|---|---|---|
| World/entity state and fixed tick | HYR C17 runtime and its tests | Reaper render data, wall-clock timers or animation frames |
| Combat decisions and move policy | Reaper `.rpr` contracts plus native combat leaf | Sprite animation, renderer, audio or untrusted collision claims |
| Contact candidates | HYR spatial query output | A visual overlap or an animation event |
| Contact trust/provenance | DAK/native adapter contract, checked before policy use | A caller-supplied boolean claiming a hit is trusted |
| Animation timing and action-to-motion mapping | Reaper presentation policy and versioned clip contract | Combat state mutation from renderer code |
| Software rasterization | HYR renderer / qualified CPU implementation | Camera or HUD code changing simulation state |
| Native device/window presentation | DAK host services | Reaper language runtime or HYR core |
| Audio generation/playback | VentuSample and an explicit audio provider | An audio subsystem embedded in HYR |
| Asset package metadata | Versioned manifests and validators | Directory order or duplicated hard-coded constants |
| Replay compatibility | Replay schema, simulation/rules revision and tests | File extension or current executable version alone |
| Architecture decisions | `docs/` contracts and ADRs | Unrecorded chat or duplicated comments |

### 1.3. Core invariants

| Invariant | Contract | Verification |
|---|---|---|
| Fixed-step simulation | Simulation advances only by configured integer ticks | Tick-profile and deterministic replay tests |
| Render independence | Render cadence cannot change world/combat results | Replay the same inputs under different render schedules |
| Bounded state | Entities, events, buffers, commands and package sizes have explicit limits | Positive, negative and capacity-boundary tests |
| Ownership | Each module's owner matches its declared responsibility | `hyr_arch_module_valid` / module-table tests |
| Flow direction | Only documented host, world, policy, render and audio flows are admitted | `hyr_arch_flow_valid` tests |
| Contact integrity | Combat policy consumes versioned contact evidence, not visual assumptions | Native adapter tests and invalid-receipt cases |
| Replay scope | Replay captures authoritative inputs/state provenance, not render/audio buffers | Replay-scope validator and round-trip tests |
| Resource safety | Handles include generations; buffers and dimensions are bounded | C17 negative and boundary tests |
| Pixel integrity | Nearest-neighbour sampling where pixel-art is the authored source | Pixel renderer fixtures and visual review |
| No ambient effects | File, device, process and network operations are host/provider effects | Reaper effect checks and adapter review |

A green compile is not a substitute for these checks.

---

## 2. Canonical repository organization

The tree below describes the current ownership shape and a recommended placement rule. It does not require creating empty directories. New paths are added only when a concrete artifact needs them.

```text
Reaper/
├── applications/
│   └── hope_you_rise/
│       ├── application.contract.json
│       ├── manifest.v1.json
│       ├── combat.rpr
│       ├── combat_policy.rpr
│       ├── presentation_policy.rpr
│       ├── architecture_policy.rpr       # new executable boundary contract
│       └── README.md
├── docs/
│   ├── HOPE_YOU_RISE_ARCHITECTURE_STANDARD_V1.md
│   ├── HOPE_YOU_RISE_ENGINE_V1.md
│   ├── HOPE_YOU_RISE_DELIVERY_V1.md
│   ├── HOPE_YOU_RISE_REALTIME_COMBAT_V1.md
│   ├── HOPE_YOU_RISE_PRESENTATION_V1.md
│   ├── HOPE_YOU_RISE_GRAPHICS_V1.md
│   ├── HOPE_YOU_RISE_REAPER_INTEGRATION_V1.md
│   └── adr/
│       └── ...                            # add only for accepted decisions
├── games/
│   └── hope_you_rise/
│       ├── fighter_core.rpr
│       └── presentation.rpr
├── hyr/                                   # separate C17 engine source/build boundary
├── include/reaper/
│   ├── hope_you_rise_combat.h
│   └── hope_you_rise_presentation.h
├── src/
│   ├── hope_you_rise_combat.c
│   └── hope_you_rise_presentation.c
├── stdlib/
│   ├── hope_you_rise.rpr
│   ├── hope_you_rise_delivery.rpr
│   └── hope_you_rise_pipeline.rpr
└── tests/
    ├── hope_you_rise_architecture.rpr   # new executable fixture
    ├── test_hope_you_rise_architecture.py
    ├── test_hope_you_rise.py
    ├── test_hope_you_rise_delivery.py
    ├── test_hope_you_rise_fighter.py
    ├── test_hope_you_rise_pipeline.py
    ├── test_hope_you_rise_combat.c
    └── test_hope_you_rise_presentation.c
```

### 2.1. Placement rules

- `applications/hope_you_rise/` contains Reaper-owned application contracts and policy. It must not become a second copy of the HYR engine.
- `hyr/` contains the standalone engine runtime and its native build/tests. Keep it buildable without Reaper Studio, DAK or VentuSample.
- `include/reaper/` and `src/` contain Reaper-owned native policy/presentation leaves, not host kernel code or a replacement audio engine.
- `stdlib/` contains reusable Reaper language contracts. Application-specific policy belongs in `applications/hope_you_rise/` unless more than one real consumer justifies promotion.
- `games/hope_you_rise/` contains game-side Reaper source/fixtures. It is not a location for platform device code.
- `tests/` contains executable conformance fixtures. Large production assets and user saves do not belong there.
- `docs/` explains contracts and evidence. It must not become a second, manually maintained database of numeric move or package values.

### 2.2. Runtime code vs content data vs assets

Keep three questions separate:

- **Code/policy:** how the game decides — `.rpr` modules and bounded native libraries.
- **Data:** what the game is configured to do — versioned move, rules, stage, package and replay descriptors.
- **Assets:** what the game displays or plays — meshes, textures, sprite atlases, animation clips and approved audio content.

A move's startup/active/recovery values belong to a versioned move record, not to a sprite sheet. A render packet may reference an asset ID but cannot grant file or device access. Asset metadata must not become an executable script.

---

## 3. Module boundaries and permitted data flow

### 3.1. Canonical frame pipeline

```text
DAK host clock + input provider
              │
              ▼
ordered, generation-bound input batch
              │
              ▼
Reaper input/action admission and tick policy
              │
              ▼
HYR fixed-tick world advancement
              │
              ▼
HYR spatial/contact candidate query
              │
              ▼
Reaper combat adjudication against trusted evidence
              │
              ├──────────────► confirmed audio event ──► VentuSample provider
              │
              ▼
Reaper presentation/animation policy
              │
              ▼
HYR software render or separately qualified renderer
              │
              ▼
DAK-owned output surface / presentation service
```

This is an ownership and event-flow diagram, not a claim that every host adapter is already complete. Each edge has a versioned input, output and failure rule. The executable `architecture_policy.rpr` allowlist and the matching C17 leaf are the machine-checkable minimum; expanding the flow requires a versioned contract and tests in both applicable surfaces.

### 3.2. Responsibility matrix

| Owner | Owns | Does not own |
|---|---|---|
| HYR | World/entity lifecycle, fixed stepping, spatial query, engine-side render primitives and state hash | Game balance, hit adjudication, OS input, windowing, audio DSP or network authority |
| Reaper | Action legality, move timing, combat resolution policy, AI decisions, animation mapping, content schemas and orchestration | Kernel services, live device discovery, GPU queue submission or audio engine |
| DAK | Host clock, physical input, session lifecycle, window/surface, capability broker and presentation | Game balance, attack rules or a second engine-owned world model |
| VentuSample | Audio generation, DSP, sound packs and playback provider | Combat truth, hit confirmation or simulation time |

### 3.3. Dependency rules

- HYR MUST remain independent of Reaper application policy and DAK host API implementation.
- Reaper combat MUST consume validated world/contact evidence and MUST NOT infer a hit from screen pixels, animation frames or audio events.
- HYR renderer MUST consume immutable snapshots/commands and MUST NOT write combat or world state.
- DAK host services MUST provide normalized records/capabilities through explicit contracts; game policy MUST NOT poll OS APIs.
- Audio events are emitted after an authoritative decision. An audio provider may be absent or fail without changing the result of a match.
- No peer project is silently promoted to a trusted runtime dependency. Integrations remain versioned adapters.

### 3.4. Executable architecture policy

`applications/hope_you_rise/architecture_policy.rpr` and `include/reaper/hope_you_rise_architecture.h` / `src/hope_you_rise_architecture.c` validate:

1. recognized module IDs and owner/responsibility pairs;
2. the documented event-flow allowlist;
3. fixed-tick profiles in the supported 30–240 Hz range, with the current four-substep combat contract;
4. replay scope limited to authoritative world/input/seed/rules provenance and excluding render/audio buffers.

Unknown owners, edges, tick policies or replay scopes fail closed. This module describes and validates policy; it does not call devices, mutate the world or grant capabilities.

---

## 4. Time, simulation and determinism

### 4.1. Simulation and rendering use different clocks

The authoritative world advances in configured fixed ticks. The existing combat contract supports a tick rate from 30 to 240 Hz; 60 Hz is the fighter-profile/default reference used by current presentation examples, not a universal hard-coded rate for every target.

The duration of a simulation tick is derived from the configured integer rate. Combat and world logic MUST NOT receive a variable render `delta_time` as an authoritative step. The host measures elapsed wall time; the simulation consumes a bounded number of fixed steps.

### 4.2. Accumulator and catch-up policy

The host adapter is responsible for monotonic time measurement and admission. Its accumulator policy must define:

1. how elapsed nanoseconds are added;
2. how many simulation ticks may be processed in one host update;
3. what happens when backlog exceeds the configured limit;
4. how application pause/focus loss resets wall-clock accumulation;
5. how input events are assigned to exact tick indices.

No time may be silently discarded in a way that changes authoritative tick history. A host may pause the match or report overload according to a versioned policy. The core must not call `Sleep`, read wall-clock time or query an OS timer from inside the simulation.

### 4.3. Fixed tick phases

Keep the order explicit and stable:

1. admit the normalized input batch for the next tick;
2. validate generation and monotonic sequence;
3. apply Reaper action/movement decisions;
4. advance the HYR world by one fixed tick;
5. query bounded spatial/contact candidates;
6. validate contact provenance and resolve combat policy;
7. emit authoritative state/events;
8. build an immutable presentation snapshot;
9. schedule optional audio/presentation outputs through their providers;
10. compute the configured replay/state checkpoint.

If a phase is not implemented on a target, report that target gap. Do not fill it with a no-op and mark the feature complete.

### 4.4. Determinism requirements

- Seed and generator/rules revisions are explicit inputs.
- Tie-breaking and entity/event ordering are stable.
- All fixed-width native fields are range-checked before arithmetic and conversion.
- State is initialized before use; signed overflow and undefined behavior are forbidden.
- Simulation decisions do not use random system state, FPS, audio callbacks or unrecorded timestamps.
- Optional render passes and audio output cannot feed back into authoritative state.
- A replay comparison identifies the first mismatching checkpoint/tick where available.

A state hash is a divergence diagnostic. It is not a cryptographic attestation, anti-cheat proof or authentication mechanism.

---

## 5. Combat policy and contact handling

### 5.1. Combat ownership

Reaper owns action policy, attack/cancel timing, guard/action legality, damage/stamina decisions, combo behavior and contact adjudication. HYR owns the bounded world update and supplies spatial/contact candidates. The trusted host/native adapter is responsible for authenticating the provenance of contact evidence before Reaper policy treats it as authoritative.

### 5.2. Timing data

Attack profiles use integer simulation ticks. Existing contracts distinguish windup/startup, active, recovery, cancel windows, damage, stamina cost, hitstun and knockback. The exact field layout is schema-versioned; do not mix the distinct `hope-you-rise.combat/v1`, `hope-you-rise.combat-policy/v1` and fighter-presentation records as if they were one interchangeable tuple.

Boundary behavior must be explicit: the first active tick, last active tick, cancel start/end inclusivity and state transition after recovery must be covered by fixtures. Do not resolve an off-by-one bug by changing a balance number before identifying whether the schema, implementation or test expectation is wrong.

### 5.3. Contact geometry

- Candidate query is not a confirmed hit.
- Hitbox/hurtbox or capsule contact must be evaluated against authoritative world positions and a defined tick/substep.
- A visual sprite bounds rectangle is never collision truth.
- A contact record must bind world generation, ordered sequence, simulation tick, actor/target handles, attack identity, receipt identity and contact kind.
- Stale generations, duplicate sequences, missing receipts and malformed contact kinds fail closed.

### 5.4. Simultaneous and repeated contacts

The combat policy must define whether contacts within one substep resolve simultaneously and how later substeps observe earlier state changes. Repeated overlap must not produce an accidental hit every tick unless the move explicitly declares repeated-hit behavior. Add regression cases for same-substep mutual hits, later-substep interruption, block/parry/armor and repeated collision.

### 5.5. Bounded resources

Keep fighter capacity, event capacity, decision work, collision substeps and contact records bounded. A full observer/event queue must not deadlock the world. If events are dropped, diagnostics must expose a counter and the authoritative state transition must remain governed by the documented policy.

---

## 6. Rendering, animation and pixel presentation

### 6.1. Authoritative state vs presentation

The world/combat state is authoritative. Rendering and animation are consumers. Presentation may interpolate or add camera feedback, but it must never write interpolated positions, sprite transforms or effect timers back into world/combat state.

### 6.2. Render packets and software fallback

Render commands are bounded, versioned data. Validate world generation, asset identity, transforms, format, dimensions, ordering and destination capacity before use. The software renderer provides a useful reference/fallback path; a render packet is not a GPU permission or a device submission.

Native GPU/window presentation remains a separately qualified provider. It requires evidence for resource lifetime, synchronization, image formats, surface/device loss, resizing and safe recovery. Do not report GPU support from shader descriptors or pipeline manifests alone.

### 6.3. Pixel-art and sprite clips

When pixel-art assets are used:

- preserve nearest-neighbour sampling at integer scale;
- avoid automatic smoothing and lossy source conversion;
- validate atlas rectangles, pivots, pitch, alpha mode and buffer bounds;
- keep frame duration in simulation ticks where it is intended to be deterministic;
- separate gameplay startup/active/recovery from animation clip duration;
- make draw ordering stable (layer and stable entity identity);
- test clipping, mirroring, alpha blending and edge pixels.

3D materials, texture formats and shader pipelines retain their own versioned graphics contracts; they must not be forced into a 2D sprite-only schema.

### 6.4. Visual effects

Camera shake, flashes, particles, trails, hit sparks, upscale/denoise and other effects are presentation outputs. If an effect is non-deterministic or best-effort, exclude it from authoritative replay and document its reproducibility class. A debug overlay must not mutate state or change a replay hash.

---

## 7. Assets, packages and streaming

### 7.1. Manifest as source of truth

Asset IDs are stable and independent of display filenames. Manifests record schema version, asset identity, content digest, format, dimensions/metadata, package/chunk ranges and declared dependencies as applicable. File-system enumeration order is never a runtime ordering rule.

### 7.2. Validation

The content pipeline checks:

- duplicate IDs and unresolved references;
- supported texture/mesh/material formats;
- dimensions, buffer sizes and decoded byte budgets;
- chunk boundaries, overlap, dependency closure and aggregate package size;
- deterministic stream priority/deadline/ID order;
- content hash consistency and schema versions;
- unknown fields or invalid ranges.

Validators are read-only. A repair or conversion command must be separate, explicit and produce a reviewable diff.

### 7.3. Runtime admission

Untrusted asset/content metadata never becomes executable code. A package manifest describes data and resource references only. The host/provider validates file access, provenance and allocation rights; Reaper/HYR validate semantic limits and package contracts. Optional feature packs cannot silently pull in unbounded dependencies.

### 7.4. Source and generated assets

Keep authored source, generated runtime resources and temporary build artifacts distinguishable. Record the tool/version and input digest for generated content. Add Git LFS only after a measured repository-size problem and a dedicated migration decision; do not enable it by habit.

---

## 8. Audio boundary

Audio belongs to VentuSample or a separately qualified provider. HopeYouRise emits stable event identifiers such as confirmed hit, guard, round result or other authored cues; it does not decide whether the event occurred.

The audio provider owns sample generation, DSP, voice scheduling, device callbacks and playback. Audio failure or mute state must not alter combat timing, replay state or match outcome. Audio buffers are excluded from authoritative state hashes and replay records unless a separately versioned audio-recording feature is explicitly introduced.

---

## 9. Schemas, identifiers and compatibility

### 9.1. Version fields

Every externally consumed record has a schema/version identifier or is explicitly bound to a versioned API/ABI. Game version, engine version, Reaper policy version, asset-manifest version and replay-format version are different values.

### 9.2. Stable IDs

Do not reuse retired IDs for unrelated fighters, moves, assets, render pipelines, actions or event kinds. Localized/display names may change without changing a stable machine ID. Renames that affect a public contract require compatibility notes and tests.

### 9.3. Schema evolution

For a schema change:

1. update the canonical schema/contract and an example;
2. update the Reaper policy or native parser/validator;
3. add valid, invalid and boundary fixtures;
4. state whether old files remain supported;
5. provide a migration only when old files must be transformed;
6. update replay/content compatibility rules;
7. include a migration report in the PR.

A numeric balance change does not require a schema bump unless the structure or meaning changes.

---

## 10. Replay and regression scenarios

### 10.1. Replay contents

A replay should identify the game/simulation revision, rules revision, world-generation seed, initial-state digest, fixed tick rate, ordered normalized inputs and expected checkpoints/final state digest. Persistent replay serialization must define magic, version, widths, bounds and compatibility behavior before it is called a supported file format.

Replay must not require screenshots, audio samples or render packets. Presentation may be regenerated from simulation events but is not part of the authoritative replay envelope.

### 10.2. Compatibility

Changes to simulation stepping, entity identity, PRNG, input sequencing, combat rules or state serialization may invalidate old replay files. The player must report compatible, migratable, unsupported or checksum-mismatch status explicitly. It must never silently reinterpret an old replay under new semantics.

### 10.3. Regression scenario passport

A scenario records: purpose, initial state, seed, rules/simulation revision, input sequence with tick indices, expected events, expected intermediate/final state and the issue/ADR it protects. Keep scenarios small enough to localize a failure. Updating a golden hash requires an explanation of the intended behavior change.

---

## 11. Testing strategy

| Layer | Main question | Examples |
|---|---|---|
| Reaper source | Does the `.rpr` policy parse and behave as specified? | `python -m reaper --check`, reference runtime and VM |
| Differential | Do Tree-walk and VM agree? | Same fixture, same output and failures |
| Native unit | Does the C17 leaf enforce its API contract? | Capacity, handle generation, arithmetic and collision boundary cases |
| Integration | Do HYR and Reaper contracts compose correctly? | Input → world → contact → combat → presentation |
| Determinism | Does the same authoritative input produce the same result? | Seed/replay/checkpoint comparison |
| Content validation | Are assets and package manifests well-formed? | Schema, digest, size and reference checks |
| Security | Do malformed/untrusted records fail closed? | Stale handle, unknown effect, invalid receipt, buffer overflow |
| Performance | Are bounded costs measured on the target? | Tick timing, collision substeps, renderer and package loading |
| Visual review | Is the output readable and stable? | Pixel scaling, clipping, animation and HUD |

Required negative and boundary coverage includes empty/truncated records, unknown IDs, out-of-range dimensions, integer overflow edges, stale generations, duplicate sequence values, reordered events, full event buffers, mismatched world generation, invalid contact receipt, render-order ties, singular transforms and inconsistent package ranges.

Unit tests for Reaper policy must not require an actual window, GPU, audio device or physical controller. Host/provider integration tests are separate and run only on qualified targets.

---

## 12. Build, local development and CI

### 12.1. One documented build entry point per owner

HYR's standalone CMake build remains independent. Reaper's normal Python/reference test suite and its native C17 targets remain separately visible. Do not make a Reaper language test require a GPU. Do not make a HYR core build depend on DAK kernel headers or VentuSample audio binaries.

### 12.2. Local-first verification

Every CI step must have a documented local equivalent. Local validation and tests must work without mandatory remote services. Network-connected operations, release publication and optional platform integrations are separate tasks with explicit triggers.

### 12.3. Pipeline order

Recommended CI order:

1. formatting and repository hygiene;
2. Markdown/schema/manifest validation;
3. Reaper `.rpr` parse and policy tests;
4. Tree-walk/VM differential tests;
5. native C17 configure/build and focused tests;
6. HYR/Reaper integration and deterministic replay tests;
7. package/release checks only on explicit release events.

Mandatory validators fail the workflow on error. Do not use `continue-on-error` to make a failing contract look green. Record which platform/compiler/target actually ran.

### 12.4. Release package

A release manifest records source revision, runtime/policy versions, target profile, required resources, package sizes and checksums. After building, unpack the archive into a clean directory and run its smoke test. A release is not portable merely because its files were zipped.

---

## 13. Documentation, ADR and pull requests

### 13.1. Required documents

- `README.md` — product identity, truthful implementation status, local build/test commands and links.
- `docs/HOPE_YOU_RISE_ARCHITECTURE_STANDARD_V1.md` — ownership and repository organization.
- `docs/HOPE_YOU_RISE_ENGINE_V1.md` — Reaper graphics/game contract and runtime boundary.
- `docs/HOPE_YOU_RISE_REALTIME_COMBAT_V1.md` — simulation and combat kernel.
- `docs/HOPE_YOU_RISE_PRESENTATION_V1.md` — sprite/animation and CPU renderer contract.
- `docs/HOPE_YOU_RISE_DELIVERY_V1.md` — target, package, seed and replay envelope.
- `docs/HOPE_YOU_RISE_REAPER_INTEGRATION_V1.md` — owner and host integration map.
- `docs/HYR_ECOSYSTEM_ADAPTERS_V1.md` — cross-project adapter boundaries.

Numeric values should come from schema/data or generated reports, not manually copied into multiple docs.

### 13.2. ADR format

Each ADR includes ID/title, status (`Proposed`, `Accepted`, `Superseded`, `Rejected`), context, alternatives, decision, consequences/trade-offs, affected contracts and verification evidence. Use ADRs for changes such as tick policy, replay encoding, physics response, render backend, asset streaming or host capability model.

### 13.3. Pull request scope

A PR should change one cohesive concern. It includes purpose, ownership boundary, contract/schema impact, tests run, replay compatibility, asset/license impact and any unverified platform/provider boundary. A mass file move should not be mixed with a behavior change.

Commit subject format:

`<type>(<scope>): <imperative summary>`

Examples: `feat(hope-you-rise): validate architecture flow ownership`; `test(hyr): cover stale contact receipts`; `docs(hyr): define replay authority boundary`.

---

## 14. Security and privacy boundaries

- No API keys, signing keys, private certificates or host-specific secrets in source, manifests, test fixtures or replay files.
- No untrusted asset manifest may trigger arbitrary code execution, process creation or device access.
- Game mods/scripts, if introduced later, need their own sandbox and capability policy; a content schema is not a sandbox.
- Host-issued capabilities remain host-owned. A valid draw packet, audio event, contact record or asset ID does not grant authority by itself.
- Device/driver inspection and performance evidence are read-only unless a separately approved host workflow says otherwise.
- Crash/replay diagnostics must avoid private user data and keep logs bounded.
- Third-party assets, fonts, sounds and tools require provenance and license/attribution records where applicable.

---

## 15. Performance and diagnostics

Measure before optimizing. Relevant cost centers include fixed-tick advancement, collision candidate generation, contact policy, render command sorting, CPU rasterization, asset decompression/streaming and replay hashing. Record target, compiler, build mode, input size and repeat count.

Do not add SIMD, a custom allocator, a GPU dependency or a new scheduler solely because it sounds faster. An optimized path must pass the scalar/reference conformance fixtures and demonstrate measured benefit on a named target.

Diagnostics should identify subsystem, contract/schema version, entity generation, tick/sequence, resource ID and failure code where available. A debug overlay must be observational only. Logs are not gameplay state and must not feed back into decisions.

---

## 16. Definition of Done

A change is complete when applicable items pass:

- [ ] Every changed artifact has one explicit owner and a correct repository location.
- [ ] Public Reaper/native/host contracts remain versioned and documented.
- [ ] Dependency and event-flow boundaries are preserved.
- [ ] Tick rate, phase ordering and simulation determinism are unchanged or intentionally versioned.
- [ ] Positive, negative and boundary tests cover the changed behavior.
- [ ] Tree-walk and VM produce matching results for changed `.rpr` policies.
- [ ] Native C17 tests pass when a native leaf is changed.
- [ ] Replay compatibility is tested or explicitly documented as breaking.
- [ ] Asset/schema/manifests and license provenance are updated when needed.
- [ ] No unqualified GPU, device, audio, online or platform capability is advertised as implemented.
- [ ] Relevant local checks and CI pass on the branch head.
- [ ] No generated build products, secrets or private user data are committed.
- [ ] The PR records exact verification commands and remaining limitations.

Mark non-applicable checks as N/A with a reason; do not check boxes for work that was not performed.

---

## 17. Implementation order

### Stage A — architecture and ownership guards

1. Publish this architecture standard alongside the existing engine/combat/presentation/delivery contracts.
2. Add Reaper-native ownership, flow, tick-profile and replay-scope validators.
3. Add negative and differential Tree-walk/VM tests.
4. Link the architecture contract from the HopeYouRise application README.

### Stage B — world/combat integration

1. Freeze the versioned input and trusted-contact envelopes.
2. Validate input sequencing and world-generation transitions.
3. Test HYR candidate query → Reaper contact adjudication end to end.
4. Add first-divergence replay diagnostics across the supported target matrix.

### Stage C — presentation and content

1. Qualify decoded asset ownership and texture lifetime.
2. Add stable stage/layer and animation clip manifests as needed.
3. Keep pixel and 3D material pipelines separate but interoperable through render-resource IDs.
4. Add CPU/reference visual regression fixtures.

### Stage D — host and release

1. Qualify DAK clock/input/window/surface providers independently.
2. Add explicit device/surface loss and safe resume behavior.
3. Qualify package cooking and clean-folder release smoke tests.
4. Integrate optional VentuSample audio provider without making audio a simulation dependency.

The roadmap is a sequence of gates, not a status declaration. Do not create empty directories or placeholder implementations for later stages.

---

## 18. Anti-patterns

1. Duplicating HYR world ownership inside Reaper policy.
2. Allowing HYR core to call DAK or Reaper application APIs.
3. Treating AABB candidates as trusted hit confirmation.
4. Inferring collision from a sprite rectangle or animation event.
5. Using variable render delta as the authoritative simulation step.
6. Letting audio callbacks or visual effects mutate gameplay state.
7. Embedding a second audio/DSP engine in HopeYouRise.
8. Treating a render packet as a GPU capability or device submission.
9. Claiming native GPU/window support from shader descriptors alone.
10. Recording render/audio buffers as required deterministic replay input.
11. Allowing file enumeration order to decide asset or entity order.
12. Executing scripts or code from package manifests.
13. Reusing a retired stable ID for a different entity or asset.
14. Silently reinterpreting an old replay under new simulation rules.
15. Suppressing validator failures with `continue-on-error`.
16. Adding SIMD/custom allocators without target measurements and scalar parity.
17. Treating a passing Reaper VM test as proof of native C17 or hardware behavior.
18. Marking a roadmap item implemented because a schema or interface exists.

---

## 19. Open decisions

| Decision | Why it matters | Required evidence/location |
|---|---|---|
| Product tick profile per target | Gameplay feel, CPU budget and replay identity | Versioned profile + integration tests |
| Catch-up/overload policy | Avoids dropped or unbounded simulation time | Host ADR and stress tests |
| Trusted contact receipt format | Prevents forged or stale combat events | Host/native ABI contract + negative tests |
| General physics response | Current AABB query is not a complete physics solver | HYR C17 design and collision tests |
| Persistent replay file format | Compatibility, recovery and user data handling | `docs/HOPE_YOU_RISE_DELIVERY_V1.md` + round-trip tests |
| Production asset cooker | Reproducible package bytes and content provenance | Tool contract + clean package build |
| Native GPU/window backend | Resource lifetime, synchronization and presentation | Target-specific adapter ADR and hardware evidence |
| Audio runtime provider | Device lifecycle and event routing | VentuSample adapter contract |
| Save/load and migration | Durable world/player state | Persistence owner, transaction and migration tests |
| Online/multiplayer/rollback | Authority, transport, replay parity and security | Separate ADR; not implied by deterministic local simulation |

---

## 20. Final rule

HopeYouRise stays understandable when every state transition, data record, native mechanism and external effect has one owner, a versioned contract and a reproducible check. HYR owns the world runtime; Reaper owns game policy; DAK owns host services; VentuSample owns audio. Their boundaries are part of the product, not incidental implementation detail.

**A feature is not complete because its interface exists. It is complete when its owner, contract, failure behavior, tests and target evidence agree.**