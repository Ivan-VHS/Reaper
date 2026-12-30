# HYR Game Audio Runtime v1

**Contract:** \`hope-you-rise.audio/v1\`  
**Implementation:** standalone C17 library target \`hyr_audio\`  
**Device ownership:** the host audio provider owns the device, clock and callback scheduling.

## Runtime responsibilities

HYR Audio owns bounded game playback and real-time effects. It does not open devices, decode files, allocate memory in the callback, create threads, or call operating-system services.

- Up to 64 fixed-capacity simultaneous voices, with priority-based voice stealing.
- Per-voice gain ramps and fade-out/release commands support smooth OST crossfades, scene transitions and click-safe stops.
- Interleaved PCM S16/F32 sample clips with linear or nearest-neighbour resampling, Q16.16 pitch control, looping, pause, stop, per-voice gain and pan.
- Eight gain/mute buses: master, music, SFX, voice, ambience, UI, cinematic and auxiliary. Bus transitions are ramped to avoid abrupt fader changes.
- Long-form music can be decoded by a worker and pushed as interleaved float32 frames into a caller-owned single-producer/single-consumer ring. Stream frames must already be at the engine's output sample rate.
- A versioned profile layer provides sample-rate reduction, bit-depth quantization with deterministic TPDF dither, mono/stereo width, low-pass filtering and saturation.
- Native, handheld 8-bit, home 16-bit, optical 32-bit, early 3D, modern and next-gen presets.
- Atomic counters report rendered frames, stream underrun frames, stolen/rejected voices, output clipping and current voice/queue state.

## Real-time and ownership contract

\`hyr_audio_render_f32\` is the only audio-thread entry point. It writes stereo float32 frames into a caller-owned output buffer. The callback performs no allocation, file/device I/O, mutex acquisition, waiting, logging or host callbacks. The command queue and stream ring are SPSC: one control/producer thread submits commands, one audio thread consumes them; each stream has one decoder producer and one active audio consumer. Initialization rejects hosts where the atomics used on the callback path are not lock-free.

Clip memory must remain valid and immutable until its voice ends or is stopped. Stream storage and stream objects must remain alive until the stream voice releases its claim. The producer must keep the ring filled ahead of the playback cursor and handle partial writes/\`HYR_AUDIO_CAPACITY\`. All decoding, asset access and file I/O belong on worker threads or the asset pipeline.

The host selects the real output format and converts the float32 stereo result to its device format. This separation keeps the engine portable and allows the same game build to run against Windows, DAK, Linux, macOS or a test/null host without bundling a device driver.

## Platform profile intent

| Profile | Virtual rate | Quantization | Spatial character | Processing |
|---|---:|---:|---|---|
| Handheld 8-bit | 11,025 Hz | 8-bit | Mono | Stronger saturation and narrow low-pass |
| Home 16-bit | 22,050 Hz | 12-bit | Narrow stereo | Softer saturation and bandwidth limit |
| Optical 32-bit | 32,000 Hz | 16-bit | Medium stereo | Moderate filter/drive |
| Early 3D | 44,100 Hz | 16-bit | Full stereo | Light coloration |
| Modern | 48,000 Hz | 24-bit | Full stereo | Minimal coloration |
| Next-gen | Up to 96,000 Hz (bounded by host rate) | 24-bit | Wide stereo | Clean output path |

These are artistic compatibility profiles, not claims of cycle-accurate emulation of any named console ASIC or proprietary DAC. A preset can be replaced at runtime through the command queue; the device remains at its host-selected sample rate.

## Build and test

\`\`\`sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
\`\`\`

Applications link \`hyr_audio\` alongside \`hyr\`. See \`include/hyr/audio.h\` for the ABI and \`tests/test_audio.c\` for conformance fixtures.

## Qualification still required

Passing unit tests does not prove a deadline on every device. Before shipping a platform adapter, measure callback worst-case execution time at 64/128/256/512-frame periods, test under CPU contention, verify native format conversion and device-loss recovery, and run long-duration stream-underrun and memory-lifetime tests on each target. Actual WASAPI/ALSA/CoreAudio/DAK device providers and Vorbis/FLAC/MP3 decoding are intentionally outside this library.
