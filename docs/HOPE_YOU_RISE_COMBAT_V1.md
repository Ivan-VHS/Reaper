# HopeYouRise Real-Time Combat v1

**Contract:** `hope-you-rise.combat/v1`  
**Owner:** Reaper  
**Status:** first deterministic combat-policy slice implemented; physics and presentation remain delegated  
**Canonical Reaper source:** `applications/hope_you_rise/combat.rpr`  
**C17 implementation anchor:** `src/hope_you_rise_combat.c`

## 1. Goal

Replace cell-based, turn-scheduled combat decisions with an authoritative fixed-tick decision stream over continuous world coordinates. The policy chooses actions from the current fight state, not from a pre-scripted exchange of simultaneous attacks.

This increment implements the combat decision and attack-adjudication boundary. It does not claim that the delegated physics, rendering or device runtime has already shipped.

## 2. Implemented behavior

### Continuous sensory model

The native decision API receives a sensor frame containing generation-qualified fighter handles, continuous Q16.16 positions, facing, target visibility, line of sight, attack range, current resources, available movement space, ally-lane occupancy, incoming threat class and ticks to impact, target recovery and vulnerability, style and current tick.

World positions are bounded to ±256 units. The distance helper computes Euclidean distance from actual coordinates with integer square root; there is no tile or grid conversion.

### Online autonomous behavior

The decision function is pure and deterministic for one sensor frame, memory snapshot and fixed tick. It can select:

| Action | Decision context |
|---|---|
| Approach / strafe | Reacquire a visible target or improve an angle without stepping into a blocked path |
| Backstep | Create space from an area/sweep threat or preserve resources |
| Slide | Pass beneath an imminent high-line attack or intercept repeated retreat when the forward lane is available |
| Dodge left/right | Evade a telegraphed threat while preferring the less-repeated escape direction |
| Block | Fallback when movement options are closed and sufficient stamina remains |
| Feint | Respond to repeated guarding or predictable attack patterns |
| Light/heavy attack | Punish recovery windows, subject to range and stamina |
| Ability | Spend special resource only inside range, off cooldown and against a vulnerable target |
| Wait | Defeated, trapped or without a safe action |

The policy checks urgent threats before attacks. An ally occupying the attack lane suppresses an offensive choice. A resource-poor fighter avoids expensive attacks. Repeated opponent behavior changes the next utility choice, but the policy does not read hidden player input or assume perfect knowledge.

### Attack timing

Each attack has explicit integer-tick `windup`, `active` and `recovery` intervals. Cancellation is allowed only inside the declared prefix of the windup interval. Phase boundaries are half-open and stable: the first active tick is exactly `start_tick + windup_ticks`; the first recovery tick follows the active interval.

### Contact adjudication

The policy accepts contact evidence only when:
- attacker, target and attack sequence match the active attack instance;
- both the attack and contact carry the caller-supplied active world generation;
- the event tick is inside the active interval;
- the trusted host adapter marks the collision evidence as confirmed;
- the contact is not friendly fire.

Clean, blocked, parried and armored contacts produce different deterministic damage, stamina, hitstun and knockback outcomes. The policy does not calculate whether two moving bodies collided. The trusted physics backend provides that fact, and the host authenticates its provenance before the C API is called.

## 3. Reaper and native boundaries

Reaper owns language semantics, domain policy and command admission. The `.rpr` module validates profile sizes, entity handles, action intent, attack profiles, contact-event envelopes and strictly increasing event sequences.

The C17 module is an executable native anchor for the bounded policy and numeric contract. It uses no floating point, heap allocation, random source or wall clock.

The physics owner remains Pytyliki. The next native integration must provide:
- continuous position/velocity integration and bounded acceleration;
- swept melee hitboxes and moving-target collision tests;
- vertical hit-volume/stance handling for slides, jumps and high/low attacks;
- deterministic body separation, obstacle and wall constraints;
- generation-safe world snapshots and a versioned contact receipt.

The DAK/platform host owns real input capture, presentation, device scheduling and any privileged capability. A render cadence must never advance authoritative combat ticks.

## 4. Failure and determinism rules

- Invalid frame fields, malformed handles, unknown enum values and out-of-range coordinates are rejected.
- Outputs are written only on success.
- Identical frame/memory/tick input produces identical action and score.
- Attack sequence reuse, mismatched handles or a contact from another world generation cannot produce an accepted hit.
- Contacts outside the active phase, unconfirmed contacts and same-team contacts fail closed.
- The adapter-authentication boundary is outside this library and is not implied by a boolean field.

## 5. Verification

The C17 regression target covers:
- continuous 3-4-5 distance and world-coordinate boundaries;
- threat-window slide/dodge/block choices;
- ability use only in a valid counter window;
- group-lane avoidance and no-line-of-sight handling;
- anti-repeat memory and deterministic decisions;
- exact windup/active/recovery and cancellation boundaries;
- clean, blocked, parried and armored contact outcomes;
- sequence, tick, world-generation, confirmation and friendly-fire rejection;
- unchanged outputs after malformed input.

The `.rpr` source is the canonical command/profile validator. Its runtime execution must be added to the Reaper conformance job when a non-Python execution harness is available; the C17 tests do not claim to validate the `.rpr` runtime.

## 6. Next-ten forecast

1. Connect the domain module to the HopeYouRise application composition root.
2. Add a verified Reaper-native source conformance runner for the `.rpr` validators.
3. Publish the versioned Reaper↔Pytyliki sensor/contact contract.
4. Implement continuous motion integration and acceleration limits in Pytyliki.
5. Implement deterministic swept hitbox collision and high/low volume tests.
6. Add vertical movement, slide recovery and obstacle-aware navigation.
7. Add multi-agent threat coordination and ally-safe target selection.
8. Add replay serialization and state-hash differential fixtures.
9. Qualify target tick budgets, resource ceilings and latency under load.
10. Integrate a DAK/platform presentation host without coupling render frames to simulation ticks.

Stages 3–10 require their owning repositories or a host harness and are not claimed as complete by this Reaper change.
