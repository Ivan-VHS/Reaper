# LCO Scientific Continuity Backend — Reaper NEXT-10

**Scope:** Reaper domain semantics, evidence graph, record validation, governance references and workflow orchestration. No parser syntax expansion, clinical workflow, device control or consciousness-transfer claim.

## Known / Inferred / Unknown
- **Known:** LCO is the existing Reaper domain profile; HC-CRG already governs participant consent/lifecycle; scientific-continuity schemas and an initial .rpr validator surface are on this branch.
- **Inferred:** claim/evidence/protocol objects can extend LCO while mapping operational observations from DAK without duplicating the LCO payload or consent state machine.
- **Unknown:** full .rpr runtime/compiler conformance, Draft 2020-12 semantic validation, exact mapping fixtures, production evidence graph and service adapter.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Reconcile records with LCO and HC-CRG ownership | Existing LCO and human-continuity policies | No duplicate observation envelope or consent lifecycle | Parallel source of truth; keep LCO/HC-CRG canonical | High | In progress |
| 2 | Compile and execute .rpr validators on canonical runtime | Reaper semantic core and stdlib loader | Positive/negative conformance fixtures for each validator | Unsupported syntax; reduce to accepted grammar | Medium | Ready |
| 3 | Validate Draft 2020-12 schemas and references | Schemas and fixtures | Meta-schema validation plus valid/invalid corpus | Reference mismatch; split shared definitions if needed | High | Ready |
| 4 | Map DAK LCO Observation v1 to Reaper research records | DAK schema and mapping contract | IDs, event/ingest time, units, uncertainty, calibration and provenance round-trip | Field mismatch; preserve source payload and conversion loss | Medium | Predicted |
| 5 | Add claim/evidence dependency graph and status transitions | Claim/evidence schemas | No automatic hypothesis-to-proof promotion | Status inflation; require review and provenance | Medium | Predicted |
| 6 | Connect protocol review to HC-CRG governance | Existing HC-CRG policy | Human/digital identity records require governance reference | Duplicate consent; HC-CRG remains authoritative | High | Predicted |
| 7 | Add preservation endpoint typing | Kaskad LCO H1–H8 | Structural, chemical, thermal and functional endpoints remain distinct | Clinical scope creep; research-only boundary | Medium | Predicted |
| 8 | Add digital-representation evaluation contract | Consent ref and data lineage | Held-out subject-specific tests, baselines and divergence report | Behavioral similarity misrepresented as identity | Medium | Predicted |
| 9 | Add cross-repository contract tests | DAK/Pytyliki/Kaskad schemas | Same fixtures accepted/rejected consistently | Version drift; pin schema versions and hashes | Medium | Predicted |
| 10 | Harden and qualify domain release | Stages 2–9 | CI, security, bounded execution, migration note and maturity update | CI/compiler blocker; keep draft until gates pass | Medium | Predicted |

Branch status: schemas and documents added; JSON syntax parsed. .rpr execution and schema-semantic tests remain pending. No biological capability or medical efficacy is implied.
