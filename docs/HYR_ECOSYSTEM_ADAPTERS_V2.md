# HopeYouRise — ecosystem adapters v2

**Registry:** `hope-you-rise.ecosystem-adapter-registry.v1`  
**Engine owner:** Reaper / `hyr/`  
**Runtime:** ISO C17; deterministic fixed-step simulation  
**Scope:** 12 accessible Ivan-VHS repositories

## Design decision

The 50-engine list is treated as an architecture survey, not a dependency list. HYR does not vendor Godot, Unreal, O3DE, Unity, Bevy, Recast, ORCA, Gymnasium or PettingZoo code. Their useful architectural patterns are represented by small, explicit analogues: provider boundaries, ECS-compatible caller-owned records, Behavior Trees, GOAP, Utility AI, A* navigation, a host boundary, and external policy adapters.

This keeps one engine, one world model and one canonical render command pipeline. Optional host and codec integrations remain independent build targets; Reaper owns game policy; DAK or another trusted user-space host owns operating-system services and device sessions.

## Adapter map

| Repository | Adapter responsibility | Current maturity |
|---|---|---|
| Reaper | C17 HYR runtime, Reaper game policy, deterministic AI primitives | Implemented; full build qualification pending |
| DAK | Host lifecycle, monotonic clock, normalized input, surface/audio/device capabilities | Existing C17 host and render-snapshot contracts |
| Pytyliki | Render/resource descriptor admission and future qualified graphics-provider validation | Existing C11 validation leaf; no GPU submission claimed |
| Potreby | Game client, fighter presentation and authoritative combat state | Contract only; its combat state is not duplicated in HYR |
| OPlague | Read-only runtime metrics and static subsystem audit | Contract only; no device mutation |
| VentuSample | Offline music/SFX authoring and approved PCM handoff | Contract only; no duplicate DSP/audio authoring in HYR |
| Kaskad | Deterministic arithmetic oracle, replay/path/planner property checks | Contract only; tests do not replace production simulation |
| SAM | Author-time multi-agent task orchestration, receipts and CI/release gates | Contract only; no runtime model authority |
| Kungen | Training/practice scenarios, session metadata and bounded exercise fixtures | Contract only |
| DIND | Offline scene, motion, camera and visual asset preparation | Contract only; no model call in fixed tick |
| Noi | Offline texture/LUT/color preparation and validated post-process descriptors | Contract only |
| Builder-UPT | Reproducible engine configure/build/test/package workflows and artifact hashes | Contract only |

The corresponding repository-local manifest is `integrations/hyr/adapter.v1.json`. All manifests follow `hyr/contracts/hyr-ecosystem-adapter.v1.schema.json`.

## Data flow

```text
VentuSample / DIND / Noi / Kungen
        | offline, versioned, hashed assets and scenarios
        v
DAK host -> HYR world + render / simulation services <- Potreby game policy
        |                                 ^
        | generation-bound snapshots      | legal actions + deterministic rules
        v                                 |
Reaper / HYR RenderIR + BT / GOAP / Utility / A*
        |
        +-- external LLM/RL provider -> action proposal only
        |                                |
        |                        tick + actor generation +
        |                        legal-action validation
        |                                |
        +---------------------- deterministic fallback
        |
        v
Pytyliki provider validation -> qualified host presentation
        |
        +--> OPlague read-only evidence
        +--> Kaskad oracle/property checks
        +--> SAM CI/release orchestration
        +--> Builder-UPT reproducible packaging
```

## Integration rules

1. No second copy of HYR's world, renderer, physics, rollback, or agent algorithms is created in a peer repository.
2. A game product such as Potreby retains its own combat authority; the engine consumes a presentation snapshot or an explicitly owned HYR world, never two mutable authorities for one match.
3. DAK host integration stays in unprivileged user space. It may use device capabilities explicitly granted by its host; HYR itself has no ambient device, filesystem, process or network permissions.
4. Pytyliki can validate provider metadata and render/resource batches. Its current validator is not a GPU renderer, swapchain, shader compiler, or neural inference engine.
5. LLM/RL providers are asynchronous and advisory. They cannot send executable code or arbitrary tools into a simulation tick; all actions are allowlisted and versioned.
6. OPlague observes; Kaskad checks; SAM orchestrates at author/release time; Builder-UPT builds and packages. These domains do not become runtime game-engine dependencies.
7. Audio authoring remains in VentuSample. HYR's PCM mixer is playback runtime only.
8. Every status change from `contract-only` to `implemented` requires source implementation, targeted tests and evidence from the host/CI. A manifest is not proof of execution.

## Verification

The registry is machine-readable. Each adapter manifest identifies implementation paths and the exact local verification command or test target. The engine's native CTest matrix is the first gate; target-specific GPU presentation, network transport, AI inference and release certification require separate evidence and are not inferred from CPU tests.
