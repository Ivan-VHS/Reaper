# HYR ecosystem adapters v1

## Principle

HYR remains an independent C17 engine runtime. The ecosystem contributes bounded, versioned adapters around it; peer applications are not copied into the engine, and no peer is silently promoted into a trusted runtime dependency.

## Ownership and adapter map

| Project | HYR integration role | Boundary and maturity |
|---|---|---|
| Reaper | Game Forge registration, combat decisions, attack/contact policy, scripting, sprite/animation policy, diagnostics and build orchestration. | Native C17 policy libraries and .rpr contracts are included. Reaper does not own input devices, windows or privileged system effects. |
| Duck | User-space session host, monotonic clock, input timeline, session capability checks, output surfaces, presentation and packaging. | The C11 host adapter and conformance tests are included. Real process, input, capability-broker and compositor providers remain gates. |
| Pytyliki | Optional native target profile, bounded compute primitives, SIMD/accelerator dispatch and host ABI qualification. | Future adapter only. HYR's deterministic scalar C17 path remains the reference; no unqualified GPU/CPU extension is loaded. |
| OPlague | Read-only GPU/device/performance evidence for diagnostics and benchmark reports. | Future read-only adapter. Evidence may recommend investigation, never change clocks, power, driver state or simulation decisions. |
| Kaskad | Independent numeric oracle and property/conformance fixtures for fixed-point transforms, collision boundaries, replay hashes and deterministic AI scoring. | Future validation adapter; Kaskad results do not replace canonical HYR rules or authorize a runtime effect. |
| MEMENTO | Save-slot metadata, immutable replay snapshots and versioned migration records. | Future persistence adapter after an atomic storage/journal provider and schema migration tests exist. No save-file writes are performed by the core engine. |
| Ynifed | Versioned content/resource catalogs, asset identity, dependency and provenance metadata. | Future metadata adapter. HYR does not dynamically load or execute an asset/package from a catalog. |
| VentuSample | Offline-generated music and sound-effect packs; sample-pack metadata can be referenced by game content. | Separate product and audio generation path. No audio engine or DSP module is embedded into HYR; runtime audio requires an independent reviewed provider. |
| SAM | Optional author-time model/agent tooling for content drafts, test-case proposals and documentation. | No runtime dependency, autonomous code execution, or authority to modify assets/packages without explicit validation. |
| DAK BAV / capability ledger | Host-side admission, mod/package scrutiny and generation-bound resource authorization. | Future live enforcement through Duck's process-owned broker. HYR's C API does not issue capabilities or implement antivirus policy. |

## Integration rules

1. HYR core stays heap-bounded and deterministic; time, randomness, I/O and device state enter only through explicit inputs.
2. Every cross-project adapter has a versioned schema/ABI, bounded input, caller-owned buffers where practical, clear ownership, failure semantics and conformance fixtures.
3. Optional backends must match the canonical scalar/reference fixtures. A faster backend cannot silently change fixed-point results or collision ordering.
4. Telemetry and benchmark evidence are read-only. Predictors and recommendations never mutate authoritative simulation state or grant privileges.
5. Save, asset and mod systems validate provenance and schema before admission. Untrusted game content never becomes kernel code.
6. Audio stays outside the HYR core and is provided through a distinct user-space audio interface; generated VentuSample packs are content, not a bundled audio subsystem.

## Delivery stages

| Stage | Deliverable | Exit condition |
|---|---|---|
| H0 | Standalone world, entities, fixed tick, AABB candidate query, software renderer and state hash. | C17 build and deterministic core tests pass. |
| H1 | Reaper combat and sprite-presentation adapters. | Tree-walk/VM policy tests and native policy C tests pass. |
| H2 | Duck user-space host bridge. | Host ABI tests pass; input/window/capability providers remain separately qualified. |
| H3 | Pytyliki and Kaskad optional compute/numeric qualification. | Identical scalar conformance outputs and target evidence. |
| H4 | MEMENTO/Ynifed save and resource metadata. | Transactional persistence, schema migration, provenance and restore tests. |
| H5 | OPlague diagnostics, VentuSample content packs and optional multiplayer/rollback providers. | Read-only telemetry, independent audio lifecycle, authenticated transport and replay/rollback equivalence. |

## Explicit non-goals

Do not duplicate the Duck kernel, Reaper compiler, Pytyliki hardware mechanisms, OPlague device monitor, Kaskad proof engine, MEMENTO persistence system, Ynifed catalog or VentuSample audio pipeline inside HYR. HYR owns the simulation runtime; the ecosystem supplies narrow providers around it.
