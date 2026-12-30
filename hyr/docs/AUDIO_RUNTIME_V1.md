# HopeYouRise real-time audio runtime v1

**Contract:** \`hope-you-rise.audio-runtime/v1\`  
**Implementation:** native C17 library in \`include/hyr/audio.h\` and \`src/audio.c\`  
**Status:** bounded mixer and DSP path implemented; platform/device qualification remains open.

## Runtime capabilities

- 32 mixer voice slots, with explicit busy/idle state and no implicit voice stealing.
- Four independently gain-controlled buses: music, sound effects, character voice and UI.
- Interleaved F32 mono/stereo clip input with linear sample-rate conversion, pitch control, gain and pan.
- Per-voice low-pass filtering, soft saturation and 8/12/16/24-bit quantization for radio, arcade and damaged-speaker coloration.
- Master output profiles: native 24-bit, next-generation full F32, arcade 8-bit/11.025 kHz mono, console-style 16-bit/32 kHz stereo, and handheld-style 12-bit/22.05 kHz mono.
- 128-entry bounded single-producer/single-consumer command queue; bus gain changes are ramped over 128 frames to avoid abrupt gain steps.
- F32 stereo output, capped to 1,024 frames per render call. Supported host rates are 8–192 kHz.
- Lock-free atomic voice status and bounded counters for rendered blocks/frames, dropped commands, invalid samples and clipped samples.

The platform profiles are DSP approximations (sample-rate reduction, quantization, mono fold-down, filtering and saturation). They are not cycle-accurate emulations of proprietary console sound chips or firmware.

## Real-time thread contract

1. Construct/configure/destroy the engine outside the audio callback.
2. Use exactly one command producer (the game/update thread) and one render consumer (the host audio callback). Serialize additional producers before calling the API.
3. Call \`hyr_audio_render()\` only from the render consumer. It drains at most 128 commands, processes at most 32 voices and writes at most 1,024 frames.
4. The render path performs no heap allocation, mutex/condition-variable operations, file/network/device access or blocking waits. Engine creation is the only allocation step.
5. Clip PCM is immutable and caller-owned. Keep each clip alive until \`hyr_audio_voice_active()\` returns zero after completion or a consumed stop command.
6. Stop and join the host callback before calling \`hyr_audio_engine_destroy()\`.
7. If the command queue is full, the producer receives \`HYR_AUDIO_QUEUE_FULL\`; the engine never waits for the callback.

## Asset and host boundary

The engine consumes decoded, interleaved float PCM; it intentionally contains no MP3/WAV decoder, file browser, plugin host or audio-device driver. Decode and prepare long-form music away from the render thread. VentuSample remains the offline source-processing/mastering owner. HYR handles runtime playback and effects. The DAK host owns the PCM device/session and converts or submits F32 stereo blocks to its selected device format. No game mixer or game code belongs in the DAK kernel.

Potreby's current music manifest has track metadata, but it records that original audio binary import is still pending. The runtime is ready to accept decoded assets; this commit does not fabricate or package missing music files.

## Build and tests

\`\`\`sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
\`\`\`

The native audio test covers playback/end-of-voice lifetime, music bus routing, per-voice DSP configuration, platform profile switching, bounded queue overflow, argument validation and diagnostics. The same test is vendored into DAK's Potreby build.

## Qualification still required

This is a production-oriented real-time core, not a claim that every DAK device backend is already production-certified. Before release, qualify each host/device combination with audio loopback, xrun/underrun telemetry, worst-case callback timing at target polyphony, long-duration soak, sanitizer and thread-sanitizer runs, sample-rate/format conversion tests, and target-specific latency measurements. A concrete DAK HDA/USB/other PCM provider is outside this library and remains a host/platform deliverable.
