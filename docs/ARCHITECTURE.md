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

A bounded Reaper-authored pipeline now connects the existing lexer and statement parser to top-level name/type checks, Typed AST v1, HIR v1, verified basic-block MIR, CFG projection, constant folding and dead-code elimination for a straight-line integer-oriented source subset. The pipeline preserves the current bootstrap code-point spans and does not yet lower branches, loops or functions. The experimental C17 scalar AOT compiler remains separate and still consumes the parsed AST directly; this change does not add a machine-code or object-file backend. See [Compiler pipeline v1](COMPILER_PIPELINE_V1.md), [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) and the [conformance corpus](../conformance/README.md).

## Reaper System Features v1

The native C17 systems ABI provides ten bounded contracts: compile-time contract graph validation, zero-allocation arena slots, cooperative worker budgets, aggregate reconcile planning, ephemeral scope wiping, revision-bound mutation authorization, UTC lease windows, fixed-bucket latency summaries, local-only effect validation and paired rollback plans. The .rpr syntax and compiler/runtime bindings remain pending; see [System Features v1](REAPER_SYSTEM_FEATURES_V1.md) and [its ADR](ADR_SYSTEM_FEATURES_V1.md).

## Snapshot integrity audit

The native core exposes a bounded, read-only aggregate snapshot audit through include/reaper/snapshot_audit.h. It validates snapshot manifests and compares sorted logical shard metadata; it does not inspect individual records, connect to services or persist changes. Direct .rpr standard-library bindings remain pending. See [Snapshot integrity audit capability](SNAPSHOT_INTEGRITY_CAPABILITY.md) and [its ADR](ADR_SNAPSHOT_INTEGRITY.md).

## Integrated product layer

Reaper exposes eighteen in-process product services through `reaper.products` and the Studio product registry. The canonical workflow product name is **Doopraul** (replacing the earlier planning name Patakee). Product services share the Python reference host and do not claim C17 parity. See [INTERNAL_PRODUCTS.md](INTERNAL_PRODUCTS.md) for responsibilities, operations and safety boundaries.


## Architecture foundation registry

- Preserve source compatibility or document a deliberate language-version break.
- Keep lexer, parser, runtime and CLI responsibilities separate.
- Keep semantics deterministic and testable.
- Add built-ins only with explicit argument validation, bounded work and documented effects.
- Keep I/O effects explicit; never silently grant filesystem, network or process access.
- Keep Python as the implementation host for the current milestone; native compilation and self-hosting are future work.
- Keep optional tooling outside the interpreter's required runtime dependency set.

## MCST Elbrus E2K target profile

The --target-info CLI option reports host architecture metadata from Python's platform module. An E2K host is labelled VLIW/E2K, but the active execution backend remains the Python tree-walk interpreter. This report is host discovery, not cross-compilation target selection, compiler identification, native code generation or a hardware capability probe.

See [ELBRUS_E2K.md](ELBRUS_E2K.md) for the AETHER-ANAS mapping, MCST references and staged native-backend acceptance gates.
