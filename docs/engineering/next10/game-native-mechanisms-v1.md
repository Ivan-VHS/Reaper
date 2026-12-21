# NEXT-10 — Reaper game-native mechanisms v1

**Task:** add source-level game mechanisms and trusted host ABI surfaces for GPU, 2D physics, audio devices, focused input, networking, authentication and durable snapshots.
**Branch:** feat/game-engine-roadmap-reaper-100
**Primary language:** Reaper (.rpr) for gameplay policy and deterministic domain algorithms. C17 is limited to the existing native host-dispatch ABI boundary required by the repository's language gate.
**PR:** [#941](https://github.com/Ivan-VHS/Reaper/pull/941)

## Known / Inferred / Unknown

**Known**
- Reaper Game Forge owns the 24 game-domain contracts, with GPU/audio/physics/host operations delegated or evidence-gated.
- Reaper System Runtime ABI v1 already exposes focused input, network sockets, HMAC-SHA256, host entropy, filesystem handles and desktop surface commit through an explicit capability-gated callback.
- The source-language runtime cannot acquire ambient OS, GPU, audio, network, cryptographic or durable-storage authority.
- Pytyliki owns generic native mechanisms; DAK/trusted hosts own OS, kernel, drivers and privileged device endpoints.
- Current source-level bindings for every System Runtime ABI operation are not complete.

**Inferred**
- A useful Reaper increment can implement the deterministic 2D solver and strict request/response/state contracts, while extending the native dispatch catalogue for bounded GPU/audio/sync operations.
- Reaper can safely consume host-issued opaque handles and verification results only after schema, generation, capability and replay checks.

**Unknown**
- Which concrete GPU/audio/input/network/storage host adapters will be deployed, their target OS APIs, driver versions, latency limits and actual device availability.
- Whether any target host provides durable fsync/atomic-replace guarantees or a cryptographic key store with the documented semantics.

## Rolling horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Reconcile Game Forge, System ABI and workstream ownership | Exact current contracts and AGENTS.md inspected | Keep native/OS ownership out of Reaper source | High | Verified |
| 2 | Extend the existing host ABI for GPU/audio and durable filesystem sync | Stable operation IDs, separate capability bits, count/lookups and denial tests | Do not expose GPU reset or global input | High | In progress |
| 3 | Implement deterministic 2D rigid-body solver in Reaper | Fixed-point OBB bodies, integration, SAT, angular impulses, friction and positional correction; tests include fixed wall collision, tangential friction and off-centre torque | Broad-phase, other shapes, CCD, joints and 3D remain out of v1 | Medium | In progress |
| 4 | Implement Reaper GPU command/resource and frame contracts | Reaper device, resource, frame, command, byte-budget and fence validators; C17 GPU_INFO/GPU_RESOURCE/GPU_SUBMIT dispatch IDs | A real Vulkan/D3D/Metal adapter and device run remain external | High | In progress |
| 5 | Implement audio-device session and buffer contracts | Reaper format/period/queue validation, stream lifecycle, AUDIO_DEVICE dispatch IDs | Real WASAPI/CoreAudio/ALSA callback and underrun tests remain host-side | High | In progress |
| 6 | Implement focused system-input, network and HMAC authentication policy | Reaper focus-generation event state, bounded session/packet/replay checks, opaque key handle and exact HMAC context result binding | Actual input broker, sockets, key provider and cryptographic vectors remain external | High | In progress |
| 7 | Implement transactional durable snapshot protocol | Reaper snapshot state machine plus fs.sync/fs.sync_directory/fs.atomic_replace host operations | Actual fsync semantics and power-loss recovery need a real storage adapter | High | In progress |
| 8 | Add positive, malformed, negative, boundary and deterministic fixtures | Reaper fixture is registered; C test checks 67 dispatch operations and capability denial; 21 cases map to 21 requirements | No source fixture or C regression has run yet in this execution environment | Medium | In progress |
| 9 | Update docs, requirement traceability and maturity states | Docs, Game Forge and roadmap maturity updated; all 21 fixtures have a requirement mapping, no duplicate IDs or orphan cases | Keep partial/delegated states honest | High | Verified |
| 10 | Run CI, review diff and report target gates | PR #941 remains open and mergeable; CI jobs must conclude green before merge; real target adapters require separate hardware evidence | All current GitHub Actions jobs are queued/pending; local clone failed because github.com DNS was unavailable | Medium | In progress |

## Evidence log

- Repository boundary and native host ABI inspected on the current PR head.
- Work starts on the existing PR #941 branch; no direct main writes or merges.
- Reaper now contains the bounded Q16.16 2D OBB solver; GPU/audio/focused-input/network/HMAC/durable-store request contracts; and 15 additive C17 host-dispatch operations (five GPU, seven audio, three durable-filesystem).
