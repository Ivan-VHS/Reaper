# LCO domain contract for Reaper

**Status:** architecture proposal · **Version:** 1.0.0 · **Date:** 2026-12-04  
**Scope:** typed workflow contracts and dataflow orchestration; no change to normative Reaper syntax or Semantic Core.

## Purpose

The Life Continuity Observatory (LCO) adds a domain profile for climate, thermal, water-quality, sensor-health and biological research observations. Reaper owns declarative workflow and policy boundaries; it does not own sensor drivers, clinical decisions, cryogenic equipment control or scientific truth of measurements.

The canonical research model is [Kaskad LCO v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/LIFE_CONTINUITY_OBSERVATORY_V1.md). DAK owns the operational information board and observation envelope. Pytyliki supplies bounded numeric kernels. OPlague may provide read-only hardware and driver evidence.

## Architectural fit

- **Typed input:** validated observation records with unit, event time, sensor identity, calibration, provenance and uncertainty.
- **Normalization:** unit conversion only when defined; any loss is recorded.
- **Synchronization:** event-time ordering, clock uncertainty, late arrival and sample-window semantics.
- **Analysis:** deterministic aggregation, threshold classification, trend estimates and declared uncertainty propagation.
- **Policy:** alert priority and human-review routing. Alerts are advisory, not autonomous medical or civil-status decisions.
- **Output:** versioned evidence envelopes suitable for the DAK board and Kaskad research corpus.

## Scientific evidence and language contract

The shared scientific record model is extended by [Scientific Continuity Domain v1](SCIENTIFIC_CONTINUITY_DOMAIN_V1.md) and its JSON Schema and Reaper validators. It adds versioned claim, evidence, protocol, preservation-case and digital-representation records without replacing the LCO workflow objects above. DAK's LCO Observation v1 remains the operational non-identifying observation envelope; explicit adapters map its values to the richer research record while preserving observation IDs, event/ingest time, UCUM/SI units, uncertainty, calibration, quality and source provenance.

Human participation and consent remain governed by the existing HC-CRG policy module under domains/human_continuity. The new digital-representation record references that governance record instead of creating a duplicate consent state machine.

## Effect boundary

The first profile is read-only. Permitted conceptual operations are observe, validate, normalize, synchronize, aggregate, classify, explain and export. Sensor actuation, cryostat set-point changes, patient handling, identity resolution, movement restrictions and enrollment decisions are out of scope.

No new keyword, parser rule, backend capability or standard-library API is implied. The profile must first be expressed using existing Reaper types, records, contracts and control flow. A language extension requires a separate semantic specification, positive/negative conformance cases and backend-parity evidence.

## Typed domain objects

| Object | Required semantics |
|---|---|
| Observation | event time, ingest time, source, metric, value, unit, uncertainty, quality and provenance |
| SensorStatus | identity, modality, firmware/package evidence, calibration due state and diagnostic status |
| WaterSample | sample ID, collection time, lab time, method, pH, conductivity, temperature, turbidity, dissolved oxygen and applicable analyses |
| ThermalProfile | temperature series, gradient, exposure duration, pressure, uncertainty and sampling interval |
| PhaseAssessment | material identity, phase label, pressure/temperature domain, composition and evidence |
| BiologySeries | cell/population subject, sampling window, assay/method, count, viability where applicable and confidence interval |
| ClimateRisk | hazard, exposure, vulnerability, forecast horizon, confidence and source attribution |
| PreservationResearchRecord | biological scale, protocol identifier, storage evidence, structural outcome and separately measured functional outcome |

The label ice is reserved for the solid phase of H₂O. A plant-derived phase-change candidate requires a separate material identifier. Missing observations are not zero-valued observations.

## Synchronization contract

Each observation retains event time and ingestion time. A workflow joins records only when it declares the time basis and maximum clock uncertainty; sampling window and allowed lateness; spatial/subject join key; calibration and quality preconditions; and behavior for missing, stale, duplicate and contradictory samples.

The result preserves identities and original timestamps of contributing records. A derived estimate carries computation version and references to input records.

## Information-board contract

The Reaper output model feeds the DAK/MORA LCO panel with current environmental status and forecast horizon; thermal history and equipment health; synchronized water-assay status; biological growth trend with method and confidence; open hypotheses and evidence maturity; source freshness, sensor calibration and unknowns; climate preparedness alerts and human-reviewed response status.

The board distinguishes measured, derived, forecast, unknown and not applicable. It never presents speculative cryonics or immortality as an achieved capability.

## Safety and privacy invariants

- No age-based or climate-triggered automatic enrollment into biopreservation.
- No coercive or semi-mandatory handling of people.
- Human decisions require explicit informed consent and a separately governed process.
- Environmental telemetry excludes names, medical records and precise residential coordinates by default.
- No direct device control, chemical dispensing, cooling actuation or clinical recommendation in the initial profile.
- Every alert is traceable to source records, model version, threshold and confidence.

## Implementation gates

1. Add schema-driven fixtures and malformed-input conformance cases.
2. Implement deterministic event-time normalization and synchronization in a domain module without changing core semantics.
3. Add differential tests for units, missing data, duplicates, stale data and clock drift.
4. Add evidence serialization and DAK board adapter.
5. Consider syntax only through a separately versioned language proposal.

The feature is not implemented until type validation, deterministic replay, provenance preservation, negative tests, stale-sensor handling and end-to-end board integration pass. This document records a proposed boundary, not shipped functionality.

## Crystalline Pact Alpha-Genesis profile

The normative research vocabulary and claim limits are defined in [Kaskad — Crystalline Pact Alpha-Genesis v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/CRYSTALLINE_PACT_ALPHA_GENESIS_V1.md). Reaper models the protocol as typed, read-only research workflows; it does not implement new physics.

### SASV workflow IR

The first IR profile uses existing record, validation, control-flow and effect semantics. It introduces no new parser syntax. An SASV workflow record carries protocol/version, sample ID and origin class, collection and analysis timestamps, allowed clock skew, required assay set, calibration evidence, units, uncertainty, quality flags, verdict and provenance references.

The pipeline is: sample identity validation → time/clock validation → calibration and unit validation → assay completeness → quality/uncertainty assessment → PASS/FAIL/INDETERMINATE → evidence export. Each derived value retains all input IDs and model versions.

The verdict scope is `research_sample_qualification_only`. PASS does not identify True Ice, authorize a phase transition, authorize capsule loading or authorize any intervention on a person. Human biofluids are excluded from routine SASV v1.

### CP concept annotations

`TRUE_ICE`, `TIM`, `PPU_MATRIX`, `THERMATION`, `NIGHT_VISIBILITY`, `FLORAL_RESONANCE` and `ARCHIVAL_SUBJECT` are concept tags with an explicit epistemic status. They cannot replace physical phase, chemical composition, medical status or legal identity fields. `ice_h2o` remains the canonical physical label for water ice.

### Energy and biological semantics

Thermation workflows record energy input/output, stored internal-energy change, work terms, boundary conditions and uncertainty. "Heat becomes shell integrity" is a hypothesis requiring an identified energy-conversion mechanism; it is not a default effect.

Cell proliferation, viability, mitochondrial abundance/biogenesis, mitochondrial network organization and population growth are separate typed subjects and metrics. No generalized "functional density" field may collapse them.

### Governance invariant

Climate thresholds may trigger infrastructure-readiness alerts and voluntary emergency-planning workflows only. They cannot trigger human enrollment, Archival Subject status, confinement or denial of ordinary services. Age is not consent. The CP profile remains read-only and advisory.
