> Historical v1 design baseline. The current runtime contract is [HYR Engine v2](HYR_ENGINE_V2.md); use that document for the current API and supported capabilities.

# HopeYouRise / HYR engine integration v1 — historical

## Product decision

HopeYouRise is the game product. HYR is its standalone engine runtime. Reaper and DAK are consumers/providers around the engine, not owners of the HYR simulation core.

## Responsibility map

| Layer | Canonical owner | Contract |
|---|---|---|
| World, entity lifecycle, fixed tick, AABB pair query, software rendering | HYR | Standalone C17 library API |
| Combat decisions, attack/cancel windows, contact adjudication and AI policy | Reaper | C17 policy library and `.rpr` contracts |
| Sprite atlas/clip timing, animation events and presentation policy | Reaper + HYR renderer | Bounded atlas/presentation adapter |
| Device input, monotonic clock, window/surface lifecycle, presentation and session rights | DAK host services | Versioned user-space host ABI |
| Privileged device access, process lifecycle and memory isolation | DAK kernel, as native services mature | Kernel-owned capability and process services |

## Frame pipeline

```text
DAK host clock + input provider
            |
            v
ordered / generation-bound input batch
            |
            v
Reaper policy admission and fixed-tick decisions
            |
            v
HYR world advance / collision candidate query
            |
            v
Reaper combat resolution against trusted contact evidence
            |
            v
HYR software render or a qualified future renderer
            |
            v
DAK-owned surface presentation
```

The simulation must not acquire keyboard/controller state, open files, allocate operating-system objects, create windows or make network requests. Those operations belong to explicit host adapters.

## Current delivery

- HYR is independently buildable through its own CMake project and has a native C17 static-library target.
- Reaper composes HYR with independently tested combat and sprite-presentation libraries and ships `.rpr` policy modules.
- The canonical state hash is a replay divergence diagnostic. It is not a cryptographic attestation or anti-cheat proof.
- DAK's adapter is a host-side contract; concrete input, window and present providers remain separate work.
- Engine source remains a user-space dependency. It is not copied into or loaded by the DAK kernel.

## Maturity

| Capability | Status |
|---|---|
| Fixed-step world and entity lifecycle | Implemented in HYR |
| AABB candidate query | Implemented; no response solver |
| Software rectangle fallback renderer | Implemented; no texture backend |
| Canonical world-state hash | Implemented |
| Combat decision/contact policy | Implemented as Reaper native policy; trusted physics evidence remains a host obligation |
| Sprite clip/presentation policy | Implemented as Reaper native policy; pixel decoding/provider remains separate |
| DAK input/window/present bridge | Host contract and adapter only |
| Native GPU, audio, scene/save, asset manager, editor, online PvP/rollback | Not yet implemented |

