# Studio Adaptive Experience v1

**Schema:** \`reaper.studio-adaptive-experience.v1\`  
**Executable module:** \`frameworks/studio_adaptive_experience.rpr\`  
**Conformance:** \`tests/studio_adaptive_experience_conformance.rpr\`  
**Runner:** \`tests/test_studio_adaptive_experience.py\`  
**Application integration:** \`applications/studio_experience\`  
**Maturity:** Reaper reference-runtime policy contracts; native host effects are not implied.

## Purpose and ownership

This increment turns the 25 adaptive-interface concepts into executable Reaper policy functions and bounded validation rules. It extends the existing Studio Experience Engine rather than introducing another UI runtime.

Reaper owns deterministic policy, state descriptors, intent previews, graph validation, accessibility decisions, privacy-flow projections and rollback preflight. The native host owns pixels, physical input, sensor acquisition, durable storage, device transport, process execution and privileged mutation. A successful policy result is not proof that a host action happened.

The module has no ambient clock, filesystem, network, microphone, camera, clipboard, GPU, wearable or device access. Measurements and adapter state must be passed explicitly by the host. Unknown, incomplete or untrusted values fail closed.

## Implemented contracts

| # | Capability | Reaper implementation | Native dependency / boundary |
|---:|---|---|---|
| 1 | Ephemeral UI | Create, validate and finish a bounded task surface. Completion discards its control list and retains only a minimal outcome record. | Host must display and destroy the transient surface. |
| 2 | Liquid App Dissolution | Build a limited action surface from the selected asset and its context. | Native toolkit supplies the relevant actions; no heavy editor is launched by this module. |
| 3 | Intent Negotiation Shell | Create, edit, validate and explicitly accept a preview plan with preconditions and rollback references. | Acceptance only prepares a host request; it does not execute steps. |
| 4 | Optical Liquid Glass | Validate opacity, refraction, viscosity, touch state and depth. | GPU compositor implements refraction, blur, lighting and tactile response. |
| 5 | Entropy Decay UI | Derive prominence from passed-in inactivity/use metrics; pinned items retain full weight and controls are never deleted. | Host supplies usage metrics and applies visual weight. |
| 6 | Semantic Gravity | Compute a deterministic Dice-style tag affinity score. | Workspace graph owns clustering and spatial layout. |
| 7 | Temporal Z-axis | Validate ordered snapshot layers and select a historical layer without mutation. | Snapshot storage and temporal rendering are host responsibilities. |
| 8 | Ambient Anchoring | Validate a physical-anchor descriptor and report the adapter as required or declared-but-unverified. | AR/MR, spatial tracking and multi-display placement are not implemented here. |
| 9 | Elastic Collision | Compute a bounded equal-mass rebound and return a haptic-adapter hint. | Native animation and haptic devices deliver the physical response. |
| 10 | Adaptive Lighting | Convert an explicitly supplied illuminance and color-temperature measurement into a presentation profile. | Camera/light sensor acquisition and compositor application require adapters. |
| 11 | Agent Ghost Cursor | Validate visible agent progress, pause on human takeover and validate inverse-action trails. | Agent host must expose the cursor and perform audited inverse actions. |
| 12 | MX + UX Dual Layer | Validate the visual node tree and semantic relation graph against the same revision reference. | Native accessibility and agent bridges expose and consume the projection. |
| 13 | Anticipatory Clipboard | Rank a reference-only candidate using confidence and sensitivity; secrets are suppressed and nothing is copied automatically. | Clipboard provider supplies candidates and enforces user approval. |
| 14 | Reactive Pipelines | Validate node/edge references and produce a deterministic topological order; cycles are rejected. | Workflow executor performs the pipeline only after host authorization. |
| 15 | State Capsules | Validate process progress/lifecycle and compact a capsule into pill presentation state. | Notification host renders the capsule from real process state. |
| 16 | Gaze + Pinch | Require stable dwell, consented input and a deliberate pinch before activation. | Gaze and gesture sensors are external adapters. |
| 17 | Anti-Midas Dwell | Reject glances, short dwell and unstable focus; gaze alone cannot activate. | Gaze measurement remains a host responsibility. |
| 18 | Cross-Device Continuum | Validate device identity, content hash, increasing sequence and explicit transfer consent. | Discovery, authenticated transport and live handoff are not implemented here. |
| 19 | Contextual Whisper | Require resolved object and recipient references and wait for explicit user confirmation. | Microphone, active-window context and messaging providers are external. |
| 20 | Cognitive Calm | Compute a transient interaction-load score; optional wearable input is ignored unless explicit consent is true. | Telemetry acquisition and notification suppression are host functions. No biometric value is persisted by this module. |
| 21 | Perceptual Adaptation | Apply contrast minimums, font scaling, parallax reduction and zero-motion overrides. | Host applies the profile and may need a richer user accessibility profile. |
| 22 | Live Data Flow Aura | Validate sensor/network/filesystem flow records and expose them only while the privacy hold is active. | Host supplies audited live access telemetry; this module does not inspect processes or packets. |
| 23 | Semantic Time Machine | Validate a whole-workspace snapshot and produce a restore preview only for complete snapshots. | Durable snapshot storage and coordinated restore are host services. |
| 24 | Eco-Adaptive Canvas | Derive balanced/reduced/minimal render and network budgets from explicit battery/thermal inputs. | Power telemetry and a compositor that can apply budgets without frame jumps are required. |
| 25 | Universal Rollback | Validate inverse-operation pairs, strict LSN ordering, durable-WAL gating and stale-key conflicts; emit a rollback preview. | Storage adapter must persist WAL, acknowledge durability and execute inverse operations. |

## Core data contracts

### Intent plan

A plan is:

\`[schema, goal, steps, state, revision, approved_step_ids]\`

Each step is:

\`[id, action, target_ref, precondition_ref, rollback_ref, approval_required]\`

The state is either \`preview\` or \`accepted_for_host\`. Editing increments the revision and clears prior approvals. Accepting a plan validates approved step IDs but does not execute the plan.

### Semantic time machine

A snapshot is:

\`[schema, id, timestamp_ms, workspace_id, entities, completeness, snapshot_hash]\`

Each entity is:

\`[entity_kind, stable_reference, content_hash, owner_reference]\`

Only a \`complete\` snapshot can produce a whole-workspace restore preview. The returned plan remains preview-only and requires explicit confirmation plus a host executor.

### Write-Ahead Log and Universal Rollback

The Reaper transaction record is:

\`[magic, lsn, lamport, session_id, key, operation, before_ref, after_ref, inverse_operation, inverse_ref, effect, durability, index_published, network_published]\`

The magic is \`0x5257414C\` (\`RWAL\`, decimal \`1381450060\`). LSN and Lamport values must be integral and strictly increasing within the journal. Supported forward/inverse pairs include SET/SET-or-DEL, INC/DEC, DEL/SET, INSTALL/UNINSTALL, GRANT/REVOKE, AGENT_ACTION/AGENT_UNDO, PACKAGE_UPDATE/PACKAGE_ROLLBACK and SNAPSHOT_RESTORE/SNAPSHOT_RESTORE.

The publication protocol is:

1. Prepare a \`pending\` record with both publication acknowledgements false.
2. The host durably appends and flushes the record.
3. The host acknowledges durability; only then can the record become publishable.
4. The host separately acknowledges publication to the in-memory index and network-delta path.
5. Rollback is previewed as a new inverse operation; the original journal entry is never deleted or rewritten.

A target transaction is rejected for rollback when a newer transaction touches the same key. The host must create a new WAL record for the inverse operation. Reaper's \`studio_wal_ack_durable\`, \`studio_wal_ack_index_published\` and \`studio_wal_ack_network_published\` functions validate host acknowledgements; they do not perform disk writes, update a live index, transmit deltas or mutate a protected resource.

## API surface

The module exposes \`studio_adaptive_feature_catalog\` and \`studio_adaptive_contract_valid\`, plus focused functions named:

- \`studio_ephemeral_surface_create\`, \`studio_ephemeral_surface_finish\`
- \`studio_context_surface_create\`
- \`studio_intent_plan_preview\`, \`studio_intent_plan_edit\`, \`studio_intent_plan_accept\`
- \`studio_optical_glass_profile\`, \`studio_entropy_weight\`, \`studio_semantic_gravity\`
- \`studio_temporal_stack_valid\`, \`studio_temporal_select\`, \`studio_ambient_anchor_plan\`
- \`studio_collision_rebound\`, \`studio_light_adaptation\`
- \`studio_agent_cursor_create\`, \`studio_agent_takeover\`, \`studio_agent_inverse_trail_valid\`
- \`studio_dual_projection_create\`, \`studio_clipboard_suggestion\`, \`studio_pipeline_order\`
- \`studio_state_capsule_compact\`, \`studio_anti_midas_dwell\`, \`studio_gaze_pinch_gate\`
- \`studio_device_handoff_plan\`, \`studio_contextual_whisper_plan\`, \`studio_cognitive_calm_profile\`
- \`studio_perceptual_profile\`, \`studio_privacy_aura\`
- \`studio_semantic_snapshot_valid\`, \`studio_semantic_restore_preview\`
- \`studio_eco_render_profile\`
- \`studio_wal_prepare\`, \`studio_wal_ack_durable\`, \`studio_wal_ack_index_published\`, \`studio_wal_ack_network_published\`, \`studio_universal_rollback_plan\`

The existing Studio application domain exposes the adaptive feature count/catalogue and includes adaptive-contract validation in its overall \`contract_valid()\` result.

## Verification

Run from the repository root:

\`\`\`sh
python -m unittest tests.test_studio_adaptive_experience -v
python -m unittest tests.test_studio_experience -v
python -m reaper applications/studio_experience/checks.rpr
\`\`\`

The Reaper-native fixture includes positive and negative cases for all 25 capability groups, including ephemeral destruction, intent-plan revision, cycle rejection, gaze-only activation denial, secret clipboard suppression, incomplete snapshot rejection, unconsented wearable input, WAL publication ordering and stale rollback rejection.

These checks prove the reference-runtime policy behavior exercised by the fixtures. They do not certify the native compositor, sensors, transport, durable storage or privileged rollback executor.
