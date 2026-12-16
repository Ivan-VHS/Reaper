# HopeYouRise

HopeYouRise is the Reaper game-engine domain project. The first real-time combat
slice is split by ownership rather than pretending that a policy module is a
complete physics or rendering engine.

## Implemented in this slice

- Continuous two-dimensional world coordinates represented as signed Q16.16 values.
  The combat code never converts positions into grid cells.
- Deterministic, per-fixed-tick autonomous action selection from a bounded sensor
  frame: approach, strafe, backstep, slide, dodge, block, feint, light/heavy attack
  and ability.
- Threat-window reactions, recovery-window counters, stamina/resource gating,
  ally-in-lane protection and style-aware decision weights.
- A short opponent-action streak memory for adapting to repeated backsteps,
  dodges, blocks and attacks.
- Windup/active/recovery attack phases with explicit cancellation windows.
- Damage/stagger adjudication for clean, blocked, parried and armored contacts,
  accepted only when a trusted physics adapter supplies confirmed contact evidence.
- Stable input bounds and deterministic native C17 regression tests.

## Ownership boundary

Reaper owns domain policy, action choice, fixed-tick semantics and command
contracts. The C17 implementation anchor is a bounded policy core, not a
replacement for the physics owner. It does not perform collision detection:
contact evidence must be provided by a trusted adapter. Target-specific physics,
movement integration, swept hitboxes, navigation and low-level AI scheduling
remain native-mechanism work for Pytyliki. GPU presentation and device I/O remain
the trusted platform/DAK host's responsibility.

The C API does not authenticate a physics adapter. The host must verify the
adapter identity, capability grant, world generation and receipt before
calling contact adjudication.

## Native API

Public declarations: `include/reaper/hope_you_rise_combat.h`.

- `reaper_hyr_combat_decide` evaluates one current sensor frame. Feed it once
  per authoritative fixed tick; do not drive authoritative state from render
  frame timing.
- `reaper_hyr_memory_observe` updates a bounded opponent-action streak.
- `reaper_hyr_attack_phase` and `reaper_hyr_cancel_admissible` implement
  exact tick-boundary attack timing.
- `reaper_hyr_resolve_contact` validates the attack sequence, active window
  and caller-supplied current world generation, then returns a deterministic
  combat resolution. The caller applies the returned health, stamina and state
  changes transactionally.
- `reaper_hyr_distance_q16` measures actual continuous distance; coordinates
  are not cell indices.

## Numeric and determinism rules

- Coordinates are bounded to ±256 world units in Q16.16.
- No floating-point arithmetic, random sampling, wall-clock reads or dynamic
  allocation occur in the policy core.
- Entity handles and combat frames are world-generation-qualified. Contacts from
  another world generation or a mismatched attack sequence fail closed.
- Decisions are stable for identical sensor, memory and tick inputs.
- Attack phase boundaries use integer ticks, not animation frame estimates.
- Physics contacts outside the active window, from mismatched sequences,
  between teammates or without trusted confirmation are rejected.

Run the native test through CMake/CTest:

`cmake -S . -B build -DREAPER_BUILD_TESTS=ON`

`cmake --build build --target reaper-hope-you-rise-combat-tests`

`ctest --test-dir build -R hope-you-rise-combat --output-on-failure`

This is a first vertical slice, not a claim that movement physics, collision
solving, graphics, audio, networking or production AI workloads are complete.
