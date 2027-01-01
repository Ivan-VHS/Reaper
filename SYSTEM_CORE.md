# Reaper — system core

**Canonical graph:** `.architecture/system-core.v1.json`  
**Schema:** `.architecture/system-core.v1.schema.json`  
**Validation:** `python tools/validate_system_core.py`

Reaper is organized as a modular monolith around language semantics, compilation, execution, developer services and an explicit game-engine policy boundary. The composition root connects the modules; it does not reimplement the modules' algorithms.

## Composition root

`composition` is the sole entrypoint. It reaches every owned module through explicit, acyclic dependencies.

## Owned subsystems

### `semantic-core` — implemented

Canonical syntax/semantic rules and compatibility versioning.

Sources: `language/semantic_core.v1.json`, `docs/REAPER_SEMANTIC_CORE_V1.md`

Verification: `tests/game_engine_roadmap_100.rpr`
### `compiler-pipeline` — partial

Typed intermediate representations, verification and lowering boundaries.

Sources: `backend/foundations.rpr`, `backend/game_engine_roadmap_100.rpr`

Verification: `tests/game_engine_roadmap_100.rpr`
### `runtime-execution` — partial

Execution lifecycle, resource budgets and explicit host effects.

Sources: `applications/reaper/application_core.rpr`, `applications/shells/core.rpr`

Verification: `applications/vhs_agent_code_helper/tests/conformance.rpr`
### `developer-services` — partial

CLI/Studio/LSP/DAP policy and safe project-facing tooling.

Sources: `applications/vhs_agent_code_helper/src/core/session.rpr`, `applications/vhs_agent_code_helper/src/core/source_policy.rpr`

Verification: `applications/vhs_agent_code_helper/tests/native_runtime_contract.rpr`
### `game-integration-policy` — partial

Reaper-authored stage IDs, maturity, predecessor and acceptance contracts for consuming game engines; this module defines policy/integration requirements and does not implement the reusable engine runtime.

Sources: `backend/game_engine_roadmap_100.rpr`

Verification: `tests/game_engine_roadmap_100.rpr`

## Migrated requirements

The manifest preserves 267 requirement records in 26 subsystem-owned groups. Group counts and maturity/status are traceability metadata, not a completion percentage.

- **Abyssal Core** → `semantic-core`: 10 records
- **The Covenant** → `runtime-execution`: 10 records
- **The Face** → `developer-services`: 10 records
- **The Memory** → `runtime-execution`: 10 records
- **The Pulse** → `compiler-pipeline`: 10 records
- **The Proof** → `compiler-pipeline`: 10 records
- **The Foundation** → `composition`: 10 records
- **The Soul** → `semantic-core`: 10 records
- **The Craft** → `compiler-pipeline`: 10 records
- **The Style** → `developer-services`: 10 records
- **I. Архитектура, границы и контракты (1–12)** → `semantic-core`: 12 records
- **II. Данные, хранилища, схемы и транзакции (13–24)** → `runtime-execution`: 12 records
- **III. Производительность, ресурсы и масштабирование (25–36)** → `compiler-pipeline`: 12 records
- **IV. Отказоустойчивость, процессы и протоколы (37–46)** → `runtime-execution`: 10 records
- **V. Безопасность, права и защита данных (47–56)** → `runtime-execution`: 10 records
- **VI. Наблюдаемость, тестирование, выпуск и эволюция (57–66)** → `developer-services`: 10 records
- **Game-engine integration: Core & Build** → `game-integration-policy`: 10 records
- **Game-engine integration: Platform & Input** → `game-integration-policy`: 10 records
- **Game-engine integration: Math & ECS** → `game-integration-policy`: 10 records
- **Game-engine integration: Rendering** → `game-integration-policy`: 10 records
- **Game-engine integration: Physics & Combat** → `game-integration-policy`: 10 records
- **Game-engine integration: Animation** → `game-integration-policy`: 10 records
- **Game-engine integration: Audio** → `game-integration-policy`: 10 records
- **Game-engine integration: Assets & UI** → `game-integration-policy`: 10 records
- **Game-engine integration: Netcode & Scripting** → `game-integration-policy`: 10 records
- **Game-engine integration: Optimization & Ship** → `game-integration-policy`: 11 records

## Lifecycle and evidence

Initial state: `cold`. Readiness is granted only after required dependencies complete their own initialization and verification. The validator checks module identity, dependency closure, cycle freedom, lifecycle references and the existence of every module source/test file. Requirement records preserve their own source status and acceptance criteria.

## Authority and boundaries

The system-core graph is the active source of subsystem ownership, dependencies, lifecycle and requirement mapping. Numbered documents are historical inputs or compatibility contracts, not independent backlogs or completion scores.

- The versioned semantic contract is authoritative over incidental behavior of any one runtime.
- Reference, bytecode and native backends advertise independent feature maturity and pass the same applicable conformance fixtures.
- Host effects require explicit versioned capabilities; language source does not grant filesystem, process, device or network privilege.
- Diagnostics, source spans and resource outcomes are stable interfaces, not unstructured log text.

- The composition root orchestrates owned modules; it does not duplicate their domain algorithms.
- Cross-repository capabilities are consumed through versioned contracts and explicit adapters, never shared mutable state.
- A declared capability is not evidence of execution, hardware access, safety, or production readiness.
