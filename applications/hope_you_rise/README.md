# HopeYouRise application composition

HopeYouRise composes the HYR C17 runtime with Reaper-owned game and combat policy.

- ../../hyr/ — canonical engine core: world/entity lifecycle, fixed ticks, textures, shared render command generation, CPU renderer, AABB contact solver, PCM mixer, scene persistence/edit-command model and rollback/input timeline.
- combat.rpr — versioned command, attack-profile and trusted-contact policy.
- presentation_policy.rpr — bounded sprite/animation presentation policy.
- Native C17 libraries reaper_hope_you_rise_combat and reaper_hope_you_rise_presentation provide game-domain adapters.
- Optional hyr-sdl target supplies SDL2 accelerated 2D presentation, a native host window/event provider, keyboard/mouse/game-controller input, interactive scene viewport and PCM audio-device callback.
- Optional hyr-codecs target decodes PNG/JPEG/WebP images to caller-owned RGBA8 buffers; the host registers converted ARGB8888 assets with HYR.

The CPU renderer and SDL2 presenter consume the same HYR draw list. Game rules remain in Reaper, not reimplemented in a platform-specific renderer. DAK or another trusted host supplies filesystem access, authenticated network transport, process/session rights and OS lifecycle services.

The engine-side editor surface currently consists of a generation-safe selection/transform command model with bounded undo/redo. It is not yet a standalone graphical editor application. Likewise, rollback snapshots and ordered input frames are primitives for a future network session coordinator; they are not a complete online multiplayer transport. See ../../docs/HYR_ENGINE_V3.md for current capability and non-goal details.

No game application or engine code is executed inside the DAK kernel.
