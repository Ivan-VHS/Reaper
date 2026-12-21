# Scientific Continuity Domain v1

**Contract:** `vhs.scientific-continuity.v1`  
**Canonical owner:** Reaper  
**Status:** research-domain extension and first validator surface for the existing Life Continuity Observatory (LCO); not a medical device, clinical protocol, cryogenic controller, or demonstrated immortality system.

## 1. Purpose and relationship to existing LCO/HC-CRG contracts

This document is an evidence/protocol layer, not a replacement for the existing domain profiles. Reaper's LCO domain contract remains the domain workflow profile; DAK's LCO Observation v1 remains the operational non-identifying observation envelope; and Reaper's HC-CRG policy module remains the participant-consent and lifecycle governance state machine. The scientific-continuity records add claim, evidence, protocol, preservation-case and digital-representation objects. Adapters must preserve IDs, units, timestamps, quality states, provenance and uncertainty when mapping LCO observations into this record model. Participant consent is referenced through HC-CRG and is not re-invented as a second enrollment state machine.

## 1. Purpose and non-claims

This domain turns the "Crystalline Pact / Digital Necropolis / Wild Infrastructure" concepts into versioned, testable research objects. It covers measurements, evidence, claims, protocols, preservation cases, digital representations, materials, environmental observations and durable information archives.

It does **not** assert that:
- a distinct "true ice" exists outside chemistry or the periodic table;
- cooled water ceases to be ice, or that ordinary water has a measurable "soul";
- polypropylene or polyurethane are non-ageing or indefinitely stable;
- cryopreservation can currently revive a human;
- an archived or emulated person is necessarily the same conscious subject;
- heat management, darkness, vegetation, bats, rust or cliff geometry create non-classical biological effects;
- age or climate can justify compulsory preservation of people.

Unusual concepts may enter as hypotheses only after operational definitions, measurable predictions and possible falsifiers are supplied.

## 2. Epistemic type system

Every statement must be represented as one of the following distinct objects:

| Object class | Meaning | Permitted conclusion |
|---|---|---|
| Definition | Operational meaning of a term | Defines the data model; does not establish a natural law |
| Assumption | Explicit premise used in a model | Conditional result only |
| Hypothesis | Falsifiable proposed explanation or effect | Requires a protocol and disconfirming outcomes |
| Observation | Measurement made under declared conditions | Supports only the sampled context |
| Experimental result | Outcome of a specified intervention | Supports only tested endpoints and populations |
| Computational result | Output of a pinned algorithm and dataset | Supports only the modeled scope and numerical tolerance |
| Finite verification | Exhaustive check over a declared finite domain | Does not prove an unrestricted universal statement |
| Proof record | Formal derivation with dependencies and proof artifact | Must be independently reviewable |
| Engineering qualification | Evidence that an artifact meets specified requirements | Does not imply clinical efficacy |
| Ethical determination | Review/consent/access decision | Is not a scientific result |

The machine-readable status vocabulary follows the existing Reaper/Kaskad epistemic boundary: `proposed`, `assumption`, `axiom`, `definition`, `claim`, `finite_evidence`, `proof_record`, `reviewed`, `disputed`, `rejected`, plus explicit application states `open_hypothesis` and `application_model_not_theorem`. A test, model fit, vendor statement or single publication must never auto-promote a claim to a theorem or consensus.

Each claim requires a scope, assumptions, limitations, evidence references, counterexamples where available, and review history.

## 3. Measurement contract

Every numerical observation must include:
- a stable record and sample identifier;
- measurand, numeric value and unambiguous unit;
- uncertainty type and value (or an explicit unknown state);
- UTC timestamp plus clock domain, synchronization state and timing uncertainty;
- method identifier and instrument identity;
- calibration state and calibration traceability;
- environmental/sample conditions and replicate identifier;
- quality flags, exclusions and raw-data provenance;
- content hash, software revision and transformation history.

Use SI quantities and symbols as the primary scientific vocabulary; use UCUM codes at machine interfaces where interoperable unit exchange is required. Never store a naked number whose physical unit can be guessed. Missing, estimated and rejected values are explicit states, never silently replaced with zero.

Synchronized measurements must declare whether timestamps share a clock, how offsets/drift were estimated, the uncertainty of synchronization and the resampling/interpolation policy. Synchronization is not inferred merely because timestamps are close.

## 4. Experimental protocol requirements

A protocol is not executable/approved merely because it is well-formed. It must carry:
1. research question, objective and primary/secondary hypotheses;
2. design type and system boundary;
3. pre-registration state and immutable protocol version;
4. target population/sample definition, sample-size rationale, inclusion/exclusion criteria;
5. controls, randomization and blinding where applicable;
6. primary and secondary endpoints with operational definitions;
7. instruments, methods, calibration and measurement uncertainty;
8. statistical analysis plan, multiplicity/error policy and missing-data treatment;
9. data retention, format, access and integrity plan;
10. risk assessment, ethics decision, informed-consent state and withdrawal path;
11. deviations, adverse events, null results and failed replications.

