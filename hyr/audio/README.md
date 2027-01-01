# HYR Audio Engine v1

A standalone C17 real-time mixer, decoded-PCM streaming path and platform-character DSP layer for HopeYouRise. The audio subsystem is deliberately separate from the deterministic HYR world simulation.

## Build and test

Build as part of HYR:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Build the audio subsystem alone:

```sh
cmake -S hyr/audio -B build/hyr-audio -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr-audio --parallel
ctest --test-dir build/hyr-audio --output-on-failure
```

Link `hyr_audio` and include `hyr/audio.h`. The game host calls `hyr_audio_render` from its device callback and submits commands from one game/control thread.

## Runtime contract

- The render path performs no heap allocation, file I/O, system calls, or mutex locking.
- One control/game thread produces commands; one device callback consumes them (SPSC). The command queue is bounded at 256 operations and reports backpressure rather than overwriting pending commands.
- Up to 64 voices can be configured. Mixing output is interleaved stereo float32.
- Small/short sound effects can use immutable, caller-owned, predecoded float32 PCM clips. Keep each clip and sample memory alive while a voice may reference it.
- Long-form music can use `HyrAudioStream`: a background decoder writes predecoded PCM into a caller-owned power-of-two ring buffer; one audio voice consumes it without blocking. Underflow is counted in `HyrAudioStats`.
- The host owns device discovery, device lifecycle, callback scheduling and output-format negotiation. No codec or OS device backend is bundled in v1.
- Game simulation time and state do not depend on the audio callback cadence.

## Platform-character profiles

`STUDIO`, `NEXTGEN`, `NEXTGEN_HIFI`, `CD_CONSOLE`, `16BIT_CONSOLE`, `ARCADE_PCM`, and `8BIT_PORTABLE` model practical output characteristics with sample-rate reduction, bit-depth quantization, deterministic TPDF dither, two-stage low-pass filtering, mono fold-down and stereo-width control. They are creative compatibility profiles, not cycle-accurate emulations of named console DSP silicon.

## Voice and master processing

Each voice has gain, pitch, pan, optional low-pass filtering, saturation and looping. Voice/master gain changes and stops can be ramped to reduce clicks. The master stage applies the selected platform profile and a bounded soft limiter. Runtime profile changes are queued to the audio thread.

## Qualification boundary

The C17 mixer and streaming ring are independently buildable and covered by native tests. This is not yet a complete hardware audio stack. Before marking a shipped game build production-qualified, integrate a host device provider for each target OS, add and license the chosen file decoder, connect its background worker to `HyrAudioStream`, verify device-loss/underrun recovery, and run latency/CPU/peak-memory and long-session tests on actual target hardware. Linear interpolation and the current lightweight filters are the v1 reference path; higher-quality resampling, effect racks and measured platform-specific tuning are separate qualification work.