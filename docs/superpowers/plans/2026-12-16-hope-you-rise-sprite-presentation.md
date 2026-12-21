# HopeYouRise Sprite and Animation Presentation Implementation Plan

> **For agentic workers:** execute each task in the repository branch stacked on the HopeYouRise combat kernel. Keep test-first order and verify every public behavior before extending scope.

**Goal:** Add a deterministic, bounded CPU sprite-atlas renderer and tick-based frame-animation player that consumes HopeYouRise combat snapshots.

**Architecture:** Keep fighter simulation authoritative in the existing combat kernel. Add a separate presentation leaf that consumes immutable fighter views, caller-owned ARGB8888 atlases and caller-owned destination surfaces. Keep combat-to-motion selection in Reaper policy and leave GPU/window/device authority with qualified host providers.

**Tech Stack:** C17, CMake, CTest, Reaper .rpr, caller-owned buffers; no Python implementation or build dependency.

**Spec:** docs/HOPE_YOU_RISE_REALTIME_COMBAT_V1.md and the user-supplied 2D-fighter visual reference list.

## Global Constraints

- Preserve the existing combat API and fighter simulation behavior.
- Use fixed-capacity storage and validate all lengths, pitches, dimensions, handles and frame regions.
- Do not allocate memory or perform file, network, audio or device effects in the presentation leaf.
- Use straight-alpha ARGB8888 and nearest-neighbour sampling for the pixel-art path.
- Reaper owns game-domain motion policy; C17 owns bounded native rasterization and clip stepping.
- Keep GPU, decoder, window and OS work explicitly unimplemented until separately verified.

## Review Focus

- An invalid atlas rectangle must be rejected before the destination is cleared.
- An undersized event buffer must not partially advance the animation player or write partial events.
- Loop counts and elapsed ticks must not overflow or silently wrap.
- Two fighters with equal layers must draw in stable slot/generation order.
- Flipped/scaled/off-screen sprites must not read outside atlas memory or write outside the destination surface.

---

### Task 1: Public presentation contract

**Files:**
- Create: include/reaper/hope_you_rise_presentation.h
- Test: tests/test_hope_you_rise_presentation.c

- [x] Define the fixed public types and stable result codes.
- [x] Define atlas, frame, clip, player, event, fighter-presentation and surface interfaces.
- [x] Cover animation timing, event atomicity, non-looping completion, pixel sampling, facing, layer order, alpha, zoom, clipping, malformed regions and short surfaces.

### Task 2: Native implementation and build integration

**Files:**
- Create: src/hope_you_rise_presentation.c
- Modify: CMakeLists.txt

- [x] Add clip/atlas validation and deterministic animation stepping.
- [x] Preflight event capacity before committing player state.
- [x] Add bounded ARGB8888 nearest-neighbour rasterization with tint, alpha, camera and stable sorting.
- [x] Register static library, CTest executable and installable public header.

### Task 3: Reaper policy and delivery documentation

**Files:**
- Create: applications/hope_you_rise/presentation_policy.rpr
- Create: docs/HOPE_YOU_RISE_PRESENTATION_V1.md
- Create: docs/engineering/next10/hope-you-rise-sprite-presentation.md
- Create: .vhs/tasks/hope-you-rise-sprite-animation-v1.json
- Modify: applications/hope_you_rise/application.contract.json
- Modify: applications/hope_you_rise/README.md
- Modify: docs/README.md

- [x] Declare the pixel format, bounds and combat-to-motion mapping.
- [x] Document implemented CPU behavior and unimplemented GPU/provider boundaries.
- [ ] Run exact-head native tests, sanitizer build, root CI and Reaper source conformance.
