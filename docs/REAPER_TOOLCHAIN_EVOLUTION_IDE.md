# Toolchain and IDE

| Tool | Current role |
|---|---|
| CLI | run/check/REPL/module graph |
| Studio | Windows edit/check/run/debug |
| VS Code | syntax/editor integration |
| Python | reference runtime |
| CMake/C17 | native build/test track |

An editor integration does not imply compiler, debugger or native runtime parity.


## Systems and hardware direction

The product direction is now a systems-language toolchain: target triples and ABI profiles, typed memory layouts, ownership/effect analysis, QCS-to-language convergence, native object generation, embedded linker reports and device adapters. The current MMIO C API is a checked descriptor/capability layer only; it does not map physical memory or replace a driver. Reaper Studio hardware views (target selector, register map, memory map, IR/assembly inspector, budgets, simulator and debug-probe adapters) remain roadmap items. See [HARDWARE_LANGUAGE.md](HARDWARE_LANGUAGE.md) for acceptance gates and maturity labels.

## Review-gated patch proposals

`tools/reaper_patch.py` writes proposal schema `reaper.patch-proposal/v2`.
Patch bytes and Git blob bytes are kept unchanged end-to-end, so SHA-256
checks preserve CRLF and binary content. Git parses the patch file list;
every parsed path must have exactly one manifest entry with an explicit
base-file presence flag and base-content digest. Invalid patch sections,
incomplete manifests, path traversal and symlink components fail closed.

Debugger and profiler integration must wait for executable generation,
source maps, stable runtime inspection and a target process protocol.

## Bootstrap and self-hosting

scripts/bootstrap_check.py verifies repeatable native compiler version and
lexer-smoke output. This is a reproducibility preflight only. The compiler
cannot yet compile its own implementation; self-hosting is not claimed.

A genuine self-hosting gate requires stage-0 to build stage-1, stage-1 to
build stage-2, deterministic artifact comparison, full semantic/backend tests
and a clean-environment bootstrap.

## Validation

    cmake -S . -B build && cmake --build build --parallel
    ctest --test-dir build --output-on-failure


## Verified pull-request automation

.github/workflows/reaper-verified-pr.yml is a manual, review-gated PR creation
workflow. It accepts only an existing feat/*, fix/* or docs/* candidate branch,
requires the candidate to contain the current main commit, and rejects empty
changes or an already-open PR for that head. It then runs the Python tests,
language-example checks, native C17 build and native test suite before opening
a **draft** pull request. The workflow has read-only contents permission and
pull-request creation permission only; it never pushes code, enables auto-merge
or merges a pull request.
