# Reaper Architectural Restructuring Program v1

**Status:** native C17 source decomposition is partially implemented; semantic/IR/runtime decomposition remains staged.  
**Review basis:** repository tree, Semantic Core and architecture/dependency-flow documentation inspected on 2026-12-02

## Mission

Make the compiler, semantic model, canonical IR, execution engines, native backend, standard library and tooling independently understandable and verifiable. Reaper source semantics—not a particular interpreter or backend—remain the authority.

## Non-negotiable invariants

- `reaper.semantic-core/v1`, the grammar profile and conformance corpus remain normative.
- Preserve source byte offsets, spans, SourceMap provenance, evaluation order, diagnostics, module semantics and serialized formats.
- Keep the Python implementation as a compatibility/reference oracle only where currently required; it is not semantic authority.
- Keep bytecode VM and native C17 compilation as separately gated maturity tracks. Do not claim feature parity by sharing a parser or AST.
- Preserve DABI64, FFI ownership, effect/capability gates and versioned external contracts.
- Syntax evolution requires grammar, formatter, LSP, diagnostics and conformance updates together.

## Observed structural baseline

The repository has separate `language/`, `reaper/`, `stdlib/`, `backend/`, `include/`, `src/`, `conformance/` and extensive `tests/` areas. The native `src/` tree has been partitioned into compiler object groups and independently linkable static leaves. The public `reaper_core` aggregate remains for compatibility. The `backend/foundations.rpr` registry and dependency-first semantic graph provide existing ownership anchors.

## Current source decomposition

See [Native source decomposition v2](SOURCE_DECOMPOSITION_V1.md) for the extracted static libraries, remaining object groups, direct test ownership and boundaries deliberately retained in the aggregate.

## Target component boundaries

| Component | Responsibility | Contract exposed |
|---|---|---|
| Frontend | source loading, lexer, parser, spans and diagnostics | token/AST + SourceMap |
| Semantic core | names, scopes, types, effects, capabilities and module resolution | normative semantic results |
| Canonical IR | typed lowering, HIR/MIR/LIR identity and verification | versioned IR schemas |
| Optimization | semantics-preserving passes with explicit preconditions | verified IR -> verified IR |
| Execution | reference evaluator and bytecode VM | shared semantic conformance, distinct runtime contracts |
| Native backend | target lowering, code generation and runtime/ABI boundary | target-qualified backend contract |
| Standard library | language-visible operations and effect declarations | stable module/export contracts |
| Tooling | CLI, formatter, LSP, Studio and diagnostics | frontend/service protocols |
| Federation | Pytyliki, OPlague and other external adapters | versioned JSON or opt-in native ABI |

Dependency direction: frontend -> semantic core -> canonical IR -> optimizer/backend/execution. Tooling consumes public frontend/compiler interfaces. Backends consume verified IR and cannot redefine language behavior. Standard-library declarations depend on semantic/IR contracts, not concrete backend implementation details.

## Reconstruction sequence

1. Build a source-to-owner map for every `src/` file, public header, `.rpr` module and test; include generated and compatibility code.
2. Record current CMake/Make/Python test baselines and map each test to a semantic or implementation contract.
3. Define stable internal APIs for frontend, semantic analysis, IR verification, execution and target lowering before moving files.
4. Extract one cohesive component at a time, keeping public headers narrow and private implementation details local.
5. Add stage-boundary tests for malformed input, type/effect errors, invalid IR, optimizer equivalence, runtime budgets and backend rejection.
6. Gate every optimizer/backend route with the same applicable conformance cases and explicit unsupported-feature diagnostics.
7. Update module registries, dependency graph, architecture maps and documentation only after the code boundary is real.

## Priority seams

- Lexer/parser/SourceMap ownership versus semantic analysis.
- Typed AST/HIR/MIR verification versus execution/lowering.
- Reference runtime versus bytecode VM versus native C17 route.
- Compiler core versus CLI, formatter, LSP and Studio.
- Standard library/effects versus host FFI and DABI64.
- External adapters versus internal compiler/runtime structures.

## Acceptance gates

- No compiler-stage dependency cycle; stage inputs/outputs are versioned and validated.
- Conformance tests establish semantic parity for every claimed engine/backend feature.
- IR verifier rejects malformed graphs, invalid types, illegal effects and broken control-flow invariants.
- Source spans survive all stages with defined mapping behavior.
- ABI/FFI tests validate version, size, ownership, alignment and error behavior.
- Build/test reports identify exact revision and executed commands.

## Explicitly out of scope

No syntax replacement, mass rename, speculative compiler plugin layer, merging of maturity tracks, or deletion of the reference runtime before an independently verified replacement exists.