For animal research, reporting must map to ARRIVE 2.0. Human-subject and human-derived-material projects require the applicable independent ethics review, lawful basis and documented consent/authorization before data collection or intervention. A pending or rejected review blocks execution.

## 5. Biological preservation research

Preservation is a family of research methods, not a proven route to revival. Each case must state the preserved object (cell, tissue, organ, neural tissue, whole organism or human remains), method, specimen history, pre-existing damage, material composition, hazard inventory, measured endpoints, quality criteria and limitations.

Relevant endpoint families:
- **Structural:** gross integrity, regional uniformity, ultrastructure, membrane and synaptic morphology, tissue shrinkage/expansion, ice-crystal or phase-change damage where relevant.
- **Chemical:** cryoprotectant identity/concentration, distribution, residual toxicity, pH/osmolality and chemical degradation.
- **Thermal:** sample-core and boundary temperature histories, gradients, rates, thermal hysteresis and instrument uncertainty.
- **Functional:** viability, electrophysiology, metabolic activity, network response and recovery of specified function after the method.
- **Reproducibility:** independent specimens, operators, laboratories, controls, predeclared exclusions and raw-data availability.

A structural endpoint is not a functional endpoint. Neuronal activity in a tissue slice is not whole-brain recovery. Whole-brain structure is not proof of memory retention. Memory/task performance is not by itself proof of subjective identity continuity.

No human preservation procedure or subject selection is authorized by this specification. Clinical or human-subject use requires independent ethical, legal and medical governance outside this software contract.

## 6. Water, phases and the proposed "True Ice"

The accepted chemical record is that ordinary ice is solid water (H2O); vitrified water-containing systems and crystalline ice are different physical states of water-containing materials, not evidence of a new element or substance outside chemistry. The phrase "True Ice" may remain only as a project nickname for a future, chemically characterized candidate material.

To become a scientific material claim, it must provide composition, synthesis/formation conditions, phase identity, structure, reproducible spectroscopy/diffraction evidence, thermodynamic characterization, stability range, impurity profile, toxicity/compatibility data and independent replication. A claimed botanical influence must identify the organism, candidate molecule or mechanism, controls and a falsifiable causal pathway.

Water-quality assessment and cryopreservation suitability are different decisions. Water is not declared suitable for tissue preservation solely by spectral "bio-resonance"; a preservation formulation must be characterized for its actual constituents, osmolality, pH, sterility/endotoxin where relevant, viscosity, thermal behavior, toxicity and method-specific performance.

## 7. Materials and wild infrastructure criteria

### PP/PU enclosure materials
Record exact polymer grade, additives, manufacturing lot, geometry, weld/joint design and exposure conditions. Qualification must cover tensile/compressive/flexural properties, impact and fatigue, creep, thermal cycling, dimensional stability, permeability, chemical compatibility, fire behavior, outgassing, moisture and ageing under the stated environment. "Non-ageing" is not a test result; it is an unsupported absolute claim unless a finite design life and bounded conditions are specified.

### Rust / weathering steel
Distinguish controlled patina on suitable weathering steel from uncontrolled corrosion. Measure mass loss, section loss, adhesion, coating/patina stability, chloride exposure, wet/dry cycling and structural consequence. Rust is not a universal barrier and is not assumed to retain reliable magnetic data.

### Cliffs and rock sites
A site record requires geological mapping, discontinuities, slope stability, rockfall/landslide assessment, seismicity, groundwater, drainage, flood/fire exposure, access, rescue routes and long-term geotechnical monitoring. A cliff is not presumed to be a stable foundation or protective boundary.

### Vines and vegetation
Record species, provenance, invasive status, climate range, seasonal growth, biomass, water uptake, root/attachment forces, maintenance, fire load, moisture effects, pest interactions and structural damage. Plants may provide shading and microclimate effects, but are not structural reinforcement without validated load testing.

### Bats and acoustic sensing
Wild bats are protected ecological actors, not maintenance robots. Record species, habitat, population and conservation constraints; use non-invasive observation and wildlife-safe engineering. Their echolocation may inspire acoustic inspection systems, but any technical sensor must be calibrated against known flaws and independently validated.

### Light through a shutter / darkness
Represent it with illuminance, spectral irradiance, time, geometry, exposure, contrast and sensor response. A narrow light path can be a passive timing or condition indicator. Darkness is low optical input, not a demonstrated quantum diagnostic field.

### Thermal processing and biological growth
Record the actual heat-transfer mechanism, boundary conditions and temperature field; use distinct endpoints for cell proliferation, viability, differentiation and biomass change. Increased cell count is not automatically improved tissue function and uncontrolled proliferation is a safety signal, not a preservation benefit.

## 8. Digital representation and identity

A digital artifact must declare its class: biographical archive, behavioral model, cognitive model, neural-emulation candidate or media archive. It must identify the source subject, permitted data provenance, coverage boundary, omitted/inferred variables, model/software revision, training/evaluation split, independent tests and limitations.

