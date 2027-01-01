# HopeYouRise / HYR engine integration v1

## Product decision

HopeYouRise is the game product. HYR is its standalone engine runtime. Reaper and Duck are consumers/providers around the engine, not owners of the HYR simulation core.

## Responsibility map

| Layer | Canonical owner | Contract |
|---|---|---|
| World, entity lifecycle, fixed tick, AABB pair query, software rendering | HYR | Standalone C17 library API |
| Combat decisions, attack/cancel windows, contact adjudication and AI policy | Reaper | C17 policy library and `.rpr` contracts |
| Sprite atlas/clip timing, animation events and presentation policy | Reaper + HYR renderer | Bounded atlas/presentation adapter |
| Runtime mixing, SFX voices, decoded music streams and platform-character DSP | HYR Audio | Independent C17 user-space mixer library; outside world simulation |
| Device input, monotonic clock, window/surface lifecycle, presentation and session rights | Duck host services | Versioned user-space host ABI |
| Privileged device access, process lifecycle and memory isolation | Duck kernel, as native services mature | Kernel-owned capability and process services |

## Frame and audio pipelines

The frame pipeline remains clocked by the host and advances HYR only through fixed ticks. Audio has an independent device callback clock and consumes queued commands plus already-decoded PCM; it never advances world ticks. Device access and codec decoding stay in replaceable host/decoder providers.


```text
Duck host clock + input provider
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
Duck-owned surface presentation
```

The simulation must not acquire keyboard/controller state, open files, allocate operating-system objects, create windows or make network requests. Those operations belong to explicit host adapters.

## Current delivery

- HYR is independently buildable through its own CMake project and has a native C17 static-library target.
- Reaper composes HYR with independently tested combat and sprite-presentation libraries and ships `.rpr` policy modules.
- The canonical state hash is a replay divergence diagnostic. It is not a cryptographic attestation or anti-cheat proof.
- Duck's adapter is a host-side contract; concrete input, window and present providers remain separate work.
- HYR Audio provides callback-side mixing and platform-character DSP; device discovery, codecs, device-loss recovery and hardware qualification are not included in the core.
- Engine source remains a user-space dependency. It is not copied into or loaded by the Duck kernel.

## Maturity

| Capability | Status |
|---|---|
| Fixed-step world and entity lifecycle | Implemented in HYR |
| AABB candidate query | Implemented; no response solver |
| Software rectangle fallback renderer | Implemented; no texture backend |
| Canonical world-state hash | Implemented |
| Combat decision/contact policy | Implemented as Reaper native policy; trusted physics evidence remains a host obligation |
| Sprite clip/presentation policy | Implemented as Reaper native policy; pixel decoding/provider remains separate |
| Duck input/window/present bridge | Host contract and adapter only |
| HYR Audio mixer, bounded voices, PCM streaming and profile DSP | Implemented as separate C17 core with native tests; host device and codec providers remain separate |
| Native GPU, scene/save, asset manager, editor, online PvP/rollback | Not yet implemented |

