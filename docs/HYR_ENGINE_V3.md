# HYR Engine v3 — deterministic game runtime

**Product:** HopeYouRise  
**Engine:** HYR  
**Language:** ISO C17  
**Current state hash schema:** v3  
**Runtime:** bounded 2D engine core  
**Status:** deterministic simulation, AABB contact solver, scene serialization/editor model and snapshot/input rollback are implemented. Optional SDL2 presentation and PNG/JPEG/WebP import are isolated targets. HYR does not own audio DSP or device output.

HYR extends the existing hyr/ runtime. It does not introduce a second world model, entity system, sprite renderer or game policy framework. Reaper remains the game-policy layer. The host remains responsible for operating-system services, file access, devices, networking, allocation and final application lifecycle.

## Ownership
| Responsibility | Canonical owner | Implementation |
|---|---|---|
| Entity/world storage, Q16.16 fixed ticks and deterministic state hash | HYR | `hyr/src/hyr.c` |
| Sprite/texture registration and render command generation | HYR | `hyr/src/render.c`, `hyr/src/texture_import.c` |
| CPU reference rendering and reusable rendering helpers | HYR | `hyr_render`, `hyr_render_plus` |
| Collision, physics, scene graph, animation and rollback | HYR | C17 modules in `hyr/src/` |
| Combat and presentation policy | Reaper | `applications/hope_you_rise/*.rpr` |
| Sound-cue intent | Reaper | `applications/hope_you_rise/audio_policy.rpr` |
| Audio production and DSP | VentuSample | offline production/render pipeline |
| PCM output and device lifecycle | DAK | `dak.hope-you-rise.pcm-output/v2` |

## Audio boundary
HYR has no audio mixer, resampler, effects chain, sound-file decoder or device callback. Reaper emits sound-cue intent; VentuSample produces immutable PCM assets; DAK resolves assets and streams them to a negotiated output. The DAK bridge performs only bounded output-format conversion. Audio failure must degrade to silence without modifying simulation state.

## Build targets
- `hyr`: deterministic C17 simulation, physics, scene, animation, rollback and renderer-neutral core.
- `hyr-sdl` (optional): SDL2 window, input, controller and 2D presentation provider.
- `hyr-codecs` (optional): PNG, JPEG and WebP image decoding adapter.

The default core build has no SDL2 or external image-codec dependency. See `hyr/CMakeLists.txt` and `hyr/README.md` for reproducible build commands and test targets.

## Maturity
This is an engine foundation, not a complete commercial game release. A finished game still requires production assets, a complete frontend, packaged resource loading/residency, qualified accelerated rendering, persistent session/replay flows and target-device evidence. The current product contract explicitly records those release gates.
