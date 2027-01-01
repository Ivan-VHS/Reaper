# HYR ecosystem adapters v1

## Principle

HYR remains an independent C17 engine runtime. The ecosystem contributes bounded, versioned adapters around it; peer applications are not copied into the engine, and no peer is silently promoted into a trusted runtime dependency.

## Ownership and adapter map

| Project | HYR integration role | Boundary and maturity |
|---|---|---|
| Reaper | Game Forge registration, combat decisions, attack/contact policy, scripting, sprite/animation policy and build orchestration. | Native C17 policy libraries and \`.rpr\` contracts are included. Reaper does not own input devices, windows or privileged system effects. |
| DAK | User-space session host, monotonic clock, input timeline, session capability checks, output surfaces and packaging. | Host adapter boundary. The OS owns device callbacks and actual PCM I/O; concrete providers remain separately qualified. |
| Pytyliki | Optional native target profile, bounded compute primitives, SIMD/accelerator dispatch and host ABI qualification. | Optional adapter only. HYR's scalar C17 path remains the reference. |
| OPlague | Read-only GPU/device/performance evidence for diagnostics and benchmark reports. | Read-only diagnostics; evidence may recommend investigation, never change clocks, power or driver state. |
| Kaskad | Independent numeric oracle and property/conformance fixtures for fixed-point transforms, collision boundaries, replay hashes and deterministic AI scoring. | Validation adapter; Kaskad results do not replace canonical HYR rules. |
| MEMENTO | Save-slot metadata, immutable replay snapshots and versioned migration records. | Persistence adapter after atomic storage/journal and migration tests exist. |
| Ynifed | Versioned content/resource catalogs, asset identity, dependency and provenance metadata. | Metadata adapter; HYR does not dynamically execute catalog content. |
| VentuSample | Audio authoring, DSP, mixing, mastering, playback/audition, loudness analysis, pack manifests and rendered content exports. | Sole audio runtime and authoring domain; HYR does not duplicate playback or DSP. |
| SAM | Optional author-time model/agent tooling for content drafts, test proposals and documentation. | No runtime dependency, autonomous code execution or authority to modify assets without validation. |

## Integration rules

1. HYR simulation remains bounded and deterministic; time, randomness, I/O and device state enter only through explicit inputs.
2. Every cross-project adapter has a versioned schema/ABI, bounded input, clear ownership, failure semantics and conformance fixtures.
3. Optional compute backends must match scalar/reference fixtures.
4. Audio content is authored, mixed and rendered in VentuSample. HopeYouRise stores only stable content identifiers and manifests; no game audio queue, mixer, callback or DSP path is present.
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
| H5 | VentuSample audio authoring and content export interoperability. | Audio unit tests, export manifests, round-trip content validation and project persistence tests in VentuSample. |

## Explicit non-goals

Do not duplicate the Duck kernel, Reaper compiler, Pytyliki hardware mechanisms, OPlague device monitor, Kaskad proof engine, MEMENTO persistence system, Ynifed catalog or VentuSample audio production/playback pipeline inside HYR. HYR owns simulation, rendering and presentation only.
