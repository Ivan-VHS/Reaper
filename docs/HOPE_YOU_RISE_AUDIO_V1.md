# HopeYouRise Game Audio Integration v2

HopeYouRise owns gameplay sound intent and event policy. It does not contain a PCM mixer or an audio-device callback.

## Contract split

- **Reaper:** validates `hope-you-rise.audio/v1` cue events, bus assignment, parameter bounds and monotonic sequence ordering.
- **HYR:** advances deterministic simulation and exposes gameplay events; no audio implementation is linked into the game runtime.
- **VentuSample:** owns the C11 `ventusample.game-audio/v1` provider, decoded-clip voice mixing, buses, sample-rate conversion and output-buffer rendering.
- **Duck / trusted host:** resolves cue IDs to immutable PCM buffers, manages physical devices and schedules the device callback.

The existing multitrack workstation engine, game-audio provider and offline authoring tools all live inside VentuSample. No audio source or public audio ABI is duplicated in Reaper/HYR.

## Runtime constraints

The provider uses fixed storage: 64 voices, 8 buses, a 256-entry SPSC command queue and a maximum render block of 2,048 frames. Clips are borrowed immutable mono/stereo float buffers. The host guarantees their lifetime until every active voice and queued play command has released them.

The audio callback is allocation-free, lock-free at the application boundary and contains no filesystem or device operations. Device conversion and stream lifecycle remain host responsibilities.

## Product boundary

Gameplay policy may request music, fighter voice, impact, movement, ambience, UI and cinematic cues. A failed or unavailable audio request never blocks a simulation tick. Audio time and rendering are presentation concerns; combat and deterministic replay state remain authoritative.
