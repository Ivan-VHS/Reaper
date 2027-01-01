# Reaper Game Forge v1

**Contract:** reaper.game-forge/v1  
**Owner:** Reaper  
**Status:** implementation committed; tree-walk/VM conformance is pending CI verification; engine mechanisms remain independently specified or delegated  
**Source of truth:** backend/game_forge.rpr  
**Issue:** [#651](https://github.com/Ivan-VHS/Reaper/issues/651)

## 1. Purpose

Game Forge gives Reaper a coherent, verifiable game-development domain without turning the language repository into an unqualified game engine. Reaper owns domain meaning, bounded policy, lifecycle contracts, dependency ordering, effect declarations and conformance. Pytyliki owns target-specific native mechanisms. A trusted platform host owns operating-system, device, process, durable-storage and network authority.

The registry contains 24 stable subsystem records. Reaper also provides the reusable pure-policy library in stdlib/game_engine.rpr for validating DAK game-engine command envelopes, fixed-point values, monotonic command batches and bounded simulation profiles. Each record describes a domain contract, its mechanism owner, maturity, dependencies, effects and evidence. The Reaper source module also verifies catalog structure and validates runtime-profile, fixed-tick budget and monotonic sequence limits.

## 2. Scope and non-goals

This contract does **not** by itself provide a complete native graphics engine, universal physics engine, real-time audio device runtime, authenticated transport, durable save engine, mod execution host or process launcher. A later additive Reaper implementation now supplies a bounded fixed-point 2D OBB rigid-body solver and source-level GPU/audio/input/network/authentication/storage request policies. These are explicit Reaper algorithms and contracts, not proof that a native device/OS adapter is installed or qualified; native C17/Pytyliki parity remains separate.

The module uses only the currently implemented .rpr grammar: export make, export craft, lists, function calls, conditional blocks, loops and the existing built-ins. Catalog words and effect names are data, not compiler keywords or ambient permissions.

## 3. Canonical registry

Each row has eleven fields:

| Index | Field | Contract |
|---:|---|---|
| 0 | id | Stable RPR-GF-NNN identifier |
| 1 | module | Canonical game.* subsystem key |
| 2 | title | Human-readable responsibility |
| 3 | layer | Controlled domain layer |
| 4 | contract_owner | Always reaper |
| 5 | mechanism_owner | reaper, pytyliki or platform-host |
| 6 | status | Evidence-backed maturity state |
| 7 | contract | Subsystem invariant and boundary |
| 8 | depends_on | Module keys that must precede this module |
| 9 | effects | Effects a future executable binding must declare |
| 10 | evidence | Existing evidence or this specification |

The 25 modules cover world identity, entity lifecycle, component storage, fixed-step simulation, input timelines, physics, AI scheduling, rendering, audio, resource lifecycle, save snapshots, deterministic replay, network sessions, script sandboxing, procedural generation, navigation, animation, UI presentation, mod admission, telemetry, achievements, leaderboards, performance policy and external launch-task description and fighting-game combat rules.

The registry exposes:

- game_forge_catalog() — canonical records;
- game_forge_find_in(rows, key) — lookup by ID or module name;
- game_forge_dependency_order(rows) — stable dependency-first ordering; an empty list signals an invalid or cyclic graph;
- game_forge_validate_catalog(rows) — record, uniqueness, ownership, effect, evidence, dependency and cycle checks;
- game_forge_validate() — validates the canonical 25-record registry;
- game_forge_profile_valid(...) — validates bounded runtime profile capacities;
- game_forge_tick_budget_valid(hz, budget_us) — ensures the integer microsecond budget fits inside one fixed tick;
- game_forge_sequence_accept(previous, next) — accepts only strictly increasing, nonnegative sequence values within the portable safe-integer policy range.

## 4. Maturity states

| State | Meaning |
|---|---|
| reference_policy | A read-only Reaper policy slice exists; it recommends but never applies host settings. |
| partial | A bounded adapter exists, but it produces a declarative task rather than performing the host action. |
| specified | The contract and ownership are recorded; an executable subsystem mechanism is not established. |
| delegated | The mechanism belongs to Pytyliki or a trusted platform host and requires its own implementation and qualification. |

Current implemented evidence is intentionally narrow:

- game.performance.policy is a read-only recommendation path in reaper/apps/game_tuner.py and the Reaper example. It does not change clocks, device power, process priority or graphics settings.
- game.launch.task validates an external launch manifest and emits a bounded argv/cwd/environment descriptor. It does not create a process, execute a shell or grant permission to launch.
- The registry and its validation helpers execute as Reaper source through the compatibility tree-walk runtime and bytecode VM once conformance passes. This does not imply native C17 support.

The Reaper fixed-point OBB 2D solver is a source-level implementation and its fixture is registered in the Reaper conformance corpus. GPU rendering, real-time audio callbacks, OS input acquisition, socket execution, HMAC key custody and durable filesystem commits remain trusted-host mechanisms. Reaper now validates their bounded request/result contracts; no physical adapter is certified by those validators.

## 5. Domain invariants

### Deterministic simulation

Authoritative simulation uses integer tick identities and a fixed-step policy. Rendering and audio presentation may run at different cadences and may not silently advance authoritative simulation state. A wall-clock budget is a scheduling guard, not proof of deterministic execution. AI and script work must also have deterministic fuel/work quotas.

Randomness is derived from an explicit world/session seed. Subsystems should receive independently derived streams so that adding an unrelated entity or effect does not perturb every other random sequence. Entity and component iteration order, collision tie-breaking, event ordering and replay serialization must be stable.

Cross-platform bit-identical physics is not implied by using f32. A target must declare its numeric model and pass the same deterministic fixtures before it can claim lockstep compatibility.

### Identity and resource lifetime

Entity and resource references must be generation-qualified so that a recycled slot cannot make a stale handle valid again. Capacities, component layouts, input queues, render submissions, script memory and caches are bounded. A component mask is not a substitute for a validated component registry or layout contract.

### Network and mod security

A fast non-cryptographic hash may be useful for checksums or indexing; it is not an authentication signature. Network packets require authenticated payloads, session/peer binding, sequence-window checks, replay handling and explicit size limits. Signature verification must bind the message and key to the relevant session or package.

A mod manifest can request capabilities but cannot grant them. Mod/script execution requires a host-issued capability set, sandboxed resources, versioned ABI and bounded instruction/memory budgets. External process execution remains a host decision.

### Durable persistence

A save checksum detects accidental corruption; it does not authenticate data. Save commits require schema identity, migration policy, monotonic versioning and atomic commit evidence. Where the host provides durable journaling, the write-ahead record must reach the required durability point before the new snapshot/state or outbound delta is published. Reaper describes the contract; the trusted storage host owns the actual durable write and synchronization mechanism.

## 6. Runtime-profile policy

game_forge_profile_valid applies these portable ceilings:

| Field | Accepted range |
|---|---:|
| Simulation tick rate | 1–1000 Hz |
| Entity capacity | 1–1,048,576 |
| Component-type capacity | 1–65,536 |
| Input-event capacity | 1–65,536 |
| Packet capacity | 1–1,048,576 bytes |

The limits are admission ceilings, not performance promises or defaults for every title. A target profile may set lower values after measuring actual memory, CPU and transport constraints.

game_forge_tick_budget_valid accepts an integer budget only when it does not exceed 1,000,000 // tick_rate_hz microseconds. The remaining frame budget must account for host scheduling, presentation and other work outside the simulation slice.

game_forge_sequence_accept deliberately uses a portable safe-integer ceiling. A narrower wire representation must enforce its own range and session-rekey policy before serialization; wraparound must never be treated as a new valid sequence.

## 7. Verification

The added source-level conformance case and focused tests are designed to exercise both the tree-walk runtime and bytecode VM. They cover:

- valid registry structure and stable dependency ordering;
- duplicate identifiers/modules, unresolved dependencies, self-dependencies, duplicate dependencies and cycles;
- invalid ownership, maturity, effect and evidence records;
- minimum/maximum profile limits and malformed numeric values;
- exact fixed-tick budget boundaries;
- stale, repeated, decreasing and out-of-range event sequence values.

The game-domain conformance fixture is not native-supported because the current native AOT profile does not support its list/import surface. This is an explicit limitation, not a skipped parity claim.

## 8. Reaper / DAK integration

The Reaper-side command policy is implemented as a reusable standard-library module in stdlib/game_engine.rpr. It validates the normalized dak.game-engine-command.v1 tuple and deliberately repeats no native execution. DAK owns the C17 Game Engine Core, command JSON Schema and host runtime. Pytyliki remains responsible for privileged device and kernel mechanisms. The cross-repository work is tracked in [DAK #408](https://github.com/Ivan-VHS/DAK/issues/408) and [DAK PR #409](https://github.com/Ivan-VHS/DAK/pull/409).

## 9. Next integration gates

1. Define canonical typed IDs, component layout and generation-qualified resource handles in a versioned type contract.
2. Add a verified typed-IR representation for fixed ticks, event sequencing and declared game effects.
3. Define deterministic event-journal serialization and replay fixtures, including state hashes and version migration.
4. Qualify Pytyliki physics/render/audio mechanisms against target-specific numeric and latency contracts.
5. Define DAK/platform-host capability adapters for input, durable snapshots, networking, UI presentation and process launch.
6. Add native backend support only after positive, negative, boundary and differential conformance cases exist for the exact supported slice.

No catalog record or effect string is an executable capability. A future subsystem binding must have a versioned API, explicit ownership, stable diagnostics, resource bounds, a trusted mechanism and conformance evidence before its status changes.


## RPR-GF-025 — HopeYouRise combat rules

The HopeYouRise integration adds a partial, versioned fighting-game policy module. Reaper owns move/decision/contact policy and sprite-presentation contracts; HYR owns the standalone C17 world runtime and software fallback renderer; DAK remains the user-space host for input, session rights and surface presentation. Native contact evidence and host providers remain separate implementation obligations.
