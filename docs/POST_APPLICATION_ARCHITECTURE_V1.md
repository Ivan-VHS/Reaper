# Post-Application Architecture v1 — Implementation Map

This document records the executable ownership of the eight manifesto principles across the ecosystem. Reaper owns cross-application policy; each product keeps its native/domain runtime. A policy result is not represented as a completed host effect.

## Implementation map

| Principle | Reaper policy | Native/domain execution | Current boundary |
|---|---|---|---|
| Ephemeral UI | `studio_ephemeral_surface_create/finish`: controls are transient records and are destroyed on completion | MEMENTO Qt Workbench creates the Save widget only while the editor differs from its saved baseline, then deletes it after save/reset/load | No generic DOM renderer is claimed; each other host still needs its own widget adapter |
| Data sovereignty | `studio_capability_valid/attenuate/revoke`: owner, holder, resource, operations and expiry are bounded; delegation only narrows access | DAK `foundation/capability_broker.c` issues, attenuates, authorizes and revokes runtime capability tokens | Personal knowledge-graph storage and cloud-provider adapters remain product integrations |
| Attention compression | `studio_attention_projection` validates stable importance ordering and preserves essential/pinned nodes | MEMENTO RIFT C11 `rift_workspace_attention_project` returns priority-ranked visible and collapsed active records; the Qt Workbench shows the top 12, keeps archived/crystallized records visible and exposes all active records through search | Rendering is wired in the MEMENTO desktop host; other hosts still require adapters |
| Intent verification | Existing intent-plan preview/edit/accept plus `studio_intent_semantic_review/confirm` require understood effect rows and explicit goal alignment | Product command handlers must construct meaningful impact/precondition/rollback descriptions | Goal mismatch is rejected; an approved semantic review is still only `confirmed_for_host`, never an automatic destructive dispatch |
| Temporal plasticity | `studio_temporal_branch_create/merge_preview` prepares branch and conflict previews | Ynifed C11 offers atomic whole-snapshot three-way merge; VentuSample C++20 offers parameter-target branch merge previews; MEMENTO retains local history and stale-undo checks | These are non-mutating previews; full document/asset diff and host commit remain domain-specific |
| Graceful degradation | `studio_service_degradation_profile` maps explicit host observations to full/offline/fallback/essential/recovery modes | Pytyliki C11 `resilience` circuit breaker selects primary, stale-cache and optional-work shedding; MEMENTO Capsule/outbox keep local work available | Host services must route optional operations through the native breaker/profile |
| Algorithmic transparency | `studio_algorithm_explanation_build/adjust` exposes contribution rows and recalculates user-adjustable weights | SAM Rust `CognitiveLedger::explain_claim` exposes rule, premises, evidence, confidence and uncertainty | No hidden model is treated as explainable without a populated evidence trace |
| Synthetic silence | `studio_silence_zone_create/gate` suppresses passive effects while allowing only an explicit local user action | MEMENTO RIFT C11 `rift_silence_effect_gate` applies the same decision at the native domain boundary | The host must route notifications, telemetry, analytics, network, recommendations and automation through this gate |

## Cross-layer rules

1. Reaper owns intent and policy; it does not impersonate a native renderer, database, cryptographic capability service, OS scheduler or cloud sync provider.
2. DAK is the runtime authority for process/resource capabilities. Reaper's capability records are validation and attenuation contracts, not signed bearer tokens.
3. Pytyliki's breaker is the native failure-control mechanism. The Reaper degradation profile is the product-level choice of what to keep alive.
4. Timeline previews never overwrite a current branch. Conflicts are explicit. A merge must be committed as a new revision by the owning domain runtime.
5. Silence is an effect gate, not a CSS state. A host that bypasses the gate has not implemented synthetic silence.
6. Attention inputs are explicit product/workspace signals. This layer does not infer diagnoses, persist biometric data or claim to know a user's mental state.

## Verification targets

- Reaper: `tests/test_studio_adaptive_experience.py` plus `tests/studio_adaptive_experience_conformance.rpr`.
- MEMENTO: `native/rift/tests/test_rift.c`, run by the `RIFT verification` workflow.
- Ynifed: `native/decision/tests/test_decision.c`, run by `Native C11 hardening`.
- VentuSample: `tests/test_creative_session.cpp`, run by `VentuSample CI`.
- SAM: Rust unit tests in `src/rust/cognitive.rs`, run by `SAM Polyglot Contracts`.

An implementation is considered production-integrated only after its host adapter calls the policy/native API, persists the resulting domain revision where appropriate, and passes its product workflow. The contracts in this change provide working decision logic and tests; they do not mark unfinished host integration as complete.
