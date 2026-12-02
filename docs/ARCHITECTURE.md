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

Reaper is an independent, flow-first programming language. Its 0.1 implementation is a Python 3.10+ tree-walking interpreter with a lexer, parser, runtime, CLI, examples and standard-library tests. It is not a compiler, operating system, package registry, plugin host or autonomous agent.

A bounded Reaper-authored pipeline now connects the existing lexer and statement parser to top-level name/type checks, Typed AST v1, HIR v1, verified basic-block MIR, CFG projection, constant folding and dead-code elimination for a straight-line integer-oriented source subset. The pipeline preserves the current bootstrap code-point spans and does not yet lower branches, loops or functions. The experimental C17 scalar AOT compiler remains separate and still consumes the parsed AST directly; this change does not add a machine-code or object-file backend. See [Compiler pipeline v1](COMPILER_PIPELINE_V1.md), [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) and the [conformance corpus](../conformance/README.md).

## Reaper System Features v1

1. **CLI** — argument parsing, UTF-8 source loading, check-only mode, system catalogues and controlled interpreter invocation.
2. **Lexer** — deterministic tokenization with source locations and explicit lexical errors.
3. **Parser** — recursive-descent statements and Pratt expressions; the AST is the parser/runtime contract.
4. **Runtime** — lexical environments, immutable/mutable bindings, functions, built-ins, flow composition and bounded execution.
5. **Diagnostics** — user-facing errors retain file, line and column where a source token exists.
6. **Examples and conformance tests** — executable language examples and regression coverage for lexical, syntactic and runtime semantics.
7. **Packaging** — a standard Python package with a CLI entry point and no third-party runtime dependencies.
8. **Polyglot workspace** — an optional local-first application/library module for target-language profiles, content coverage estimates, contextual phrase cards, spaced repetition and study-session analytics. It is isolated from ordinary `.rpr` execution and uses an atomic, versioned JSON store.

## Polyglot learning subsystem

The optional Polyglot workspace is accessed through `reaper polyglot` and the `PolyglotWorkspace` Python API. It has its own versioned JSON persistence model; it does not add implicit filesystem or network behavior to Reaper source programs.

Its core loop is understandable input → contextual phrase capture → deterministic spaced repetition → learner-reported speaking practice and feedback. The four daily pillars are audio/visual input, contextual reading, retention, and speaking/feedback. Text difficulty is estimated with a transparent vocabulary-coverage heuristic (word units for spaced writing systems and character/phrase coverage for compact scripts); this is not a comprehension test. Speech recognition, media retrieval/playback, dictionary lookup, and automated pronunciation scoring remain optional future adapters. See [POLYGLOT_IMMERSION.md](POLYGLOT_IMMERSION.md).

## Snapshot integrity audit

The native core exposes a bounded, read-only aggregate snapshot audit through include/reaper/snapshot_audit.h. It validates snapshot manifests and compares sorted logical shard metadata; it does not inspect individual records, connect to services or persist changes. Direct .rpr standard-library bindings remain pending. See [Snapshot integrity audit capability](SNAPSHOT_INTEGRITY_CAPABILITY.md) and [its ADR](ADR_SNAPSHOT_INTEGRITY.md).

The language has no implicit file, network, clock, process, shell or hardware access. Console input/output is explicit through language operations. Host-side runtime primitives are separately imported Python APIs and do not grant source programs new permissions. New language effects require a separately designed capability interface, documented permissions and tests; they are not added as hidden built-ins.

The cyclic-runtime design and its implementation boundaries are specified in [REAPERS_ARCHITECTURE.md](REAPERS_ARCHITECTURE.md). Current Python primitives are deliberately local and bounded; native allocation, language-level effect inference, JIT, FFI, process freezing and distributed orchestration remain future work.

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
