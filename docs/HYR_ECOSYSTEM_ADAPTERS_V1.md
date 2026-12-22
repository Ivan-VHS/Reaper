# HYR ecosystem adapters v1

## Principle

HYR remains an independent C17 engine runtime. The ecosystem contributes bounded, versioned adapters around it; peer applications are not copied into the engine, and no peer is silently promoted into a trusted runtime dependency.

## Ownership and adapter map

| Project | HYR integration role | Boundary and maturity |
|---|---|---|
| Reaper | Game Forge registration, combat decisions, attack/contact policy, scripting, sprite/animation policy, audio cue sequencing and build orchestration. | Native C17 policy libraries and \`.rpr\` contracts are included. Reaper does not own input devices, windows or privileged system effects. |
| DAK | User-space session host, monotonic clock, input timeline, session capability checks, output surfaces, audio-device lifecycle and packaging. | Host adapter boundary. The OS owns device callbacks and actual PCM I/O; concrete providers remain separately qualified. |
| Pytyliki | Optional native target profile, bounded compute primitives, SIMD/accelerator dispatch and host ABI qualification. | Optional adapter only. HYR's scalar C17 path remains the reference. |
| OPlague | Read-only GPU/device/performance evidence for diagnostics and benchmark reports. | Read-only diagnostics; evidence may recommend investigation, never change clocks, power or driver state. |
| Kaskad | Independent numeric oracle and property/conformance fixtures for fixed-point transforms, collision boundaries, replay hashes and deterministic AI scoring. | Validation adapter; Kaskad results do not replace canonical HYR rules. |
| MEMENTO | Save-slot metadata, immutable replay snapshots and versioned migration records. | Persistence adapter after atomic storage/journal and migration tests exist. |
| Ynifed | Versioned content/resource catalogs, asset identity, dependency and provenance metadata. | Metadata adapter; HYR does not dynamically execute catalog content. |
| VentuSample | Offline-generated music/SFX packs, DSP authoring, loudness analysis, pack manifests and PCM-ready content exports. | Author-time/offline domain. HYR Audio owns gameplay voice playback, streaming PCM consumption, buses and real-time platform-profile processing; no codec or authoring app is embedded. |
| SAM | Optional author-time model/agent tooling for content drafts, test proposals and documentation. | No runtime dependency, autonomous code execution or authority to modify assets without validation. |

## Integration rules

1. HYR simulation remains bounded and deterministic; time, randomness, I/O and device state enter only through explicit inputs.
2. Every cross-project adapter has a versioned schema/ABI, bounded input, clear ownership, failure semantics and conformance fixtures.
3. Optional compute backends must match scalar/reference fixtures.
4. Audio commands cross into the callback through a bounded SPSC queue. Music data enters through a caller-owned SPSC PCM ring filled by a worker thread. No file decoding or device I/O occurs in the callback.
5. Audio profile presets are artistic generation-level approximations, not cycle-accurate emulations of proprietary console hardware.
6. Save, asset and mod systems validate provenance and schema before admission. Untrusted game content never becomes kernel code.
7. Benchmark evidence is read-only. Predictors and recommendations never mutate authoritative simulation state or grant privileges.

## Delivery stages

| Stage | Deliverable | Exit condition |
|---|---|---|
| H0 | Standalone world, entities, fixed tick, AABB query, software renderer and state hash. | C17 build and deterministic core tests pass. |
| H1 | Reaper combat and sprite-presentation adapters. | Tree-walk/VM policy tests and native C tests pass. |
| H2 | DAK user-space host bridge. | Host ABI tests pass; concrete device providers remain separate gates. |
| H3 | Optional compute/numeric qualification. | Identical scalar conformance outputs and target evidence. |
| H4 | Save and resource metadata adapters. | Transactional persistence, schema migration, provenance and restore tests. |
| H5 | HYR Audio runtime and VentuSample content interoperability. | Audio unit tests, SPSC/underrun tests, measured callback deadlines and a qualified host device provider per target. |

## Explicit non-goals

Do not duplicate the DAK kernel, Reaper compiler, Pytyliki hardware mechanisms, OPlague device monitor, Kaskad proof engine, MEMENTO persistence system, Ynifed catalog or VentuSample offline production pipeline inside HYR. HYR Audio is narrowly the runtime playback/mixing layer for HopeYouRise.
