# HopeYouRise — Real-Time Combat Kernel v1

**Contract:** `hope-you-rise.combat-policy/v1`  
**Owner:** Reaper domain policy and C17 portable simulation kernel  
**Status:** bounded native foundation implemented; cross-target parity and full game presentation remain open

## 1. Delivered behavior

HopeYouRise now has a bounded, fixed-step combat simulator. Positions, velocities, body radii and attack distances use signed Q16.16 values. The world advances at an explicitly configured 30–240 Hz, with four collision substeps per simulation tick. The simulation does not depend on a wall-clock delta and does not allocate memory dynamically.

The C17 public API is `include/reaper/hope_you_rise_combat.h`; the implementation is `src/hope_you_rise_combat.c`. Reaper-facing action and profile policy is declared in `applications/hope_you_rise/combat_policy.rpr`.

## 2. Bounds and lifetime

| Resource | Contract |
|---|---:|
| Fighters per world | 2–32 |
| Static AABB obstacles | 16 |
| Buffered events | 128 |
| Collision substeps per fixed tick | 4 |
| Fighter radius | 0.15–1.0 world units |
| Health / stamina | 0–1000 permille |
| Arena minimum extent | 4.0 world units per axis |

Fighter handles carry a slot and nonzero generation. Despawn increments the generation; a stale handle cannot access a replacement fighter in the same slot. Invalid commands and out-of-arena or obstacle-overlapping spawns fail without mutating the world.

The event queue is bounded. When full, new events are dropped and `world.dropped_events` increments; combat state is not blocked by an observer that fails to drain events.

## 3. Action timing and collision

An attack is split into startup, active and recovery ticks. An attack only connects during its active window and only when the target intersects its directional capsule-like hit region at one of the four simulation substeps. The check includes forward reach, lateral width, target body radius and vertical posture band. This replaces tile-distance or turn-order hit decisions.

| Action | Startup | Active | Recovery | Damage | Stamina cost |
|---|---:|---:|---:|---:|---:|
| Light attack | 3 | 3 | 8 | 120 | 70 |
| Heavy attack | 8 | 4 | 16 | 260 | 180 |
| Special | 6 | 5 | 22 | 340 | 300 |
| Slide attack | 1 | 4 | 5 | 70 | 170 |

Dodge, backstep, slide and jump use directional velocity in the continuous plane. Dodge grants three ticks of invulnerability while its movement continues. Slide changes the fighter's vertical body profile, so a high heavy-attack band can pass above it. Jump uses an airborne body band. Block faces a direction, spends stamina on a successful block and reduces the hit to one quarter while the guard has sufficient stamina.

The simulator collects every hit found in a substep before applying damage from that substep. Thus two attacks that actually intersect during the same substep can both resolve; an earlier hit in a later substep can interrupt an attack that has not yet connected. This is temporal collision order, not an artificial simultaneous turn.

## 4. Online agent behavior

Agent-controlled fighters inspect the nearest living opponent at each decision boundary. The current bounded policy reacts to imminent attack windows with a directional dodge, uses light attacks inside the close range, and uses a slide to close larger gaps. It also retains the last eight actions and can select a special when the opponent repeats the same dodge or backstep three times consecutively and the special's stamina requirement is met.

The policy is deterministic: tie-breaking, escape-side selection and target selection do not use ambient randomness. The current policy is intentionally small; it is not yet a learned planner or a full behavior-tree/utility-curve authoring system.

## 5. Verification

The native regression executable is `tests/test_hope_you_rise_combat.c`. It covers invalid profiles and coordinates, generation-safe handles, timed attacks, hit events, dodge movement/invulnerability, low slide posture against a high attack, obstacle admission and collision, bounded agent decisions, deterministic replay, same-substep mutual hits, block mitigation and attack cancel windows.

Focused local verification command:

```sh
cc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -UNDEBUG \
  -Iinclude src/hope_you_rise_combat.c tests/test_hope_you_rise_combat.c \
  -o hope-you-rise-combat-tests
./hope-you-rise-combat-tests
```

CMake also exposes `reaper-hope-you-rise-combat-tests` and the CTest case `native-hope-you-rise-combat`.

## 6. Explicit limitations

This increment is a 2.5D combat-space foundation, not a complete commercial game engine. It does not yet provide a renderer/GPU backend, skeletal animation, authored hitbox tracks, projectiles, destructible cover, navigation mesh, general rigid-body solver, persistent replay format, networking, save/load, multiplayer authority, mod execution or platform input integration. The four substeps are bounded collision samples, not a proof of continuous collision detection at arbitrary velocities. Cross-compiler bit-identical output and measured performance have not yet been established.

The C17 implementation is local simulation logic only. It performs no file, process, network, device, firmware or privileged operation. Python is not an implementation, test, generator or build dependency for this feature.
