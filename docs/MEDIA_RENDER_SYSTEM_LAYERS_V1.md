# Reaper Media Render System Layers v1

**Contract:** `reaper.media-render/v1`  
**Canonical owner:** Reaper  
**Consumers:** DIND production/rendering and Noi playback/look-development  
**Native mechanism owners:** trusted media, GPU and desktop providers  
**Compatibility:** additive; existing Video Engine ABI v1, System Runtime ABI v1 and GUI host ABIs remain unchanged.

## 1. Integration decision

The Noir Player graphics and integrity work is split across the existing system layers. It is not a new monolithic renderer and does not replace the existing media, UI or GPU implementations.

Reaper owns portable contracts, semantic validation, color/quality policy and stable orchestration boundaries. DIND owns production graphs, render jobs and output-quality acceptance. Noi owns interactive media playback, visual review and look-development. A trusted media backend owns demux/decode/encode. A target-qualified GPU/desktop provider owns GPU resources, shader execution, synchronization and presentation.

A plan, shader source, capability descriptor or mock result is not evidence that a frame was decoded, rendered or displayed.

## 2. Layer map and ownership

| Layer | Canonical owner | Existing integration point | Boundary |
|---|---|---|---|
| Media source and decode session | Reaper contract; media provider mechanism | `include/reaper/video_engine.h`, `src/video_engine.c`, `stdlib/video_engine.rpr` | Provider owns codec/demux state; Reaper validates frame layout, stride, bounds, color space and session transitions. |
| Playback and frame clock | Application policy; clock provider | DIND `src/media/playback.rpr`; Noi `reaper/noi_cinecore_engine.rpr` | Use rational frame rates and monotonic clock epochs. Do not derive GPU time from media position or CPU wall time. |
| Color science and HDR metadata | Reaper portable contract; app-specific grading policy | `stdlib/media_rendering.rpr`; DIND ACES layer; Noi Visual Lab/color pipeline | Preserve source transfer/primaries. Tone-map only in linear light. HDR output requires validated display metadata and a compatible output profile. |
| Post-process intent | Application policy | DIND render graph; Noi Visual Lab and shader catalog | Grain, chromatic offset, vignette and exposure parameters are bounded data. A shader file is not a running shader pass. |
| Resource lifecycle | Reaper ABI contract; GPU provider mechanism | `Reaper System Runtime ABI v1`, DIND `src/render/gpu_device_contract.rpr` | Handles are opaque, generation-qualified and device-bound. Retire resources only after their last submitted work has completed. |
| GPU execution | GPU provider | Reaper `reaper_ui_gpu`; DIND `src/render/gpu_compositor.rpr` | Device discovery/queue bootstrap is not a compositor. Pipeline creation, uploads, command execution, fences and device-loss recovery require a qualified provider. |
| Surface and presentation | Desktop host | Reaper desktop surface operations; DIND render bridge; Noi FFplay/SDL host | Surface ownership, present mode, output color mode and frame completion are host facts, not app guesses. |
| Telemetry | Reaper metric/percentile contract; measurement provider | `reaper_latency_rank`; Noi native core extension | CPU, GPU and present measurements are separate optional observations. Unknown remains unknown. |
| Adaptive quality | Reaper policy; app-specific tier mapping | DIND render quality; Noi manual/host-negotiated playback policy | Use GPU p95 when available, hysteresis and one-step transitions. Do not silently change decode quality or claim an FPS cap. |
| GUI and controls | Application GUI | Existing RGUI/DIND studio and Noi Tk/ttk host | UI displays only capabilities and measurements supplied by an accepted provider. |

## 3. Shared contract rules

The canonical Reaper source module is `stdlib/media_rendering.rpr`.

