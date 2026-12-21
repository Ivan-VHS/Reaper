# HopeYouRise — Sprite and Animation Presentation v1

**Contract:** hope-you-rise.presentation/v1  
**Owner:** Reaper presentation policy and portable C17 pixel renderer  
**Depends on:** HopeYouRise real-time combat API v1  
**Status:** bounded CPU sprite-atlas rendering and deterministic frame clips are implemented in this branch; native GPU/window presentation remains unqualified.

## 1. Purpose

This increment connects the real-time combat snapshot to a usable 2D fighter presentation path. It adds a bounded ARGB8888 sprite-atlas renderer and a tick-driven animation clip player without changing the combat simulation ABI or duplicating fighter state.

The visual direction follows the user-supplied references: *The Last Blade 2* and *Martial Masters* for readable martial-arts silhouettes and frame timing; *Red Earth* for strong arena/character scale; *The Rumble Fish 2* for expressive motion; *Yatagarasu* for hit readability; and *Pocket Bravery* for saturated pixel-art accents. These are art-direction references only. No game assets, sprites or proprietary animation data are copied.

## 2. Delivered C17 surface

- include/reaper/hope_you_rise_presentation.h — versioned public types and APIs.
- src/hope_you_rise_presentation.c — clip validation, deterministic animation stepping, event preflight and CPU rasterization.
- tests/test_hope_you_rise_presentation.c — native regression coverage.
- applications/hope_you_rise/presentation_policy.rpr — Reaper-owned profile checks and combat-action-to-motion selection.

The renderer consumes caller-owned straight-alpha ARGB8888 atlas memory and a caller-owned destination surface. It performs no heap allocation, file I/O, decoding, network access, audio output or device access.

## 3. Animation contract

An animation clip is an immutable array of frames. Each frame contains an atlas rectangle, a pixel pivot, a duration in simulation ticks and an optional event bitmask. The player stores only its current frame, elapsed ticks, completed loop count and playing state.

hyr_presentation_animation_advance is deterministic for a given clip, player state and tick count. It first preflights every transition. If the caller's event buffer is too small, the function returns HYR_PRESENTATION_BUFFER_TOO_SMALL, reports the required number of events and leaves both the player and event buffer unchanged. Non-looping clips stop on and retain their final frame.

Event flags are data returned to the caller; the presentation library does not invoke callbacks or trigger combat/audio effects. The host can correlate frame events with the combat handle and route them to the subsystem that owns the effect.

## 4. Pixel renderer

- Nearest-neighbour sampling preserves hard pixel-art edges.
- Straight-alpha source-over compositing supports per-fighter ARGB tint.
- Camera offset and fixed-point zoom use Q16.16 values.
- Frame pivots anchor sprite placement to the fighter's combat-space position.
- West, south-west and north-west facing directions mirror a horizontally-authored sprite; explicit horizontal and vertical flips remain available.
- Draw order is deterministic: layer, fighter slot, then generation.
- Destination clipping prevents off-screen writes.
- Atlas rectangles, pitches, buffer byte counts, dimensions, surface capacities, fighter handles, animation cursors and pointer overlap are checked before the destination surface is cleared.

The implementation uses caller-owned buffers and fixed-capacity ordering storage. It does not decode PNG/KTX2 or load asset packages. Atlases must already be decoded into ARGB8888 pixels by a separately qualified host/provider.

## 5. Build and verification

From the repository root:

~~~sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-hope-you-rise-presentation-tests
ctest --test-dir build --output-on-failure -R native-hope-you-rise-presentation
~~~

The focused source can also be compiled with strict C17 warnings and sanitizers. Do not report those checks as passing until they have run on the exact branch head.

## 6. Boundaries and next work

This increment is a CPU presentation leaf, not a GPU backend or complete game renderer. It does not yet provide parallax stage composition, tilemaps, particles, skeletal deformation, authored motion-capture graphs, hit-spark effects, texture decoding, Vulkan/WebGPU execution, a window/swapchain or platform input discovery. Those stay behind explicit providers and separate acceptance gates.

The combat simulation remains authoritative for fighter position, facing, posture, health and action. Presentation consumes HyrCombatFighterView snapshots and never writes back into the combat world. Reaper owns action-to-motion policy; the C17 leaf owns bounded clip timing and raster work. VentuSample remains the audio/DSP owner.
