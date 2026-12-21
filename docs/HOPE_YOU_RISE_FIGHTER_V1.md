# HopeYouRise Fighter v1 — Reference Adaptation

**Contract:** `hope-you-rise.fighter-combat/v1` and `hope-you-rise.fighter-presentation/v1`  
**Implementation:** `games/hope_you_rise/`  
**Status:** deterministic Reaper combat policy and presentation profile; native rendering and physics integration remain separate gates.

## 1. What was taken from the visual references

The references contribute a coherent 16-bit fantasy fighting-game language:

- Large, distinct fighter silhouettes with readable poses and clear separation from the stage.
- Wide side-view arenas with layered architecture, distant scenery, floor plane and restrained foreground effects.
- Strong impact silhouettes: slash trails, elemental bursts, sparks, hit flashes and short camera impulses.
- Deep-blue interface panels with gold framing, high-contrast light text and clear health bars.
- Character portraits and compact resource readouts rather than dense RPG command menus.

The adaptation deliberately does **not** copy turn-based combat, enemy narration boxes, MP labels or RPG party panels into the active fight.

## 2. Widescreen visual contract

The logical canvas is **640×360 (16:9)**. The presentation profile permits integer-only scaling: 1280×720 at 2× and 1920×1080 at 3×. The renderer must use nearest-neighbour sampling and must not blur or resample pixel-art edges.

The arena is composed in five stable layers:

1. Sky and distant atmosphere.
2. Distant landmarks and silhouettes.
3. Ruins, columns, waterfalls and tree lines.
4. The combat plane, ground contact and fighter shadows.
5. Foreground particles and short-lived combat effects.

The camera remains a side-view stage camera. It may apply bounded hit feedback, but it must not crop fighters, HUD panels or stage boundaries. Stage composition should leave clean space behind each fighter so weapon arcs, capes and hit effects remain readable.

## 3. Fighter HUD

The five authored HUD panels are limited to fight-critical information:

- Left and right fighter panels: portrait/name and health.
- Central round timer and round indicator.
- Bottom Drive/Super meters for both fighters.

The old HP/MP presentation is adapted to **Health + Drive/Super**. Mana is not used as an RPG resource. Combo count and hit-confirm callouts are transient overlays near the action, not permanent panels. The active match must not show a command list over the combat plane.

The blue-and-gold frame is retained as a visual motif. Health uses a high-contrast fill with a warning state at low health; Drive/Super uses a separate cool accent. Text, portrait, meter and number alignment must remain legible at 640×360 before integer scaling.

## 4. Real-time combat model

The simulation is designed around a deterministic **60 Hz fixed tick**. Presentation may render independently, but it cannot advance authoritative combat state.

Move records contain:

`[id, startup, active, recovery, damage, hitstun, blockstun, chip,
meter_cost, meter_gain, hitstop, pushback, cancel_start, cancel_end,
attack_class, cancel_targets]`

The combat policy implements:

- Startup/active/recovery frame classification.
- Authored normal/special/super cancel windows, including hit-confirmed active cancels.
- Facing-aware local hitbox and hurtbox conversion with half-open AABB overlap.
- Standing/crouching guard coverage and throw bypass.
- Hit, block and miss resolution with chip damage, hitstun, blockstun, hit-stop and pushback.
- Deterministic combo damage scaling: 100%, 80%, 65%, 50%, 40%, 35%, then a 30% floor.
- Bounded Drive/Super meter, input-buffer expiry, stage-edge clamping and round resolution.

Contact geometry is supplied by the physics/animation integration. The policy never invents a hit merely because a move is active: the host must provide a validated hitbox/hurtbox contact result. The same policy can therefore be tested independently of GPU, windowing or controller code.

## 5. Runtime boundary

Reaper owns move semantics, combat state decisions and validation. A qualified native backend must still provide:

- Input-device sampling and deterministic input-to-tick admission.
- Actual animation playback and sprite resource lifetime.
- Broadphase/narrowphase collision execution and authoritative world stepping.
- Render submission, pixel-perfect scaling, parallax, particles and camera presentation.
- Audio playback for hit, block, dash, special and round-result cues.

No GPU renderer, physics engine, network rollback system or native game loop is claimed by this source module.

## 6. Verification

`tests/test_hope_you_rise_fighter.py` runs the same Reaper source through both tree-walk and bytecode VM paths. The fixture covers move windows, cancel rules, guard classes, combo scaling, AABB collision, facing mirroring, hit/block/miss results, meter clamps, input buffering, stage boundaries, round outcomes and widescreen presentation invariants.
