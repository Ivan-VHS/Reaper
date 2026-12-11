# Reaper-only source migration — Reaper

**Repository:** `Ivan-VHS/Reaper`  
**Status:** foundation work identified; self-hosting and removal of bootstrap sources are not complete.  
**Canonical language:** Reaper (`.rpr`).

## Current source baseline

The pinned inventory is [`.migration/reaper-only-source-inventory.v1.json`](../.migration/reaper-only-source-inventory.v1.json).

| Measure | Count |
|---|---:|
| Tracked source/DSL files | 1501 |
| Existing Reaper-profile sources | 755 |
| Legacy-language sources | 746 |

## Required Reaper implementation work

Reaper itself must become self-hosting before it can be the only runtime used by the ecosystem. The first migration fronts are:

1. Implement the lexer, parser, semantic/type/effect model, canonical IR, verifier, bytecode format and VM in Reaper.
2. Move runtime, standard library, module/package resolution, bounded host effects and system/FFI adapters into Reaper.
3. Move CLI, REPL, formatter, package/build/test tooling, Studio GUI, LSP and debugger behavior into Reaper.
4. Port compiler/runtime tests and developer scripts to Reaper. Preserve the Python and C17 implementations as temporary differential references.
5. Add a native machine-code backend for required targets and ABI profiles; native parity must be demonstrated, not inferred from syntax recognition.
6. Bootstrap from a pinned Stage 0 compiler, build Stage 1 from Reaper source, then reproducibly rebuild Stage 2 with Stage 1.
7. Remove Python and C bootstrap sources and their runtime/build dependencies only after clean-host builds and complete parity gates pass.

## Retirement policy

No legacy implementation is deleted in this foundation PR. The shared [Reaper-only source migration standard](docs/REAPER_ONLY_SOURCE_MIGRATION_V1.md) defines the evidence gates and the machine-readable gate lives in [`migration/legacy_retirement_gate.rpr`](../migration/legacy_retirement_gate.rpr).

The current status is **blocked** until self-hosting, compiler/runtime parity, clean-host build and owner approval are proven.
