# Digital Necropolis — Reaper Domain Contract v2.0

**Status:** proposed domain profile · **Parent:** LCO / Crystalline Pact · **Date:** 2026-12-05  
**Authority:** Kaskad's [Digital Necropolis v2](https://github.com/Ivan-VHS/Kaskad/blob/feat/life-continuity-observatory-v1/docs/DIGITAL_NECROPOLIS_POST_MORTEM_INTEGRATION_V2.md).

## Purpose

Reaper owns typed workflow contracts for the Digital Necropolis platform: archive ingestion, provenance, digital directives, retention/erasure lifecycle, derivative persona manifests and scoped agent capabilities. It does not define consciousness, decide legal personhood, grant global root access or claim that a persona is the deceased individual.

## Domain object model

| Type | Responsibility |
|---|---|
| `DigitalDirective` | Predeclared permitted purposes, data scopes, restrictions, steward, retention and revocation rules |
| `ArchiveManifest` | Artifact identity, format, content hash, provenance, storage replicas and migration lineage |
| `AssetRecord` | One source or derived object, rights state, capture method, integrity and confidence |
| `PersonaManifest` | Versioned AI approximation, source-set IDs, disclosure and model evaluation scope |
| `AgentInstance` | Runtime identity, delegated capabilities, network scope, quota and expiry |
| `PreservationEvent` | Fixity check, backup, restore, format migration, correction, hold or deletion event |
| `InfrastructureObservation` | Time-stamped storage, network, power, thermal or robot-health measurement |
| `DigitalEstateStatus` | Proposed, active, restricted, disputed, suspended, expired or erased |

## Continuity and claim boundaries

A digital archive, memorial interface, persona approximation and whole-brain-emulation research record are separate sum types. A derived AI persona must default to `continuity_claim = not_claimed`. An archive workflow cannot convert a model confidence score into a claim of subjective identity or consciousness.

All derived statements retain asset/model provenance. Quotes must be source-backed; generated inferences must be labelled as generated. A missing source is not permission to fill gaps with invented memory.

## Directive and lifecycle workflow

Allowed workflow stages: `ingest → validate_rights → hash → classify → store → replicate → fixity_check → index → present → migrate → suspend/erase`.

Before model generation, the workflow verifies:
- directive version and permitted use;
- rights/consent state for each source asset;
- excluded third-party and sensitive data;
- allowed modality (text, voice, image, video);
- retention, steward and expiry;
- destination and model-training scope.

Disputed or missing directives yield `HOLD` / `INDETERMINATE`, never implied permission. A deletion request creates a tracked erasure workflow that covers primary objects, indexes, caches, derived model versions and replicas, subject to legally required holds.

## Persona instance capability contract

Agent capabilities are explicit, attenuable and expiring. Default capabilities are archive-scoped search and read-only retrieval. Internet access defaults to none. Any allowed network access is domain-scoped and logged.

The protocol must reject:
- global/root/admin capability for a persona;
- privilege inheritance from the host process;
- unreviewed cloning or recursive instance creation;
- autonomous finance, legal, medical, identity or physical-infrastructure decisions;
- credential sharing with living users;
- impersonation or undisclosed publication as the deceased.

High-impact writes require an authorized living operator and a separate confirmation path. Suspension and revocation must be enforceable without deleting the source archive.

## Infrastructure and operations contracts

Reaper may express desired-state and review policies for:
- storage replica health and recovery-point objectives;
- backup/restore exercises;
- media-migration schedule;
- rack thermal thresholds and facility alarms;
- robotic task leases, approved zones and human escalation;
- cable/link diagnostics and service windows.

It does not directly actuate cryogenic equipment, high-voltage hardware or robots in v1. Those remain outside the domain workflow's effects.

## Information-board output

Reaper provides typed records for DAK/MORA to display:
- archive/rights lifecycle;
- source coverage and provenance completeness;
- agent capabilities and current runtime state;
- measured vs inferred content;
- storage/fixity/restore state;
- audit/revocation status;
- facility/robot/network alerts with confidence and source age.

## Conformance and acceptance

Add positive and negative fixtures for missing consent, conflicting directives, unauthorized third-party assets, corrupted hashes, stale replicas, expired credentials, root capability requests, disallowed egress, recursive agent spawning and incomplete deletion. Deterministic replay must preserve record ordering and provenance.

This is a proposed contract, not a claim that Digital Necropolis runtime features are implemented.