For an individual cognitive model, require held-out, subject-specific tests of memory/behavior prediction, learning and context response against generic and shuffled controls. Preserve divergences between copies. Record latency, error and failure cases. A successful functional score may establish a measured correspondence for specified tasks only.

The field `subjective_continuity_status` is deliberately restricted to `not_claimed`, `not_assessed` or `unresolved`. This contract does not certify that a digital model is conscious or numerically identical to the biological subject. Consent, withdrawal, privacy, access control, ownership and posthumous rights are first-class policy records.

## 9. Durable archives and autonomous infrastructure

Long-lived repositories should use an OAIS-style lifecycle: ingest, archival storage, data management, access, dissemination and periodic preservation planning. Preserve object identity, fixity checks, PREMIS-style events/agents/rights, format identification, dependency/runtime descriptions, migration history and restore evidence. A tape, solid-state device or paper copy is a medium, not an archival strategy by itself.

Minimum controls: independent failure domains; versioned and verified copies; append-only audit events; key escrow/recovery governance; format migration; periodic restore tests; documented RPO/RTO; power/cooling budgets; spares and repairability; physical security; disaster recovery and transparent loss reporting. Redundancy percentages and retention durations must be justified by the threat model and tested service objective.

Robotic maintenance is modelled as a capability-limited service with identity, task, safety envelope, inspection evidence, human override, maintenance log and fail-safe state. No uncontrolled actuation or medical intervention is represented as an archive action.

## 10. Climate and human rights

Climate risk may trigger continuity planning, relocation, evacuation, resource prioritization and voluntary preservation research. It does not justify compulsory capsulation, age-based eligibility, denial of movement or access to essential services. Any human participation must be voluntary, informed, revocable where feasible, non-discriminatory and independently reviewed. Emergency measures must preserve bodily autonomy and due process.

## 11. Repository and language ownership

| Repository | Backend / language structure | Scope boundary |
|---|---|---|
| Reaper | Canonical record types, evidence graph, protocol gates and domain workflows in Reaper; JSON Schema contracts | Owns domain semantics and orchestration; no clinical actuation |
| Pytyliki | Bounded native observation frames, monotonic clock synchronization, buffer ownership and sensor/device read-only adapters | Native mechanism only; no domain policy or unbounded device writes |
| Kaskad | Research program, claim ledger, proof/evidence dependencies and reproducibility manifests | Research corpus only; no promotion of hypotheses to theorems |
| DAK | User-space archive, replication, integrity, key recovery and restore service contracts | Kernel stays separate; no medical/cognitive claims |
| OPlague | Read-only inspection records for environmental/storage equipment and diagnostics | Inventory and evidence only; no driver install or device mutation |
| VentuSample | Deterministic audio/media archive metadata and render provenance | Offline audio only; no biosignal/identity inference or real-time capture |

## 12. Normative acceptance gates

A capability is not "implemented" until all applicable gates pass:
- schema: positive, negative, malformed, boundary and compatibility fixtures;
- metrology: unit validation, calibration status, uncertainty propagation and clock synchronization uncertainty;
- science: predeclared endpoints, controls, sample rationale, statistics, confounders and null-result retention;
- evidence: source hashes, exact revisions, dataset fingerprints and independent replication status;
- materials: bounded environment, ageing protocol, failure criteria and post-test inspection;
- preservation: structural and functional endpoints reported separately;
- digital representation: subject-specific held-out validation, privacy/consent checks, copy divergence and no unsupported identity claim;
- archive: periodic fixity and restore tests, migration log and verified independent copies;
- governance: independent review, revocation/withdrawal, access controls and non-coercion;
- engineering: bounded resource use, fault injection, recovery tests and versioned ABI/schema.

Every gate returns one of: `pass`, `fail`, `not_tested`, `not_applicable_with_reason`. Unknown is never silently treated as pass.

## 13. Standards alignment

This domain is designed to align with:
- BIPM SI Brochure, 9th edition, version 4.01 (2026);
- UCUM 2.2 for machine-readable units;
- FAIR principles for data findability, accessibility, interoperability and reuse;
- ARRIVE 2.0 for reporting animal research;
- ISO 14721:2025 (OAIS) for long-term digital preservation;
- PREMIS 3.0 for preservation metadata.

These references are alignment targets, not a claim of formal certification. See the source links in the pull request description.

## 14. Existing canonical contracts and integration

- LCO remains the single climate/water/thermal/biological observation workflow profile.
- DAK LCO Observation v1 is the external observation envelope for the information board; this schema is the richer research/evidence record model, not a second sensor payload format.
- HC-CRG remains the canonical human participation and consent lifecycle. Digital representation records carry a governance reference rather than duplicating consent state.
- The Kaskad LCO document and claim register remain authoritative for scientific definitions and hypothesis status.
- No new Reaper grammar keywords or parser markers are introduced by this extension. The existing accepted .rpr grammar is used; any future syntax change requires separate semantic and backend conformance work.