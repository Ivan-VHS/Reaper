# HYR — HopeYouRise Engine v4

HYR (HopeYouRise Engine) is a standalone, embeddable C17 runtime library for deterministic simulation, scene transforms, collision queries, audio mixing and renderer-neutral presentation. It builds independently from the Reaper language toolchain and can be hosted by Reaper, Duck or another application without granting the engine operating-system privileges.

- generation-qualified world entities and texture handles;
- Q16.16 fixed-step simulation with an all-or-nothing catch-up frame;
- AABB candidate pair queries and a bounded sequential AABB contact solver;
- texture registration over borrowed immutable ARGB8888 buffers;
- BMP BI_RGB 24/32-bit import to ARGB8888;
- one renderer-neutral, stable-layer HyrDrawCommand list;
- deterministic CPU reference rendering for solid/textured sprites;
- canonical field-by-field world hash schema v3;
- caller-owned scene serialization, an edit-command/undo model, snapshot rollback ring and per-player input timeline;

The core has no ambient filesystem, network, process, audio-device or privileged operating-system access. Scene storage and simulation buffers are caller-owned and bounded.

The engine library itself is native C17. Reaper's `.rpr` modules define application/game policy and validation. Duck or another host owns platform services; the engine is not a kernel module.

HYR deliberately does not ship an audio mixer, DSP runtime, device callback or sound-file decoder. Sound remains a presentation side effect and never changes combat state, simulation ticks or deterministic replay.

## Build
```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

The same library is available as a subdirectory of the Reaper build. The core APIs are in `hyr/include/hyr/hyr.h`, `hyr/include/hyr/hyr_scene.h`, `hyr/include/hyr/hyr_collision.h`, `hyr/include/hyr/audio.h` and `hyr/include/hyr/hyr_render_plus.h`. The compatibility header `hyr/hyr_audio.h` forwards to the canonical float32 audio API. The standard build includes simulation, transforms, physics, collision, animation, rollback, scene serialization, texture registry and render-technique catalog. Optional integrations can be enabled with `-DHYR_BUILD_SDL_HOST=ON` (SDL2 required) and `-DHYR_BUILD_IMAGE_CODECS=ON` (JPEG, PNG, pkg-config and libwebp required).

Optional image codecs (libpng, libjpeg and libwebp): `-DHYR_ENABLE_IMAGE_CODECS=ON`.

Sanitizers can be enabled with `-DHYR_ENABLE_SANITIZERS=ON` on supported GCC/Clang builds.

## Audio ownership

HYR contains no PCM mixer, DSP callback or audio-device provider. Reaper owns deterministic gameplay cue policy; VentuSample owns the `ventusample.game-audio/v1` PCM voice provider; Duck or another trusted host owns physical device lifecycle and callback submission. Audio is presentation-only and cannot mutate simulation state.

## Current scope

HYR is a bounded game-runtime foundation, not a complete commercial game engine. The 3D path is a native CPU renderer and does not provide a qualified Vulkan/Direct3D/Metal/WebGPU backend, shader pipeline or GPU resource recovery. The optional SDL2 adapter supplies accelerated 2D presentation and a window and input provider only; the optional codec adapter decodes PNG/JPEG/WebP buffers. Full asset streaming, scene-editor UI, game-specific content and the complete release pipeline remain host/application deliverables. The AABB solver is deliberately limited and does not adjudicate combat; Reaper retains game/combat policy.

## Determinism contract

- Simulation time advances only through fixed ticks.
- Integer Q16.16 values are authoritative; rendering cadence does not alter simulation time.
- Entity handles include world ID, slot and generation.
- Collision pair order is stable by entity slot.
- State hashing is canonical and excludes memory padding.
- Host input must be normalized, ordered and supplied for an identified simulation tick.

A hash is a divergence detector, not an authentication signature or anti-cheat proof.


## Agent runtime

The `hyr_ai` static library adds deterministic Behavior Trees, bounded GOAP planning, Utility AI selection, round-robin agent scheduling, four-way grid A* navigation and a guarded external LLM/RL proposal boundary. It reuses `HyrHandle` and caller-owned scratch memory; inference, Python, network clients and model weights remain outside the fixed-step runtime.

- Behavior graphs: maximum 64 nodes; cycles and invalid node arity are rejected.
- GOAP: maximum 32 actions and 256 explored states; positive costs and stable action IDs.
- Navigation: at most 4,096 cells with deterministic neighbour ordering.
- Scheduling: up to 128 generation-qualified agents per call.
- Model bridge: exact tick, actor generation and game-provided legal-action allowlist; rejected proposals use the declared deterministic fallback.

See [AI Agent Runtime v1](docs/AI_AGENT_RUNTIME_V1.md) and [Ecosystem Adapters v2](../../docs/HYR_ECOSYSTEM_ADAPTERS_V2.md). The AI runtime is a reusable decision substrate, not a built-in LLM or RL inference engine.
