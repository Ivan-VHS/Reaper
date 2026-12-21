# Wild Infrastructure — Reaper NEXT-10

**Scope:** domain contracts, event validation and supervised workflow decisions only. No network daemon, physical actuator or consciousness-preservation claim.

## Known / Inferred / Unknown
- **Known:** Reaper is the canonical language for application/domain policy and orchestration; RPR contract modules and conformance fixtures are already used in this repository.
- **Inferred:** Wild Infrastructure can be represented as versioned local domain records and state-transition policies.
- **Unknown:** final deployment topology, sensor vendors, authentication principal mapping and operational service-level objectives.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Define event, idempotency and capsule-state contracts | Existing RPR domain patterns | Conformance vectors pass | Syntax/runtime drift; use repository parser | High | In progress |
| 2 | Validate event size, identifiers and severity | Stage 1 | Invalid and boundary fixtures rejected | Numeric bounds; keep limits conservative | High | Ready |
| 3 | Add local action-admission policy | Stage 1 | Mutating/unknown actions denied | Policy could be mistaken for host enforcement | High | Ready |
| 4 | Add workflow correlation and replay rules | Stages 1–3 | Deterministic replay fixture | Event ordering requirements unknown | Medium | Predicted |
| 5 | Define stable event schemas | Stage 1 | JSON Schema and RPR parity | Schema version drift | Medium | Predicted |
| 6 | Add audit record mapping | Stage 4 | Source and correlation preserved | Sensitive payload leakage | Medium | Predicted |
| 7 | Add platform adapter contracts | DAK and Pytyliki interfaces | Contract tests across repositories | ABI not yet settled | Medium | Predicted |
| 8 | Add incident aggregation policy | Stages 4–7 | Duplicate incidents collapse deterministically | False correlation | Medium | Predicted |
| 9 | Add performance / replay stress fixtures | Stable event model | Bounded execution and queue tests | No workload baseline | Low | Predicted |
| 10 | Review operational deployment profile | Verified adapters | Threat model and deployment ADR | Deployment requirements unknown | Low | Predicted |

The first stage is implemented on the feature branch; CI and downstream integration remain pending.
