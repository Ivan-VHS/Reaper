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

Reaper is an independent, flow-first programming language. Its 0.1 implementation includes a Python 3.10+ tree-walking interpreter and an additive static compiler front end that emits portable source-mapped IR. It is not a native-code compiler, operating system, package registry, plugin host or autonomous agent.

A bounded Reaper-authored pipeline now connects the existing lexer and statement parser to top-level name/type checks, Typed AST v1, HIR v1, verified basic-block MIR, CFG projection, constant folding and dead-code elimination for a straight-line integer-oriented source subset. The pipeline preserves the current bootstrap code-point spans and does not yet lower branches, loops or functions. The experimental C17 scalar AOT compiler remains separate and still consumes the parsed AST directly; this change does not add a machine-code or object-file backend. See [Compiler pipeline v1](COMPILER_PIPELINE_V1.md), [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) and the [conformance corpus](../conformance/README.md).

## Reaper System Features v1

1. **CLI** — argument parsing, UTF-8 source loading, check-only mode, system catalogues and controlled interpreter invocation.
2. **Lexer** — deterministic tokenization with source locations and explicit lexical errors.
3. **Parser** — recursive-descent statements and Pratt expressions; the AST is the parser/runtime contract.
4. **Runtime** — lexical environments, immutable/mutable bindings, functions, built-ins, flow composition and bounded execution.
5. **Experimental host systems** — reaper.reaper_systems contains nine opt-in reference APIs for relays, epochs, effects, profiling, canonical IR, guarded FFI, snapshots, actors and health supervision. They do not alter .rpr semantics or silently grant host privileges.
6. **Diagnostics** — user-facing errors retain file, line and column where a source token exists.
7. **Examples and conformance tests** — executable language examples and regression coverage for lexical, syntactic and runtime semantics, plus isolated tests for the host-system prototypes.
8. **Packaging** — a standard Python package with a CLI entry point and no third-party runtime dependencies.

## Snapshot integrity audit

The native core exposes a bounded, read-only aggregate snapshot audit through include/reaper/snapshot_audit.h. It validates snapshot manifests and compares sorted logical shard metadata; it does not inspect individual records, connect to services or persist changes. Direct .rpr standard-library bindings remain pending. See [Snapshot integrity audit capability](SNAPSHOT_INTEGRITY_CAPABILITY.md) and [its ADR](ADR_SNAPSHOT_INTEGRITY.md).

## Integrated product layer

Reaper exposes eighteen in-process product services through `reaper.products` and the Studio product registry. The canonical workflow product name is **Doopraul** (replacing the earlier planning name Patakee). Product services share the Python reference host and do not claim C17 parity. See [INTERNAL_PRODUCTS.md](INTERNAL_PRODUCTS.md) for responsibilities, operations and safety boundaries.


The experimental actor API also bounds mailbox length; the snapshot codec bounds serialized byte length. These checks do not imply a global memory quota or hard-real-time scheduling.

## Extension rules

- Preserve source compatibility or document a deliberate language-version break.
- Keep lexer, parser, runtime and CLI responsibilities separate.
- Keep semantics deterministic and testable.
- Add built-ins only with explicit argument validation, bounded work and documented effects.
- Keep I/O effects explicit; never silently grant filesystem, network or process access.
- Keep Python as the implementation host for the current milestone; native compilation and self-hosting are future work.
- Keep optional tooling outside the interpreter's required runtime dependency set.


## Nine-system architecture

The compiler and runtime foundations are composed into nine independently testable host subsystems: typed local routing (`reaper.citadel`), epoch-managed regions (`reaper.resources`), revocable capabilities (`reaper.security`), measured profiling and IR optimization (`reaper.profiling`, `reaper.compiler`), portable semantic IR (`reaper.compiler`), capability-gated C ABI integration (`reaper.interop`), checksummed application-state snapshots (`reaper.checkpoint`), bounded cooperative actors (`reaper.concurrency`) and explicit health supervision (`reaper.vanguard`).

Full contracts, examples, limitations and acceptance gates are maintained in [REAPER_SYSTEMS.md](REAPER_SYSTEMS.md). These APIs do not add implicit network access, background recovery or new .rpr syntax.