- `reaper.media-hdr-metadata/v1` validates transfer, BT.2020 primaries, mastering peak, MaxCLL, MaxFALL and reference white.
- `reaper.media-output-profile/v1` validates output dimensions, pixel format, primaries, transfer and luminance limits.
- `reaper.media-post-process/v1` bounds exposure, contrast, film grain, chromatic aberration and vignette.
- `reaper.media-frame-telemetry/v1` records CPU, GPU and presentation values independently. A missing GPU/present sample is represented as unavailable, not copied from CPU timing.
- `media_quality_decision` uses GPU p95, a 95% overload threshold, an 80% recovery threshold and 120 stable frames before upgrading one tier.
- `media_gpu_system_requirements` reuses existing System Runtime v1 operations. Shader compiler/toolchain execution remains a separate provider boundary.

Color values are linear until the final output transform. sRGB transfer encoding is applied exactly once. HDR modes are PQ or HLG; HDR output requires a compatible BT.2020 output profile and 10-bit-or-better output representation. SDR fallback is explicit and must not be labelled HDR.

## 4. Resource and frame lifetime

1. The decoder returns an `RveFrameV1` whose plane data is borrowed for the documented decode/session interval.
2. The presenter either consumes the frame synchronously or copies it into a provider-owned upload/staging resource before the borrow expires.
3. The GPU provider validates device generation, resource generation, size, format, usage, queue ownership and frame sequence before submission.
4. A fence belongs to the submitted queue work. The resource remains live until the fence signals or the device is lost and the provider has completed its recovery/retirement protocol.
5. Presentation receipt and decode receipt are distinct. A successful decode does not prove that a frame reached the display.

No raw host pointer is used as a GPU address. No resource is destroyed or overwritten while work may still reference it.

## 5. Adaptive quality policy

Quality is changed only from a valid measurement window:

- Degrade one tier when GPU p95 exceeds 95% of the frame budget.
- Upgrade one tier only after at least 120 stable frames with p95 at or below 80% of budget.
- Hold quality when GPU timestamps are unavailable.
- Device loss, invalid timestamps and stale generations are errors/recovery states, not low-FPS samples.
- The policy does not alter audio stream ownership or authoritative media timestamps.

Application mapping is separate. DIND may reduce render scale/effect complexity for an export. Noi may reduce an optional review effect only when its active presentation provider can actually control that effect. FFplay/SDL is not treated as a custom shader host.

## 6. Cross-project composition

### Reaper

Reaper supplies `video_engine.h`, System Runtime GPU/surface operations, UI GPU device bootstrap, the shared rendering policy and the reusable latency-rank primitive. It does not claim a production Vulkan swapchain, HDR compositor or live timestamp-query path from those pieces alone.

### DIND

DIND maps the shared media/HDR/quality contracts into its production render profile and provider admission. It retains its existing playback scheduler, ACES reference operations, GPU frame/resource/fence validation and artifact/QC ledger. It does not copy a decoder or GPU driver into its project graph. Its provider must separately qualify encode, render, presentation and output verification.

### Noi

Noi maps the contracts into CineCore playback, Visual Lab and Studio Control. FFplay/FFmpeg remains the active playback/decode/audio-sync host; Tk/ttk remains the active desktop UI. Its GLSL assets remain source-only until a real shader-capable presenter is integrated. GPU timing, VRAM budget and HDR output are unavailable unless the local host reports and verifies those capabilities. The native C++20 helper may process supplied measurements, but it does not fabricate them or replace FFplay.

## 7. Verification gates

- Validate malformed HDR metadata, invalid output profiles and unsupported transfers.
- Verify exposure/post-process bounds and deterministic quality-tier transitions.
- Test decode → borrowed frame → upload/present → fence completion → retirement with a deterministic fake provider.
- Stress resize, provider restart, stale device generations and device-loss recovery.
- Run HDR/SDR golden-frame comparisons on a qualified target and inspect the actual display output mode.
- Record CPU, GPU and present timing independently with target, driver and output metadata.
- Keep provider-unavailable paths explicit and test that they fail closed or fall back to the CPU reference path.

Promotion to production requires evidence on each claimed target. Passing Reaper source or fake-provider tests alone does not qualify a physical GPU, codec, display or host compositor.
