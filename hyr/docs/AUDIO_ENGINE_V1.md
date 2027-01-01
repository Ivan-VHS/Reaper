# HYR Audio Engine v1

**Contract:** hope-you-rise.audio/v1  
**Implementation:** C17, hyr/include/hyr/audio.h and hyr/src/audio.c  
**Ownership:** HYR owns realtime mixing and DSP; Reaper owns game-audio policy; Duck owns device and process services.

## Runtime

HyrAudioEngine is caller-owned fixed storage. Initialization validates the device sample rate, maximum block size, active voice count and mono/stereo output mode. It performs no heap allocation. The renderer emits interleaved float32 frames; the Duck bridge may convert those frames to signed 16-bit PCM without temporary allocation.

The game/control thread is the single producer. The audio callback is the single consumer. Commands move through a 256-entry SPSC queue with acquire/release publication. A saturated queue returns HYR_AUDIO_QUEUE_FULL; the producer does not block or overwrite unread commands. Callback work is bounded by 64 voices, 8 buses, 256 queued commands and the configured frame budget.

## Signal path

~~~text
immutable PCM clips
    -> fractional Q32.32 resampling / pitch
    -> per-voice gain ramp / stereo balance
    -> 8 buses (gain / mute / solo)
    -> master gain
    -> one-pole low-pass
    -> soft saturation
    -> output bit-depth quantizer
    -> mono/stereo float32 PCM
    -> Duck device bridge / negotiated PCM format
~~~

Each voice supports one-shot or looping PCM clips, pitch, gain and pan/balance. Control changes are applied at a render-block boundary. Voice starts and parameter changes use bounded gain ramps; stop supports a caller-selected fade. Bus routing separates music, ambience, dialogue and effects without requiring separate engine instances.

## Platform character profiles

A profile controls effective update rate, bit depth, low-pass cutoff, saturation and master gain. A phase accumulator holds output samples between effective updates while the resampler advances by the source-rate/effective-rate ratio, preserving clip duration as the update rate is reduced. This provides useful retro/past-generation character shaping and modern full-rate playback profiles. These are signal-character presets, not bit-exact emulations of a particular console DAC, codec, amplifier or hardware revision.

## Realtime rules and ownership

- hyr_audio_render_f32 performs no heap allocation, filesystem/network access, device calls, logging, blocking locks or thread creation.
- All voice, bus, command and output bounds are checked before the render loop.
- The render callback is a single consumer and must not be called concurrently.
- The control API has one producer. Multi-threaded game code must serialize commands before calling it.
- PCM buffers are immutable and remain alive until the related stop command is consumed and the voice becomes inactive.
- Hosts must stop and join the device callback before destroying the engine, bridge, scratch buffer or clip storage.
- Device enumeration, callback scheduling, actual device clocking, hot-unplug, underrun/overrun recovery and platform PCM I/O belong to the trusted host provider.

## Build and tests

~~~sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
~~~

hyr-audio-tests covers looping playback, mix output, voice ramps/fades, bus mute, pan, low-rate/bit-depth profile processing, queue saturation and malformed input. Hardware qualification must additionally measure callback p50/p95/p99/max duration, underruns/overruns, actual output latency, suspend/resume and device-loss recovery under CPU/GPU/storage load.

## Current qualification boundary

This is a tested bounded DSP/mixing core, not a certified ASIO/WASAPI/ALSA/CoreAudio driver. It does not yet provide WAV/OGG/FLAC decoding, a general reverb/chorus/compressor effect graph, streaming from storage, spatial 3D audio or bit-exact hardware emulation. A platform audio backend and target-hardware soak/latency evidence are still required before claiming production qualification on a specific OS/device.
