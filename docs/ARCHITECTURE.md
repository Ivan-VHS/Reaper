# Architecture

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

The current Python stack IR/verifier, bytecode VM, partial type checker and C17 scalar AOT compiler are existing components, not one shared compiler pipeline yet. The native AOT compiler currently consumes the parsed AST directly; Typed AST v1 and a cross-backend IR envelope remain explicit migration gates. See [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) and the [conformance corpus](../conformance/README.md).

## Reaper System Features v1

The native C17 systems ABI provides ten bounded contracts: compile-time contract graph validation, zero-allocation arena slots, cooperative worker budgets, aggregate reconcile planning, ephemeral scope wiping, revision-bound mutation authorization, UTC lease windows, fixed-bucket latency summaries, local-only effect validation and paired rollback plans. The .rpr syntax and compiler/runtime bindings remain pending; see [System Features v1](REAPER_SYSTEM_FEATURES_V1.md) and [its ADR](ADR_SYSTEM_FEATURES_V1.md).

## Snapshot integrity audit

The native core exposes a bounded, read-only aggregate snapshot audit through include/reaper/snapshot_audit.h. It validates snapshot manifests and compares sorted logical shard metadata; it does not inspect individual records, connect to services or persist changes. Direct .rpr standard-library bindings remain pending. See [Snapshot integrity audit capability](SNAPSHOT_INTEGRITY_CAPABILITY.md) and [its ADR](ADR_SNAPSHOT_INTEGRITY.md).

## Integrated product layer

Reaper exposes eighteen in-process product services through `reaper.products` and the Studio product registry. The canonical workflow product name is **Doopraul** (replacing the earlier planning name Patakee). Product services share the Python reference host and do not claim C17 parity. See [INTERNAL_PRODUCTS.md](INTERNAL_PRODUCTS.md) for responsibilities, operations and safety boundaries.


## Architecture foundation registry

The native C17 core exposes a stable 66-concept architecture catalog and nine semantic layers through include/reaper/architecture.h. It provides exact key/Russian-name lookup, bounded dependency graph validation, cycle detection and deterministic dependency-first ordering. The registry is metadata and graph validation only: it does not instantiate runtimes, containers, host services or hardware access. See [REAPER_ARCHITECTURE_FOUNDATION_66.md](REAPER_ARCHITECTURE_FOUNDATION_66.md).


## Repository OS semantic and policy layer

The Repository OS integration is a Reaper-owned semantic layer over versioned repository, contract, architecture, artifact, snapshot and evidence records. It extends the existing Semantic Core, Typed AST, Reaper IR and dependency graph work; it does not create a second language runtime or a privileged repository service.

- **Ontology and identity:** stable entity IDs, schema versions, ownership and lifecycle states.
- **KnowledgeIR:** typed nodes/relations with evidence-backed constraints and deterministic projections.
- **PlanIR:** ordered declarative operations with explicit targets, dependencies, preconditions, postconditions, evidence and effects.
- **Verification:** deterministic architecture ordering, contract/evidence validation, artifact provenance references, snapshot ancestry, lifecycle transitions and automatic approval policy gates.
- **Ownership:** Pytyliki supplies bounded local repository inventory and evidence collection; DAK owns package storage, channels, publication, installation, updates and recovery execution.

The Reaper-native validator is at `selfhost/repository_os.rpr`; its machine contract is `language/repository_os.v1.json`. This increment is **partial**: it validates supplied records and plans. It does not crawl Git or filesystems, cryptographically verify signatures, persist immutable snapshots, publish packages, mutate repositories or execute recovery. See [Repository OS Integration v1](REAPER_REPOSITORY_OS_V1.md).
