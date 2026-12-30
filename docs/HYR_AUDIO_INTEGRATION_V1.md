# HopeYouRise audio integration v1

HopeYouRise is the canonical C17 game-audio runtime under hyr/. Reaper is consumed by DAK as a complete pinned Git submodule; the engine is not duplicated into the kernel or partially copied into DAK's toolchain mirror.

## Responsibility split

- **HYR:** fixed-capacity voice mixer, music/SFX playback, fractional sample-rate conversion, bus routing and bounded DSP.
- **Reaper:** gameplay-side sound policies, profile/voice validation and the existing backend/game_audio_device.rpr device/stream request contract.
- **DAK user space:** physical device enumeration, callback/thread lifecycle, device format negotiation, PCM transport, device loss and underrun recovery.
- **DAK kernel:** process/device isolation and ordinary system scheduling only; no gameplay mixing or per-frame DSP in kernel context.

## DAK bridge

The DAK tree adds integrations/hope_you_rise, a C17 callback bridge named dak_hyr_audio_host. It accepts negotiated float32 or signed 16-bit mono/stereo streams, checks stream generations and callback buffer bounds, owns the open/running/paused/faulted/closed stream state and records realtime-safe counters. The S16 path uses caller-owned scratch. The bridge deliberately does not claim to implement a native device provider.

## Platform qualification

A WASAPI, ALSA/PipeWire, CoreAudio or other platform provider must bind the DAK service contract to the bridge, stop and join callbacks before teardown, and qualify callback deadlines, underruns/overruns, output latency, hot-unplug, suspend/resume and recovery on physical target hardware.
