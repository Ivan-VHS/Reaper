# Reaper Game Engine Logic v1

**Contract:** `reaper.game-engine-logic/v1`  
**Owner:** Reaper  
**Source:** `backend/game_engine_logic.rpr`  
**Fixture:** `tests/game_engine_logic.rpr`

## Rule

Game-domain algorithms and policies in this track are written in Reaper source (`.rpr`). Functions in this module are deterministic calculations, validators or intent-envelope checks. They do not call operating-system APIs or create ambient authority.

## Implemented Reaper logic

| Area | Reaper operations | Behavior |
|---|---|---|
| Runtime and memory identity | `game_logic_integer_between`, `game_logic_resource_handle_valid` | Integer/range checking and generation-qualified handles |
| Fixed-step simulation | `game_logic_fixed_step_profile_valid`, `game_logic_fixed_step_budget_valid`, `game_logic_fixed_steps_due` | Tick-rate admission, bounded catch-up and deterministic tick count |
| Collision math | `game_logic_aabb_valid`, `game_logic_aabb_overlaps`, `game_logic_circle_valid`, `game_logic_circle_overlaps` | Inclusive AABB and squared-distance circle tests |
| Input and fighting | `game_logic_input_events_valid`, `game_logic_motion_matches`, `game_logic_hit_priority`, `game_logic_hitstop_advance` | Monotonic input batches, ordered suffix motion recognition, hit priority and hitstop countdown |
| Animation | `game_logic_animation_clip_valid`, `game_logic_animation_advance` | Bounded clip state and loop/non-loop frame advancement |
| Presentation/audio intent | `game_logic_render_command_valid`, `game_logic_audio_event_valid` | Validated render and audio descriptors; no GPU submission or audio-device callback |
| Replay/network/persistence policy | `game_logic_replay_batch_valid`, `game_logic_network_envelope_valid`, `game_logic_rollback_profile_valid`, `game_logic_snapshot_envelope_valid` | Ordered replay records, host-verification gate, rollback capacity and bounded snapshot envelope |
| Script and AI admission | `game_logic_script_quota_valid`, `game_logic_ai_job_valid` | Fuel/memory ceilings, capability-subset checks and bounded AI job descriptors |
| Progression/telemetry | `game_logic_achievement_event_valid`, `game_logic_telemetry_sample_valid` | Host-verified progression events and privacy-scoped telemetry |

## Trust and effect boundaries

- The network envelope's final verification flag must come from a trusted host verifier. Reaper does not implement cryptography or authenticate packet bytes in this module.
- Snapshot checksums are integrity metadata, not authenticity proof. Durable writes, atomic commits and migration remain storage-host responsibilities.
- Render and audio descriptors describe intent. Device discovery, command submission, presentation, real-time mixing and codec execution need qualified native adapters.
- Entity/resource handles are shape and generation checks. A host runtime must still verify live slot ownership and generation before mutation.
- Collision helpers implement bounded 2D geometry only. They do not claim a complete 3D solver, continuous collision detection or cross-platform floating-point determinism.
- Script capability checks validate a requested subset against host-issued grants; they do not mint or escalate grants.
- Telemetry validation does not transmit data. Collection and export require explicit consent and host policy.

## Verification

`tests/game_engine_logic.rpr` covers positive and negative cases for the implemented operations, including fixed-step boundaries, collision boundaries, sequence regression, command bounds, host verification, resource generations, script grants and telemetry scope. Run it using the repository's existing Reaper reference runner in tree-walk and VM modes.

Passing these source-level fixtures establishes only the behavior exercised by this Reaper module. It does not certify platform adapters, native backend parity, GPU/audio execution, storage durability or network security.
