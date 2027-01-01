# HopeYouRise / HYR engine integration v2

## Decision

HopeYouRise is the game product; HYR is its deterministic 2D engine foundation. Reaper owns game-domain policy. DAK supplies platform services. VentuSample is the only audio production and DSP owner in the portfolio.

## Responsibility map

| Layer | Canonical owner | Contract |
|---|---|---|
| World/entity lifecycle, fixed ticks, AABB collision, physics, scene state and rollback | HYR | Bounded C17 engine API |
| Combat decisions, attack/cancel windows, AI rules, deterministic sound-cue intent | Reaper | `.rpr` policy plus tested bounded adapters |
| Animation/presentation policy and renderer-neutral draw commands | Reaper + HYR | Versioned policy and C17 presentation API |
| Sound production, synthesis, DSP, mixing, editing and PCM export | VentuSample | Canonical audio project/render pipeline |
| PCM output, device negotiation, callback lifecycle and device-loss recovery | DAK user space | `dak.hope-you-rise.pcm-output/v2` |
| Privileged device isolation and process lifecycle | DAK kernel, when implemented | Kernel capability/process services |

## Data paths

```text
DAK clock/input provider
        |
        v
Reaper game policy -> HYR fixed-step simulation -> deterministic event stream
        |                                         |
        +-> presentation policy -> HYR draw list -> DAK renderer/window host
        |
        +-> sound cue intent -> host asset lookup
                                  ^
                                  |
VentuSample project -> DSP/offline render -> immutable PCM assets
                                  |
                                  v
                  DAK PCM-output host -> negotiated device stream
```

The PCM-output bridge performs format conversion only. Sample-rate conversion, mixing, effects, file decoding and asset preparation remain outside HYR and belong to VentuSample's production pipeline or a separately qualified host facility. Audio failure degrades to silence and must not mutate game state.

## Verification and maturity

HYR builds independently as a C17 static library. Optional adapters are isolated behind explicit CMake options. The default engine build requires no SDL2 or image-codec packages. The game remains foundation-stage until a complete frontend, production assets, renderer qualification, persistent sessions and target-device evidence exist.
