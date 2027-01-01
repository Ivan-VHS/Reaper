# HopeYouRise / HYR engine integration v1

## Decision

HopeYouRise is the game and HYR is its standalone engine runtime. Reaper and DAK are consumers/providers around the engine, not owners of the HYR simulation core.

## Responsibility map

| Layer | Canonical owner | Contract |
|---|---|---|
| World, entity lifecycle, fixed tick, AABB pair query, software rendering | HYR | C17 library API |
| Combat decision rules, attack/cancel windows, contact adjudication, AI policy | Reaper | C17 bounded domain library plus `.rpr` policy contracts |
| Sprite atlas/clip timing, animation events and presentation policy | Reaper + HYR renderer | bounded atlas/presentation adapter |
| Audio authoring, DSP, mixing, mastering and playback | VentuSample | Sole audio subsystem and authoring boundary |
| Device input, monotonic clock, window/surface lifecycle, present, session rights | DAK host services | versioned host callback ABI |
| Privileged device access, memory isolation and process lifecycle | DAK kernel, when implemented | kernel-owned capability and process services |

## Frame and content pipelines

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
Renderer-neutral frame presentation (independent of simulation tick) + software render or qualified future renderer
            |
            v
DAK-owned surface presentation
```

VentuSample exported content -> versioned manifest -> host asset delivery -> HopeYouRise content identifiers

\`\`\`

The simulation does not read input devices, open files, allocate OS objects, create windows or make network requests. The host owns input acquisition, window lifecycle and platform services. HYR contains no audio callback, player or playback runtime.

- HYR is independently buildable through its own CMake project and has a native C17 static library target.
- Reaper composes HYR with independently tested combat and sprite-presentation libraries and ships `.rpr` combat/presentation policy modules.
- The state hash is a deterministic replay diagnostic. It is not a cryptographic attestation.
- DAK has a user-space host bridge contract and conformance tests. It does not load HYR into the kernel or claim a running native game session.

## Maturity

| Capability | Status |
|---|---|
| Fixed-step world and entity lifecycle | implemented in HYR |
| AABB candidate query | implemented in HYR; no response solver |
| Software rectangle fallback renderer | implemented in HYR; no texture backend |
| Carmack-era bounded CPU techniques | implemented/adapted subset; network, VR and GPU-only items remain disabled or host-owned |
| Canonical world-state hash | implemented in HYR |
| Combat decision/contact policy | implemented as Reaper native policy library; trusted physics evidence remains a host obligation |
| Sprite clip/presentation policy | implemented as Reaper native policy library; pixel decoding/provider remains separate |
| DAK input/window/present host adapter | host bridge only; concrete providers remain required |
| Audio production, DSP, mixing and playback | exclusively VentuSample-owned; no HYR runtime module |
| Native GPU, scene/save, asset manager, editor, online PvP/rollback | roadmap / not claimed |

