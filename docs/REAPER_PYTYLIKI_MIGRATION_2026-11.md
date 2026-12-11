# Reaper and Pytyliki migration

> **Policy update (11 December 2026):** this earlier migration specification is superseded on source-language ownership by [Reaper-only source migration v1](REAPER_ONLY_SOURCE_MIGRATION_V1.md). Pytyliki remains a repository/domain and ABI compatibility boundary during transition; it is not a permanent second implementation language. All repository-owned logic, including low-level/system behavior, is targeted for Reaper source. Existing C11 and Python implementations are retained only until verified parity and clean-host gates pass.

**Status:** migration specification; source conversion is not yet complete.

## Target ownership

- Reaper owns its language semantics, lexer/parser, Canonical IR, VM/native execution, modules, CLI/REPL, Studio, LSP/DAP, diagnostics, project tools, Jora workflows and all application-level logic.
- Pytyliki may own bounded low-level primitives that require a separately specified native systems ABI. Reaper must consume these through a typed, versioned and capability-limited interface; no ambient FFI or implicit library loading.
- Reaper remains the primary language. Pytyliki is not a substitute for Reaper's language runtime.

## Existing implementation that must be retired

The current project contract identifies:
- Python lexer, parser, AST interpreter, CLI and reference VM;
- Python-based standard-library services, federation and development tools;
- partial native C17 lexer/parser/IR/lowering, native architecture registry and system ABI;
- Node.js execution delegation in NOO TAH;
- Python test, generation and validation runners.

This inventory is a verified migration starting point, not a claim that every path has been exhaustively enumerated.

## Blocking work

1. Freeze the normative Reaper grammar, evaluation, type, module, error, source-map, IR and ABI contracts.
2. Complete native compiler and runtime parity for the declared language subset, including module loading, quotas, diagnostics and deterministic semantics.
3. Expand `selfhost/lexer.rpr` and `selfhost/parser.rpr` from the current tested subset into a complete bootstrap compiler. Prove the compiler can rebuild itself from source.
4. Move compiler, CLI, REPL, language services, Studio and repository tooling into Reaper modules.
5. Replace Python/Node test and generation logic with Reaper/Pytyliki tests and tools; keep C17 only as a temporary differential oracle until native Reaper parity is green.
6. Remove Python/Node/C17 runtime and test dependencies, then verify a clean build in an environment where those runtimes are unavailable.

## Required gates

- Differential fixtures across reference and native Reaper for values, errors, source spans, module behavior and quotas.
- Golden Canonical IR/Span and ABI conformance tests.
- Reproducible self-host bootstrap (stage 0 → stage 1 → stage 2 with identical normalized compiler output).
- Tests for malformed IR, integer overflow, recursion/collection limits, denied effects, capability boundaries and cancellation.
- CI uses no Python or Node.js test runner after cutover.

## Non-goals

Do not break `.rpr` source compatibility, versioned module manifests, DABI64 or existing public integration contracts silently. Do not move privileged hardware access into the ordinary Reaper runtime. A partial native backend is not full language parity.

The repository is **not migrated** until its project contract, source tree, workflows and release artifacts all show Reaper/Pytyliki-only executable logic and the legacy runtime dependencies are absent.
