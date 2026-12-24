# Reaper-native migration v2

**Status:** PARTIAL; this increment adds a Reaper-owned compiler authority facade and
positive/negative source conformance. It is not a Python removal or self-hosting
completion claim.

## Decision

Reaper source owns portable language and compiler semantics. The native C17 runtime
is the bootstrap and systems boundary. A host runtime may execute .rpr modules
during migration, but it must not become a second semantic implementation.

The compiler source pipeline is:

    selfhost/lexer_core.rpr
        -> selfhost/program_parser_core.rpr
        -> selfhost/typed_ast_core.rpr
        -> selfhost/ir_core.rpr
        -> selfhost/optimizer_core.rpr
        -> selfhost/compiler.rpr
        -> C17 artifact

selfhost/compiler_authority.rpr is the stable Reaper-authored entry boundary.
It delegates to the existing compiler source and validates the result envelope
before returning an artifact. It does not enlarge the supported native subset.

## Implemented in this increment

- A single Reaper-authored authority record identifies the compiler source modules
  and explicitly reports PARTIAL status.
- The facade validates the result container, artifact schema and non-empty output.
- Stable facade diagnostics RPR-E7001 through RPR-E7006 cover source identity
  and malformed compiler output.
- Positive CFG compilation and negative source-identity / unsupported-native-value
  cases live in selfhost/compiler_authority_tests.rpr.
- The aggregate Reaper self-host test runner imports the new test module.
- The typed compiler workflow runs the focused conformance program.

## Current ownership and migration status

| Surface | Current owner | Status |
|---|---|---|
| Native compiler semantics | Reaper .rpr modules | PARTIAL |
| C17 artifact/runtime boundary | C17 | PARTIAL |
| Stage-0 execution of .rpr modules | Python reference interpreter | TEMPORARY / ACTIVE |
| Public CLI and package entry points | Python package | ACTIVE COMPATIBILITY |
| Reaper Studio host | Python/Tk compatibility host | ACTIVE COMPATIBILITY |
| Full native VM and whole-language parity | Reaper + C17 | MISSING |
| Native-only release/bootstrap | C17 + Reaper | UNVERIFIED |

The native compiler route documented in
docs/SELFHOST_COMPILER_CLI_V1.md covers a bounded scalar/control-flow slice.
A green test for that slice does not qualify strings, collections, general
functions, effects, ownership, async, DABI64 execution, Studio, LSP/DAP, or the
whole language.

## Cutover gates

Python may be removed from a surface only after all of the following are true:

1. The replacement implementation is authored in Reaper or is a bounded native
   adapter with an explicit ABI and capability contract.
2. The same golden .rpr fixtures and JSON diagnostics pass on the compatibility
   and replacement engines.
3. Positive, negative, boundary and recovery cases pass for that surface.
4. The replacement builds and runs in a clean environment where Python is absent.
5. Packaging, install, rollback and developer documentation no longer require
   Python for that surface.
6. A migration receipt identifies the exact retired files and the evidence for
   their removal.

Do not delete the Python interpreter, pyproject.toml, Studio host, CLI modules,
test harnesses or helper scripts in bulk. Keep them as temporary compatibility
infrastructure until their individual gates pass. The repository currently
contains substantial Python code outside the language runtime, including tests
and release tooling; extension counts alone are not a safe retirement plan.

## Verification

The focused workflow command is:

    python -m reaper selfhost/compiler_authority_tests.rpr

This still uses the Python stage-0 host. It verifies that the compiler authority
logic is Reaper source; it does not prove that .rpr executes without Python.

The native-only build remains a separate gate:

    cmake -S . -B build/no-python -DREAPER_BUILD_TESTS=ON \
      -DCMAKE_DISABLE_FIND_PACKAGE_Python3=TRUE
    cmake --build build/no-python --parallel
    ctest --test-dir build/no-python --output-on-failure

A passing native-only C17 build establishes only the native targets covered by
that build. It does not establish full language, CLI, Studio or release parity.
