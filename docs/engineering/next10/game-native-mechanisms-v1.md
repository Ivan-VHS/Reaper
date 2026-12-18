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
| 3 | Implement deterministic 2D rigid-body solver in Reaper | Fixed-point OBB bodies, integration, SAT, angular impulses, friction and positional correction | Bound body count and every numeric field; reject malformed worlds | Medium | Ready |
| 4 | Implement Reaper GPU command/resource and frame contracts | Validated target, frame, resource, pipeline and fence records | Host owns device/driver submission | High | Ready |
| 5 | Implement audio-device session and buffer contracts | Device config, generations, bounded PCM periods and lifecycle transitions | No real-time callback is run by the Reaper interpreter | High | Ready |
| 6 | Implement focused system-input, network and HMAC authentication policy | Focus-bound events, bounded packet envelopes, replay window, opaque key handles and verified host result | No global input capture; no home-grown crypto | High | Ready |
| 7 | Implement transactional durable snapshot protocol | WAL sequence, sync acknowledgement, atomic publish and crash-recovery decisions | Never claim durable commit from a write acknowledgement | High | Ready |
| 8 | Add positive, malformed, negative, boundary and deterministic fixtures | Tree-walk/VM conformance manifest + C host ABI regression tests | Reference-runtime pass is not device qualification | Medium | Ready |
| 9 | Update docs, requirement traceability and maturity states | Every new conformance case mapped; host limitations explicit | Avoid promoting descriptors to implementations | High | Ready |
| 10 | Run CI, review diff and report target gates | CI green plus external host qualification evidence for any actual device claim | Queued checks remain unverified; report exact blockers | Medium | Predicted |

## Evidence log

- Repository boundary and native host ABI inspected on the current PR head.
- Work starts on the existing PR #941 branch; no direct main writes or merges.
- The Reaper layer will implement algorithms, validators, protocol state and typed host requests. Actual GPU/audio drivers, OS input acquisition, socket execution, key custody, fsync and kernel calls remain trusted adapter responsibilities until their target implementations and integration tests exist.
