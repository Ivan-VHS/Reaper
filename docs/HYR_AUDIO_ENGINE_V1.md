# HYR Audio Engine v1 — runtime contract

## Purpose and ownership

HYR Audio is a separate C17 static library for HopeYouRise. It handles game music, streamed decoded PCM and real-time sound-effect voices without adding device state, file I/O or callback timing to the deterministic world simulation.

The host owns device discovery, opening/closing devices, callback scheduling and output-format negotiation. A decoder worker owns file/container parsing and feeds PCM into the engine. The mixer owns voice scheduling and DSP. No device driver, codec, or third-party runtime is embedded in the simulation core.

## Runtime architecture

```text
main/game-control thread                    decoder worker
       |                                          |
       | play/stop/gain/profile commands          | decoded float PCM
       v                                          v
   256-entry SPSC command queue          caller-owned SPSC PCM ring
                   \                       /
                    \                     /
                     v                   v
                    audio callback: hyr_audio_render
                                  |
                       up to 64 configured voices
                                  |
                 voice filters / saturation / panning
                                  |
                  rate + bit-depth platform profile
                                  |
                    stereo float32 output buffer
                                  |
                       host audio device provider
```

The queue is bounded and does not overwrite unread commands. Queue overflow is reported as `HYR_AUDIO_QUEUE_FULL`; the host must count and handle that condition. The PCM stream is also bounded: the producer receives `HYR_AUDIO_BUFFER_SMALL` and the number of accepted frames when the ring has insufficient free space. The callback never waits for the producer. Stream starvation outputs silence for that voice and increments `stream_underruns`.

## Threading and memory rules

- Exactly one control producer and one render consumer per engine. API commands are submitted from the game/control thread; `hyr_audio_render` is called by one device callback thread.
- Each decoded stream has one producer and at most one consuming voice. A stream cannot be attached to two voices simultaneously.
- Engine, stream, PCM clip and ring-buffer memory are caller-owned. Clip and stream storage must outlive every queued command and active voice that references them.
- The callback allocates no memory, performs no file or network I/O, opens no device and takes no mutex. Lock-free atomics are a target requirement; the stream initializer rejects targets where its 64-bit counters are not lock-free.
- Reinitialize the engine or a stream only after its callback/producer has been stopped and all referenced voices have been retired.
- Game simulation ticks never wait for the audio callback and audio does not mutate game state.

## Supported processing

### Voice path

Each voice supports mono/stereo PCM, linear interpolation resampling, pitch, gain, pan, loop mode, one-pole low-pass and a bounded saturation/drive control. Voice startup uses a short gain ramp. Voice gain changes and stop commands can use frame-based ramps to reduce clicks. The API supports short clips and long music streams through different source types.

### Platform-character master profiles

| Profile | Nominal rate | Quantization | Character |
|---|---:|---:|---|
| STUDIO | 48 kHz | 24-bit | Neutral reference mix |
| NEXTGEN | 48 kHz | 24-bit | Wide, clean, extended high end |
| NEXTGEN_HIFI | 96 kHz | 24-bit | High-resolution host profile (subject to device rate) |
| CD_CONSOLE | 44.1 kHz | 16-bit | CD-era console character |
| 16BIT_CONSOLE | 32 kHz | 16-bit | Narrower early-console PCM character |
| ARCADE_PCM | 22.05 kHz | 12-bit | Mono arcade PCM character |
| 8BIT_PORTABLE | 11.025 kHz | 8-bit | Band-limited portable/retro character |

The profile stage applies sample-rate reduction, bit-depth quantization, optional deterministic TPDF dither, two cascaded low-pass stages, stereo-width control or mono fold-down, and a bounded soft limiter. A profile can be changed at runtime through the command queue.

Profiles are creative, tunable approximations based on measurable output properties. They are not cycle-accurate recreations of any specific console, DAC, sound chip or proprietary effect chain. The final values require listening tests and measurements against the intended reference hardware.

## API entry points

Public API: `hyr/audio.h`.

- `hyr_audio_engine_init` configures output sample rate, voice limit, master gain and initial profile.
- `hyr_audio_play` schedules an immutable PCM clip.
- `hyr_audio_stream_init`, `hyr_audio_stream_write`, `hyr_audio_stream_end` and `hyr_audio_play_stream` support background-decoded music.
- `hyr_audio_stop`, `hyr_audio_stop_all`, `hyr_audio_set_voice_gain`, `hyr_audio_set_master_gain` schedule runtime controls.
- `hyr_audio_set_profile` switches the platform-character processing profile.
- `hyr_audio_render` mixes interleaved stereo float32 frames into host-owned memory.

## Build and verification

Build as part of HYR:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Or build the audio leaf independently:

```sh
cmake -S hyr/audio -B build/hyr-audio -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr-audio --parallel
ctest --test-dir build/hyr-audio --output-on-failure
```

The native test suite covers profile lookup, clip playback, gain/stop ramps, mono retro output, queue backpressure, invalid inputs, stream ring wrap/drain, one-consumer enforcement and non-blocking underrun handling.

## Release qualification gates

This v1 delivers and tests a native DSP/mixer core; it does not by itself make the complete game audio stack production-qualified. A release must additionally supply and qualify:

1. A host audio-device backend for every supported OS and audio API, including device changes, suspend/resume, device loss and callback shutdown.
2. A licensed decoder path for the shipped game formats, with background worker scheduling, bounded decode memory, seek/loop behavior and stream lifecycle tests.
3. Target-specific measurements for callback deadline, worst-case CPU, voice saturation, memory, latency, underruns and long-duration playback.
4. Listening tests and profile tuning on physical devices or trusted reference captures; compatibility tests for resampling, clipping and gain staging.
5. Game-level routing/mix policy for music, ambience, UI, combat SFX and dialogue, with automated peak/loudness regression fixtures.

The v1 reference resampler is linear and the built-in effect set is intentionally small. Higher-order resampling, spatial audio, reverb/chorus/delay racks, bus automation, authoring tools and platform-certified backend integrations are not claimed as delivered by this module.