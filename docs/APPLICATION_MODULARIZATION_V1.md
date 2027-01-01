# Reaper — Application Modularization v1

**Product boundary:** Reaper Studio language workbench  
**Portfolio task:** `2027-01-01-application-modularization`  
**Status:** canonical target map created; source migration is not yet claimed complete.

## User-facing product

Keep the complete Reaper experience intact. The user reaches a cohesive product through its canonical entry points: reaper-studio; reaper CLI and REPL; LSP and DAP protocol adapters. Internal modules are implementation boundaries, not separately installed applications or fragmented user workflows.

## Canonical module ownership

| Module | Responsibility | Owns | Contract |
|---|---|---|---|
| `source-frontend` | Own lexing, parsing, source profiles, syntax trees and source maps for Reaper without duplicating frontends. | grammar, AST, source profile | frontend API |
| `semantic-core` | Own symbol resolution, types, overloads, effects and the canonical semantic diagnostic model. | symbols, types, effects, diagnostics | semantic analysis API |
| `flowir-verifier` | Own canonical typed FlowIR, invariant verification and capability/effect admission before lowering. | typed FlowIR, verification receipts | FlowIR and verifier contracts |
| `lowering-targets` | Own verified transformations, backend selection and versioned ABI/object/runtime target packs. | lowering passes, target pack metadata, artifact format | target pack API, ABI contracts |
| `developer-services` | Provide shared incremental compiler sessions, diagnostics, code actions, debugging and project services to every frontend. | sessions, diagnostics routing, code actions, debug state | compiler service API, LSP/DAP contracts |
| `studio-shell` | Remain the complete user-facing application; route Studio pages and commands through the shared compiler and project services. | workspace lifecycle, command registration, application navigation | Studio application API |

Implementation roots currently identified: `language/`, `compiler/`, `runtime/`, `reaper/`, `studio/`, `contracts/`, `tests/`. The manifest `config/application-modules.v1.json` is the machine-readable module ownership map.

## Canonical data and compatibility

- APIs, ABI, schemas and stable identifiers stay canonical under their current owners.
- Domain data, project/workspace state, preferences and project history stay in the canonical stores described in the manifest: Versioned language, compiler, LSP/DAP and target-pack APIs remain canonical; one grammar and one typed FlowIR verifier define semantics. Reaper source programs, packages, target metadata and project content stay owned by their named language/toolchain modules. Studio, CLI, LSP and DAP preferences resolve through one application settings service; no frontend-specific duplicate settings store. Workspace state, open documents, build receipts, diagnostics history and project navigation state retain stable IDs and recoverable history. Compiler version, target-pack version, source revision, build inputs and emitted-artifact hashes remain recorded.
- Old entry points are not renamed or deleted during the initial inventory. Exact legacy aliases will be added only after locating real callers and entry paths; none are guessed in this first map.
- Once identified, each old entry point becomes a thin facade to its canonical module. It must not own duplicate state or repeat implementation logic.

## Migration order

1. Inventory actual files, callers, settings stores, serialized formats, generated outputs and entry points.
2. Consolidate one responsibility at a time behind the module's canonical API.
3. Add compatibility facades and migrate internal callers in controlled batches.
4. Verify parity for normal, boundary, failure, persistence, restart and recovery behavior.
5. Remove superseded code and aliases only after every cleanup gate is evidenced.

## Cleanup is deliberately gated

Do not delete legacy implementation, user data, project files, settings or history in this phase. Old implementation code is removed only after no live callers remain, supported consumers have migrated, parity tests pass, rollback is proven, and build/CI/package/docs no longer reference it. Preserve Git provenance and record every retirement with successor module and verification evidence.

The portfolio-wide rules are maintained in [Reaper's modularization standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/APPLICATION_MODULARIZATION_PORTFOLIO_STANDARD_V1.md). The canonical manifest shape is defined by [application-modules.v1.schema.json](https://github.com/Ivan-VHS/Reaper/blob/main/schemas/application-modules.v1.schema.json).
