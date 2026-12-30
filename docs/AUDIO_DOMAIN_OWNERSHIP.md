# Audio-domain ownership boundary

VentuSample remains the canonical audio-production and offline DSP-authoring project. The game engine adds a narrowly scoped playback exception; it does not move general audio production back into Reaper.

## Ownership

- **VentuSample** owns offline music/SFX generation, DSP authoring and rendering, loudness analysis, pack manifests, genre profiles and PCM-ready content exports.
- **HopeYouRise / HYR Audio** owns game-runtime voice playback, bounded PCM streaming consumption, game mix buses, voice priority, gain/pan and real-time sonic profiles for game effects/music. The mixer is a separate optional C17 library and is not part of the deterministic world tick.
- **Reaper** owns language syntax/runtime and game cue/event policy. It does not become a DAW, audio device host, codec decoder or general-purpose audio renderer.
- **DAK or another trusted platform host** owns device enumeration/open/start/pause/submit/drain/close, callback scheduling, PCM output conversion and device-loss recovery. Physical devices are never opened by the HYR library.

The C17 audio callback consumes bounded commands from one SPSC queue and PCM from caller-owned rings. It must not allocate, access files/devices, lock, wait, log or call host services. Decoding, file I/O and asset access run in host workers before PCM is submitted.

## Compatibility

The historic Reaper audio frontends and duplicate VentuSample tooling remain removed. The game-only mixer is not a replacement for VentuSample and does not duplicate its offline DSP graph, sample authoring or pack tooling. A content pack produced by VentuSample can be resolved by the game host and played through HYR Audio after decoding.

The general-purpose Reaper runtime remains free of a global audio callback, sample renderer, plugin host, or audio device subsystem. The standalone HopeYouRise/HYR game runtime is the explicit bounded exception: it owns game-specific PCM mixing and DSP in user space. DAK owns the PCM endpoint; VentuSample continues to own offline generation, mastering and asset preparation.
