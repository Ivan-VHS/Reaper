# Reaper — local Ivan-VHS architecture profile v1

**Product:** Reaper  
**Domain:** programming language, compiler, semantic contracts and cross-project orchestration  
**Centre:** Flow Compiler / VHS Foundry

This document applies the [portfolio architecture](IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md) to Reaper itself. The machine-readable path and ownership map is [.vhs/repository-architecture.v1.json](../.vhs/repository-architecture.v1.json). Naming and compatibility decisions follow the [Ivan-VHS Naming Standard v1](IVAN_VHS_NAMING_STANDARD_V1.md).

## Local layers

| Layer | Existing anchors | Responsibility |
|---|---|---|
| Foundation | `include/`, `src/`, `reaper/` | Compiler primitives, source spans, diagnostics and semantic services |
| Contracts | `contracts/`, `schemas/`, `language-fabric/` | Language profiles, FlowIR, module calls and exchange contracts |
| Systems | `backend/`, `domains/`, `reaper/` | Frontend, type/effect analysis, verifier and target lowering |
| Frameworks | `frameworks/`, `rivet/` | Reusable compiler, module, workflow and application frameworks |
| Subroutines | `modules/`, `domains/`, `integrations/` | Reusable semantic operations and upper workflow orchestration |
| Applications | `applications/`, `studio/`, `editors/` | Compiler Studio, editors and application projections |
| Tools | `tools/`, `reaper_scripts/` | CLI, validators, conformance and developer tools |
| Design | `design-system/`, `assets/`, `mora/` | Product visual language and Studio surfaces |
| Coordination | `federation/`, `rivet/`, `kontexa/` | VHS Foundry registry, module routing and orchestration |
| Flagship | `studio/`, `mora/` | Studio composition over compiler and policy services |
| Delivery | `CMakeLists.txt`, `Makefile`, `tests/`, `conformance/` | Build, testing, language conformance and release evidence |

“Existing anchors” refer to paths in the default-branch tree when this profile was prepared. They do not prove implementation completeness. The feature matrix, tests and workflow evidence remain the authority for maturity claims.

## Reaper's portfolio role

Reaper is the portfolio coordinator for **contracts and policy**, not the owner of every peer implementation.

- **Pytyliki** supplies bounded native mechanisms, host characterization and performance receipts.
- **OPlague** supplies its device/package inspection artifacts under its own safety and maturity rules.
- **VentuSample** owns audio graph semantics, DSP and deterministic offline rendering.
- **DAK** owns its kernel, boot, DABI64 and native OS services.
- **Kaskad** owns mathematical definitions, proof obligations and epistemic status.
- **Ynifed** owns decision records and its bounded, declared federation.
- **MEMENTO** owns tasks, memos, alerts and reminders.
- **SAM** owns merge eligibility and auto-merge request policy; GitHub performs the merge.
- **Kungen** owns its authored curriculum, method records and educational publication.

Cross-repository work uses versioned contracts, reference artifacts or workflow handoffs. Do not add a hidden runtime import or expand the Ynifed six-repository federation as a side effect of this portfolio map.

## Reaper-specific acceptance path

1. Compile a real source program through the frontend, semantic checks, verifier and a supported backend.
2. Make CLI, Studio and LSP consume the same typed diagnostics and compile result.
3. Validate versioned module and portfolio profile schemas.
4. Enforce dependency direction and declared peer boundaries in CI.
5. Keep native execution, foreign-language support and hardware capabilities evidence-gated.
