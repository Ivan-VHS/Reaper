# HYR — HopeYouRise Engine v3

HYR is a standalone, embeddable C17 2D game-runtime library. It is built independently from the Reaper language toolchain and can be hosted by Reaper, DAK or another application without granting the engine operating-system privileges.

The current capability map and explicit non-goals are in ../docs/HYR_ENGINE_V3.md.

- Caller-owned fixed-capacity world storage; no heap allocation in the core.
- World-scoped, generation-checked entity handles; stale and cross-world handles fail closed.
- Q16.16 fixed-step movement with a bounded accumulator and per-frame step budget.
- Layer-masked AABB collision-pair reporting with explicit output-capacity reporting.
- Deterministic ARGB8888 software rectangle renderer with camera transform, zoom, clipping, stable layer order and source-over alpha blending.
- Canonical field-by-field FNV-1a state hash. The hash does not read struct padding and serializes integers in a fixed byte order, so identical logical states produce identical replay evidence on supported C implementations.
- Separate \`hyr_audio\` runtime for game music, effects and platform-character profiles. It is not called from the simulation tick and does not own the physical audio device.

The engine library is native C17. Reaper's \`.rpr\` modules define application/game policy. DAK is a user-space host and platform provider; the engine is not a kernel module.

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

\`\`\`sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
\`\`\`

The same targets are available as a subdirectory of the Reaper build. Public headers are in \`hyr/include/hyr/\`.

Two backends execute the same list:

**HYR owns:** world state, entity lifecycle, fixed ticks, engine-level collision queries, software fallback rendering and game audio mixing/effects.

**Reaper owns:** game rules, combat/move profiles, AI decision policy, application composition, audio cue policy and script-level contracts.

**VentuSample owns:** offline music/SFX generation, DSP authoring, pack manifests, loudness analysis and content exports. HYR consumes decoded PCM views/streams; it does not embed the VentuSample authoring application or codecs.

**DAK / platform host owns:** process/session lifecycle, input-device acquisition, window/surface ownership, audio device and callback scheduling, output conversion, resource capabilities, packaging and recovery. The host feeds decoded music into caller-owned HYR stream rings and forwards rendered float32 frames to the approved device provider.

Use hyr_rigidbody_set to mark an entity static, dynamic or kinematic. hyr_physics_solve applies bounded AABB contact impulses, restitution, friction and positional correction. hyr_physics_advance runs it after each fixed simulation tick.

The current runtime is a bounded foundation, not a complete commercial engine. The audio module is a callback-safe mixer and profile processor, not a hardware emulator, plugin host, codec suite, speaker renderer or device driver. It does not provide cycle-accurate proprietary console DAC models, HRTF/3D spatialization, convolution reverb, native WASAPI/ALSA/CoreAudio/DAK device backends, or codec decoding. The host/asset pipeline owns decoding and device lifecycle. GPU rendering, texture decoding, scene serialization, editor integration, network transport and rollback remain separate work.

## Audio

- Simulation time advances only through fixed ticks.
- Integer Q16.16 values are authoritative; rendering cadence does not alter simulation time.
- Entity handles include world ID, slot and generation.
- Collision pair order is stable by entity slot.
- State hashing is canonical and excludes memory padding.
- Audio commands are consumed at block boundaries through a single-producer/single-consumer queue; the callback does not access simulation state.
- Audio output is not part of the deterministic world-state hash. Audio device scheduling and floating-point DSP are presentation behavior, not authoritative simulation state.
