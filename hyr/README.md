# HYR — HopeYouRise Engine v3

HYR is a standalone, embeddable C17 game-runtime library. It can be hosted by Reaper, DAK or another application without granting the engine operating-system privileges.

- generation-qualified world entities and texture handles;
- Q16.16 fixed-step simulation with an all-or-nothing catch-up frame;
- AABB candidate pair queries and a bounded sequential AABB contact solver;
- texture registration over borrowed immutable ARGB8888 buffers;
- BMP BI_RGB 24/32-bit import to ARGB8888;
- one renderer-neutral, stable-layer HyrDrawCommand list;
- deterministic CPU reference rendering for solid/textured sprites;
- canonical field-by-field world hash schema v3;
- caller-owned scene serialization, an edit-command/undo model, snapshot rollback ring and per-player input timeline;
- fixed-capacity PCM16 voice mixer.

- Caller-owned fixed-capacity world storage; no heap allocation in the core.
- World-scoped, generation-checked entity handles; stale and cross-world handles fail closed.
- Q16.16 fixed-step movement with a bounded accumulator and per-frame step budget.
- Layer-masked AABB collision-pair reporting with explicit output-capacity reporting.
- Deterministic ARGB8888 software rectangle renderer with camera transform, zoom, clipping, stable layer order and source-over alpha blending.
- Canonical field-by-field FNV-1a state hash. The hash does not read struct padding and serializes integers in a fixed byte order, so identical logical states produce identical replay evidence on supported C implementations.
- Bounded Carmack-era technique pack in `hyr/techniques.h`: dirty-tile invalidation, fixed-point 2.5D grid ray casting, front-to-back BSP traversal, visplane span merging, PVS bitsets, generation-aware LRU surface/page cache, triangle scan conversion, cubic Bezier tessellation, validated material-pass descriptors, Q16.16 square-root/reciprocal-square-root and trigonometric LUT, 2D software light accumulation, asset-descriptor admission and frame-budget evidence.
- Offline execution policy: network prediction/transport/server discovery and VR timewarp/stereo are not built into the runtime. Self-modifying code is explicitly disabled. GPU stencil shadow volumes remain a future qualified backend capability.

The engine library itself is native C17. Reaper's `.rpr` modules define application/game policy and validation. Duck is a host and platform provider; the engine is not a kernel module.

## Build HYR on its own

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
~~~

The same library is available as a subdirectory of the Reaper build. Public APIs live in the hyr/include/hyr directory.

## Ownership

- **HYR owns:** bounded world/entity runtime, fixed ticks, collision queries, software fallback rendering and the real-time game-audio mixer/DSP core.
- **Reaper owns:** gameplay policy, combat decisions, animation policy, audio event routing and validated device/stream request contracts.
- **DAK owns:** host process/session lifecycle, device enumeration, callback scheduling, PCM transport, input, windows/surfaces, presentation, resource capabilities and recovery. DAK consumes HYR as an unprivileged user-space library; the kernel does not load game code or run game DSP.

## Audio runtime

The C17 audio module provides 64 fixed voice slots, 8 buses, fractional sample-rate conversion, looping/one-shot playback, pitch and pan, gain ramps, bus mute/solo, low-pass filtering, soft saturation, bit-depth reduction and sample-rate character profiles. The callback allocates no memory and takes no blocking locks. See the Audio Engine v1 document under hyr/docs for the API, tests and qualification limits.

## Current scope

The runtime is a bounded engine foundation, not a complete commercial game engine. Graphics device backends, texture/audio asset decoding, scene serialization, an editor, exact console hardware models and platform audio-device providers remain separate implementation and qualification work. Collision and combat ownership boundaries remain explicit.
