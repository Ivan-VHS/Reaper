# HopeYouRise Audio Runtime v2

**Gameplay event schema:** `hope-you-rise.audio/v1`  
**Provider API:** `ventusample.game-audio/v1`  
**Policy owner:** Reaper  
**PCM mixer owner:** VentuSample  
**Physical device owner:** Duck or another trusted host  
**Simulation mode:** deterministic local/offline; audio presentation never changes combat state.

## Ownership

HopeYouRise does not contain an audio renderer, mixer, DSP callback or device API. Its Reaper policy validates cue IDs, event kinds, sequence numbers, buses, priority, gain and pan. The game runtime emits a bounded event to the host.

VentuSample provides the native game-audio PCM implementation through `include/ventusample/game_audio.h`. The C11 provider owns fixed voice and bus state, sample-rate conversion, render-block mixing and audio runtime telemetry. The host resolves approved cue IDs to immutable decoded PCM data and retains each buffer until all referencing voices and queued commands have completed.

Duck or another trusted host owns physical device discovery, stream lifecycle, callback scheduling, output conversion, device-loss recovery and hardware qualification. Neither Reaper nor HYR accesses hardware directly.

## Event flow

1. The game policy maps a combat/UI/stage event to a cue ID, bus, priority, gain and pan.
2. Reaper validates the event against `hope-you-rise.audio/v1`; event sequence numbers must increase monotonically.
3. The host resolves the cue ID to a bounded immutable PCM clip and submits commands through `ventusample.game-audio/v1`.
4. The audio callback invokes `ventu_game_audio_render_f32` with a preallocated interleaved output buffer.
5. The host converts or submits that block to its negotiated device stream.

## Runtime bounds

The VentuSample provider exposes 64 voices, 8 buses, a 256-command SPSC queue, and render blocks up to 2,048 frames. It accepts mono/stereo floating-point PCM clips with supported sample rates from 8 kHz through 192 kHz. Voice and bus controls are bounded commands; the render callback performs no heap allocation, blocking locks, filesystem access or device I/O.

Clip buffers are borrowed and immutable. Their storage must remain alive until active voices are stopped and no queued play command can refer to them. Control calls have one serialized producer; the render function is the single queue consumer.

## Failure isolation

A rejected or full command queue increments provider telemetry and returns an explicit status. The simulation does not wait for the audio thread, does not roll back a tick and does not alter combat state. Missing assets, unavailable devices and stream failures degrade presentation only.

## Build and qualification

The native provider is built and tested in `Ivan-VHS/VentuSample` by the `ventusample-game-audio-runtime` CTest. The HopeYouRise Reaper test validates event schema, sequence ordering and provider ownership in both tree-walk and VM execution.

Unit tests do not certify hard real-time behavior or physical latency. Each host/device combination must separately qualify callback deadlines, underruns/xruns, stream teardown, hot-unplug and output conversion.
