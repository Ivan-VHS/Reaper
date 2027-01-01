# Reaper Low-Layer Parity Ledger

> **Policy:** Working `.c`, `.h`, `.cpp`, `.hpp`, `.rs`, `.s`, `.asm`, `.glsl`, `.sh`, and `CMakeLists.txt` files are **preserved** until paired parity tests (`legacy` vs `.rpr`) pass.

## Active Migration Tracks

| Track | Artifact | Status | Legacy files deleted? |
|---|---|---|---|
| Self-exec runtime | `runtime/reaper_self_exec.rpr`, `src/self_exec.c`, `src/self_exec_cli.c` (`reaper-exec`) | Merged (PR #1496) | No |
| Native backend pipeline | `native/rpr_native_backend.rpr` (`x86_64`, `ELF64`, `dak-dabi64-v1`) | Added (additive) | No |
| Native build manifest | `reaper.build.rpr` (mirrors `CMakeLists.txt`) | Added (additive) | No |
| Paired parity harness | `runtime/parity_harness.rpr` | Added (additive) | No |
| 8-Gate verification | `bootstrap/gates.v1.json`, `scripts/gates/`, `.github/workflows/reaper-8-gates.yml` | Active (`reaper-8-gates`) | No |

## Module Deletion Gate

A legacy source file may only be removed after:
1. A native `.rpr` replacement exists and compiles via `reaper-c`.
2. `runtime/parity_harness.rpr` records `passed: true` (identical exit code and stdout/artifacts).
3. `reaper-8-gates` passes on the PR.
