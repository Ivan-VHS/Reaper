# Reaper — System Core

**Canonical graph:** `.architecture/system-core.v1.json`  
**Schema:** `.architecture/system-core.v1.schema.json`  
**Validation:** `python tools/validate_system_core.py`

The manifest contains the migrated 100-item architecture register and the 66 Reaper backend/runtime requirements as subsystem-owned groups. Original acceptance, status and evidence data remain attached to their owning modules; this is traceability, not a completion score.

This repository is organized as a domain-owned modular monolith. The composition root coordinates the six subsystems below; it does not reimplement their algorithms or absorb responsibilities owned by another project.

## Composition root

`composition` is the sole declared composition entrypoint. Every subsystem must be reachable through its dependency graph; cyclic dependencies are rejected.

## Owned subsystems

### `semantic-core`

Canonical syntax/semantic rules and compatibility versioning.

Sources: `language/semantic_core.v1.json`, `docs/REAPER_SEMANTIC_CORE_V1.md`

Verification: `tests/game_engine_roadmap_100.rpr`
### `compiler-pipeline`

Typed intermediate representations, verification and lowering boundaries.

Sources: `backend/foundations.rpr`, `backend/game_engine_roadmap_100.rpr`

Verification: `tests/game_engine_roadmap_100.rpr`
### `runtime-execution`

Execution lifecycle, resource budgets and explicit host effects.

Sources: `applications/reaper/application_core.rpr`, `applications/shells/core.rpr`

Verification: `applications/vhs_agent_code_helper/tests/conformance.rpr`
### `developer-services`

CLI/Studio/LSP/DAP policy and safe project-facing tooling.

Sources: `applications/vhs_agent_code_helper/src/core/session.rpr`, `applications/vhs_agent_code_helper/src/core/source_policy.rpr`

Verification: `applications/vhs_agent_code_helper/tests/native_runtime_contract.rpr`

## Lifecycle and evidence

Initial state: `cold`. Readiness is granted only after required dependencies complete their own initialization and verification. The validator checks module identity, dependency closure, cycle freedom, lifecycle references and the existence of every declared source and test file.

## Architecture authority

The system-core graph is the active source of subsystem ownership, dependency order, lifecycle and evidence references. Older numbered catalogues and rule registers are historical input, not independent backlogs or completion scores. A future capability belongs in the owning subsystem with a versioned contract and executable verification; it is not added as another top-level checklist item.

## Boundaries

- The composition root orchestrates owned modules; it does not duplicate their domain algorithms.
- Cross-repository capabilities are consumed through versioned contracts and explicit adapters, never shared mutable state.
- A declared capability is not evidence of execution, hardware access, safety, or production readiness.


### `game-integration-policy`

Reaper-owned game-engine stage contracts, dependency IDs, maturity and acceptance criteria; not engine runtime implementation.

Sources: `backend/game_engine_roadmap_100.rpr`

Verification: `tests/game_engine_roadmap_100.rpr`
