# Reaper Native GUI & Video Engine v1 — repository integration

**Owner:** Reaper language engineering  
**GUI core:** existing `reaper_gui_builder` + `reaper_gui_builder_native` + Win32/GDI provider  
**Video core:** `reaper_video_engine` (C17)  
**GUI bridge:** `reaper_gui_video_bridge` (C17)  
**Reaper source contract:** `stdlib/gui_builder.rpr`, `stdlib/video_engine.rpr`

## 1. Integration decision

This integration extends the existing RGUI implementation instead of introducing a competing widget toolkit. The current repository already owns a bounded component catalogue, document validation, layout resolution, a platform-neutral native host ABI, a Win32/GDI renderer and a Reaper-level graphics-minimum vocabulary. `RGUI_COMPONENT_VIDEO_PLAYER` already exists in that catalogue.

The new video engine is a host-neutral decode/session core. It owns stable frame types, time bases, session state, backend validation and bounded plane validation. It does not ship codecs, open files, create windows, submit GPU commands or claim hardware acceleration. Those effects remain behind explicit, trusted host providers.

## 2. Module graph

```text
.rpr application
   | imports
   +--> stdlib/gui_builder.rpr ----------- RGUI source policy
   |                                         |
   |                                         v
   |                                  reaper_gui_builder
   |                                         |
   |                                         v
   |                              reaper_gui_builder_native
   |                                         |
   |                               platform draw/present host
   |
   +--> stdlib/video_engine.rpr -------- RVE source policy
                                             |
                                             v
                                      reaper_video_engine
                                             |
                                  decoder backend ABI v1
                                             |
                                             v
                                      decoded RveFrame
                                             |
                                             v
                                   reaper_gui_video_bridge
                                             |
                                  video-player widget node
                                             |
                                      presenter callback
```

Reaper owns the contracts and session orchestration. A backend owns codec-specific demux/decode resources. A presenter owns the platform/GPU surface. A frame's plane memory is borrowed until the next decode call or session close; a presenter must finish consuming or copy it before returning.

## 3. Native video ABI v1

Public header: `include/reaper/video_engine.h`.

- `RveSourceV1` expresses an immutable URI, optional MIME type, maximum dimensions, byte budget and read-only source intent.
- `RveBackendV1` is a versioned callback table (`open`, `get_info`, `next_frame`, optional `seek`, `close`). Seek support must agree with `RVE_CAP_SEEK`.
- `RveVideoInfoV1` declares dimensions, pixel format, color space, frame rate, time base and duration.
- `RveFrameV1` carries timestamp, duration and up to three bounded planes with explicit strides and byte lengths.
- `RveSessionV1` is caller-owned storage; zero-initialize it before first open. The engine does not allocate global state.

Supported v1 frame layouts: RGBA8, BGRA8, RGBA16F, NV12, YUV420P and P010. Plane validation checks the minimum row width, stride, row count, pointer presence and `stride * rows` against the supplied plane size. Dimensions are limited to 16,384 × 16,384. The first release uses signed 64-bit timestamp ticks with a positive rational time base.

`next_frame` has a three-way result: positive for a frame, zero for end-of-stream and negative for backend failure. Reaper validates every returned frame before exposing it to a presenter. Invalid backend output fails the session closed.

## 4. GUI integration

The existing `RGUI_COMPONENT_VIDEO_PLAYER` is the presentation target. `include/reaper/gui_video_bridge.h` supplies a small ABI-stable presenter callback; `rgui_video_widget_present` verifies the document, node kind, visibility/enabled flags and rectangle before requesting the next decoded frame and delivering it to the presenter.

The bridge does not modify the existing RGUI host ABI v1 or break current Win32/GDI clients. A native provider can implement the video callback using its own texture/surface path. The current generic GDI renderer is not represented as a GPU presenter.

## 5. Capability and security boundaries

- Decoder backends are explicitly supplied; there is no ambient plugin discovery.
- URI handling and filesystem permissions belong to the backend host, not to Reaper's language evaluator.
- `RVE_SOURCE_READ_ONLY` is a declaration of intent, not a substitute for host-side filesystem permissions.
- Hardware decode, zero-copy and HDR are capability declarations only. They are not evidence that a GPU or codec supports them.
- No shell command, subprocess, network fetch or arbitrary plugin loading is performed by the core.
- Backend-owned pointers must remain valid for the documented borrow interval.
- Teardown is allowed even after playback has reached EOF or failed.

## 6. Build and verification

New CMake targets:

- `reaper_video_engine`
- `reaper_gui_video_bridge`
- `reaper-video-engine-tests`
- `reaper-gui-video-bridge-tests`

The new tests use a deterministic in-memory decoder fixture. They test open/read/EOF/seek/close, malformed frame rejection and attachment to an existing video-player widget without a real codec or display server.

Suggested commands:

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper_video_engine reaper_gui_video_bridge reaper-video-engine-tests reaper-gui-video-bridge-tests
ctest --test-dir build --output-on-failure -R 'native-(video-engine|gui-video-bridge)'
python -m reaper --check stdlib/video_engine.rpr
python -m reaper --check examples/video_engine_smoke.rpr
```

## 7. Implemented vs. provider work

| Capability | v1 status |
|---|---|
| Stable video ABI and backend table | Implemented |
| Session state, seek gate, EOF/error transitions | Implemented |
| Plane/stride/size validation | Implemented |
| Reaper video-player widget bridge | Implemented |
| Deterministic fake-decoder tests | Implemented |
| FFmpeg/libavformat/libavcodec provider | Not included; separate optional backend |
| Hardware decoder (DXVA2/D3D11VA/D3D12 Video/VA-API/VideoToolbox) | Host-provider work |
| GPU presenter (D3D12/Vulkan/Metal) | Host-provider work |
| Audio decode/mix and A/V clock | Follow-up module |
| Subtitle pipeline and font shaping integration | Follow-up module |
| Encoder/export pipeline | Follow-up module |
| Native Studio design surface/event state/accessibility | Existing RGUI follow-up; not claimed complete |

The architecture is prepared for these providers but does not advertise them as implemented by this patch.

## 8. Compatibility

This is additive. Existing RGUI ABI v1, component IDs, layout behavior and `stdlib/gui_builder.rpr` stay unchanged. The video ABI is separately versioned as `RVE_ABI_V1`; presenter integration has its own `RGUI_VIDEO_BRIDGE_ABI_V1`. Struct size and ABI version are validated at every public callback boundary.
