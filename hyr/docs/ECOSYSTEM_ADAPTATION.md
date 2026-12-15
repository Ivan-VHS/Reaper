# HYR ecosystem adaptation

This first HYR delivery is intentionally a bounded, working native slice, not a blind merge of every repository.

| Repository | Useful contribution | HYR treatment |
|---|---|---|
| Reaper | Game Forge contracts, Reaper language orchestration, strict C17 test/build policy | Policy adapter lives in `backend/hope_you_rise.rpr`; Reaper remains the language/domain owner. |
| DAK | Fixed-step world model, generation-qualified entities, explicit host/OS ownership | Adapted as a small standalone world API; no OS or audio internals copied. |
| OPlague | Read-only hardware and performance diagnostics | Future metrics provider; no driver, power or registry mutation in HYR. |
| Pytyliki | Native ABI, bounded memory and hardware-provider discipline | Kept at the device-provider boundary; no privileged device access inside the game core. |
| Kaskad | Formal preconditions, bounded work and evidence discipline | Applied as API capacity checks and explicit implementation maturity. |
| Kungen | Maai as relational spatial context | Candidate gameplay data/profile only; no combat doctrine is embedded. |
| MEMENTO | Versioned persistence and recovery concepts | Deferred until save/replay schema and migrations are defined. |
| Ynifed | Storage/resource lifecycle concepts | Deferred behind a stable resource-provider ABI. |
| SAM | Bounded AI/agent execution concepts | Deferred; no model or inference runtime is needed by this first core. |
| VentuSample | Audio/DSP engine | Deliberately excluded; any later audio integration remains VentuSample-owned. |
| Ponble | Repository metadata only in inspected default branch | No executable implementation was available to adapt. |

## Current implementation and evidence

The standalone C17 module implements world-scoped generation-qualified entity handles, caller-owned fixed-capacity storage, Q16.16 fixed-step motion with tick-level overflow preflight, layer-masked AABB pair reporting with required-capacity reporting, and an ARGB8888 software rectangle renderer with checked destination-buffer sizing, camera offset, zoom, clipping, straight-alpha source-over composition and stable layer order. `cmake -S hyr -B build/hyr`, `cmake --build build/hyr` and `ctest --test-dir build/hyr --output-on-failure` are the acceptance commands.

Texture/asset streaming, narrow-phase collision response, 3D rasterization, GPU submission/presentation, input-device acquisition, scene serialization, animation, navigation, networking and an editor are not implemented in this increment. GPU backend names or hardware descriptions are never treated as proof of a usable device.
