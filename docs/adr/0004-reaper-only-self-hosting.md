# ADR-0004: Reaper-only self-hosting; Python excluded

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** Reaper compiler, runtime, VM, standard library, CLI, IDE, language services, testing, build and release
- **Supersedes:** Python compatibility/reference/oracle roles described by earlier migration and productization documents.

## Context

The repository has a growing Reaper-authored bootstrap tree, including lexer, parser, typed AST/IR, verifier and compiler-pipeline slices. The repository still contains 413 tracked Python source files at the decision baseline, including the current implementation and most of the test harness. Existing CI and developer workflows still invoke that implementation. The Reaper-authored source tree is not yet a complete independently bootstrapped compiler/VM/toolchain.

The previous arrangement described Python as a temporary reference runtime and compatibility oracle. That is no longer the accepted target or migration strategy.

## Decision

Reaper is the sole implementation language for Reaper's compiler, semantics, verified IR, VM, standard library, toolchain, tests, language services and Studio logic. Python is forbidden as runtime, reference implementation, differential oracle, test runner, IDE host, build dependency and release dependency.

The Reaper-authored source tree under selfhost/*.rpr is the compiler/toolchain implementation direction. A signed Reaper Stage 0 artifact bootstraps Stage 1; Stage 1 rebuilds itself as Stage 2. Clean, deterministic Stage 2 evidence is required before Stage 0 replacement and full retirement.

Pytyliki owns only explicitly contracted native platform mechanisms behind DABI64. It does not own Reaper grammar, semantics or compiler stages. C17/C23 may be used inside Pytyliki where appropriate, but are not an alternative implementation language for Reaper or a production generated-C17 AOT route.

Existing Python files are frozen migration residue. They must not receive new Reaper features and must be replaced or retired with evidence. This ADR does not claim those files have already been removed; the migration remains blocked until the Reaper-native bootstrap and replacement gates pass.

## Consequences

- New Reaper implementation and canonical tests are authored in .rpr.
- No new Python source, package metadata, Python workflow steps or Python test infrastructure may be added.
- Reaper-native CI policy must reject growth of Python implementation dependencies.
- The project must provide a signed Stage 0, Reaper-authored conformance runner, CLI, LSP/DAP and Studio before deleting the corresponding old capabilities.
- Existing documentation describing Python as an oracle or supported runtime is superseded by docs/REAPER_ONLY_SELF_HOSTING_V1_RU.md.
- A failed bootstrap blocks the release. Rollback uses the last signed Reaper artifact; it must never reintroduce Python.

## Verification

The acceptance matrix is defined by docs/REAPER_ONLY_SELF_HOSTING_V1_RU.md and language/selfhood.v2.json. A repository is fully migrated only when a clean runner without Python completes Stage 0 -> Stage 1 -> Stage 2, all Reaper-native conformance and product checks pass, and the executable repository tree contains no Python implementation or packaging dependency.
