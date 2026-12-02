# Architecture

## Native C17 module boundaries

The CMake build now exposes independent targets for division, hardware descriptors, locale tags, evolution policy, token catalogue, capability operations, provenance lineage, architecture registry, snapshot auditing and system-feature contracts. `reaper_core` remains the public aggregate and links these modules through explicit PUBLIC dependencies. The token-catalog test remains an aggregate integration test because it also exercises lexer tokenization. See [Native module boundaries and staged decomposition](ARCHITECTURAL_RESTRUCTURING_V1.md) for the ownership map and migration gates.


| Layer | Responsibility |
|---|---|
| CLI / Studio | source input, run/check/debug, reports |
| Lexer | deterministic tokens and source spans |
| Semantic Core v1 | normative language behavior, scope/evaluation rules and conformance contract |
| Python parser/runtime | temporary compatibility implementation and executable differential oracle |
| Native C17 | token stream, expression AST, checked IR, limited lowering, read-only aggregate snapshot audit |
| MOST | exact keyword canonicalization before the same parser |
| QCS | independent hardware-domain syntax validation |
| Adapters | versioned JSON and explicitly selected native ABI |
| Workframe planner | frameworks/workframe_autoscaling.rpr | 60 versioned kinds, deterministic in-memory creation and bounded autoscale plans in the reference runtime |
| Native architecture registry | 66 stable concepts, nine layers, bounded dependency-graph validation and deterministic ordering |
| Tests | syntax, semantics, bounds, negative cases and integrations |

Reaper source → tokens → AST → semantic analysis → execution. Semantic Core v1 is normative; the Python tree-walk runtime is a temporary compatibility implementation, not semantic authority. The bytecode VM and native C17 AOT remain separate maturity tracks until their declared feature sets pass conformance. Studio is Windows-only.

A bounded Reaper-authored pipeline now connects the existing lexer and statement parser to top-level name/type checks, Typed AST v1, HIR v1, verified basic-block MIR, CFG projection, constant folding and dead-code elimination for a straight-line integer-oriented source subset. The pipeline preserves the current bootstrap code-point spans and does not yet lower branches, loops or functions. The experimental C17 scalar AOT compiler remains separate and still consumes the parsed AST directly; this change does not add a machine-code or object-file backend. See [Compiler pipeline v1](COMPILER_PIPELINE_V1.md), [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) and the [conformance corpus](../conformance/README.md).

## Reaper System Features v1

The native C17 systems ABI provides ten bounded contracts: compile-time contract graph validation, zero-allocation arena slots, cooperative worker budgets, aggregate reconcile planning, ephemeral scope wiping, revision-bound mutation authorization, UTC lease windows, fixed-bucket latency summaries, local-only effect validation and paired rollback plans. The .rpr syntax and compiler/runtime bindings remain pending; see [System Features v1](REAPER_SYSTEM_FEATURES_V1.md) and [its ADR](ADR_SYSTEM_FEATURES_V1.md).

## Snapshot integrity audit

The native core exposes a bounded, read-only aggregate snapshot audit through include/reaper/snapshot_audit.h. It validates snapshot manifests and compares sorted logical shard metadata; it does not inspect individual records, connect to services or persist changes. Direct .rpr standard-library bindings remain pending. See [Snapshot integrity audit capability](SNAPSHOT_INTEGRITY_CAPABILITY.md) and [its ADR](ADR_SNAPSHOT_INTEGRITY.md).

## Integrated product layer

Reaper exposes eighteen in-process product services through `reaper.products` and the Studio product registry. The canonical workflow product name is **Doopraul** (replacing the earlier planning name Patakee). Product services share the Python reference host and do not claim C17 parity. See [INTERNAL_PRODUCTS.md](INTERNAL_PRODUCTS.md) for responsibilities, operations and safety boundaries.


## Architecture foundation registry

The native C17 core exposes a stable 66-concept architecture catalog and nine semantic layers through include/reaper/architecture.h. It provides exact key/Russian-name lookup, bounded dependency graph validation, cycle detection and deterministic dependency-first ordering. The registry is metadata and graph validation only: it does not instantiate runtimes, containers, host services or hardware access. See [REAPER_ARCHITECTURE_FOUNDATION_66.md](REAPER_ARCHITECTURE_FOUNDATION_66.md).


## Unified first-party framework registry

The first-party framework system is discoverable through frameworks/catalog.rpr. It composes the five architectural foundations from frameworks/foundation.rpr with nineteen governance-domain descriptors from frameworks/governance.rpr. The catalog normalizes both groups to a versioned registry shape and validates stable IDs, unique slugs and dependency references.

The sixty frame/workframe kinds in frameworks/workframe_autoscaling.rpr remain a separate taxonomy and are exposed separately by the registry. They are not counted as domain frameworks. The governance descriptors are specified metadata, not completed administrative workflows or legal authorities; see GOVERNANCE_FRAMEWORKS_V1.md and the executable fixture examples/framework_registry.rpr.

## Backend foundations v1

The executable Reaper module `backend/foundations.rpr` owns the canonical registry for twelve backend foundations: `memory.arena`, `memory.lifetime`, `target.simd`, `hardware.interrupt`, `hardware.dma`, `hardware.mmio`, `abi.dabi64`, `execution.replay`, `format.write_into`, `target.dispatch`, `runtime.panic` and `security.capability`. It validates stable IDs, contract/mechanism ownership, maturity states, effects, dependency references and deterministic dependency order.

Reaper owns the language-facing contracts and validation. Pytyliki owns target-specific native mechanisms for SIMD, interrupts and DMA; privileged device access and authority issuance remain with trusted platform adapters. Existing arena, MMIO, DABI64 and host-capability implementations are reused rather than duplicated. Registry entries do not imply completed compiler bindings, physical hardware access or backend parity. See [Backend Foundations v1](REAPER_BACKEND_FOUNDATIONS_V1.md).



## Native division bootstrap module

The checked Euclidean-division and balanced-partition helpers are isolated in
`modules/division/` and built as `reaper_division` (C17). The module has no
compiler, runtime, parser or host-adapter dependency. The native bootstrap
aggregate `reaper_core` retains a public transitive link for compatibility,
while `tests/test_division.c` links directly to the module. This extraction
changes build ownership only; it does not define language semantics or claim
feature parity for the canonical `.rpr` implementation.
