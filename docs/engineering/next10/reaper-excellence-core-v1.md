# NEXT-10 — Reaper Excellence Core v1

**Scope:** language-engineering work in `Ivan-VHS/Reaper`  
**Task branch:** `feat/reaper-excellence-core-v1`  
**Primary implementation:** C17 optimizer fast path; Reaper language charter  
**Status:** implementation drafted; native verification pending

## Known / Inferred / Unknown

**Known**
- The Reaper IR verifier requires a topologically ordered module and checks that arithmetic operands refer to earlier nodes.
- The current optimizer pass set performs checked constant folding over that IR.
- The public optimizer API already has a bounded pass-budget parameter and reports iterations, folded nodes and convergence.

**Inferred**
- With the current single forward constant-folding pass, rewriting each node in order exposes folded constants to all later consumers. One traversal reaches closure for this pass set.
- A private work buffer is sufficient to preserve input/output atomicity while reducing the previous two-buffer, repeated-copy pipeline to one buffer and one pass.

**Unknown**
- The actual wall-clock gain on supported targets; no benchmark is claimed until measured.
- Whether later optimizer passes will preserve the same one-pass closure property. A future pass that can expose work to earlier nodes must use an explicit pass scheduler again.
- Full Linux/Windows CI results for this branch.

## Rolling horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Replace the two-buffer fixed-point loop with a one-pass verified transform using one private workspace. | Preserve API, checked arithmetic, topological order and publish-on-success behavior; add C17 regression tests. | Aliased input/output can be corrupted on failure; retain private workspace and test byte-for-byte input preservation. | High | In progress |
| 2 | Run the focused native optimizer target and full native CMake suite on Linux and Windows. | `reaper-optimizer-tests`, `ctest`, CI workflows all pass on the PR commit. | Local network checkout is unavailable in this environment; use repository CI and report checks not run locally. | High | Ready |
| 3 | Add a reproducible compiler benchmark set. | Record cold/warm compile, incremental compile, runtime, peak memory, binary size and variance with machine/toolchain metadata. | Avoid claiming speed from microbenchmarks alone; keep representative programs and equivalent semantics. | Medium | Predicted |
| 4 | Introduce a typed pass descriptor for optimizer stages. | Each pass declares input/output invariants, verifier, failure type, determinism and resource bounds. | Do not create a generic framework before a second real pass needs it. | Medium | Predicted |
| 5 | Expand safe optimization coverage. | Add unary and unsigned folds only when arithmetic semantics, overflow behavior and runtime parity are specified and tested. | Preserve existing overflow and backend semantics; defer unsupported opcodes. | Medium | Predicted |
| 6 | Publish the canonical L0-L3 desugaring and source-map rules. | Every L2 construct has a normative lowering, stable diagnostics and round-trip source mapping. | Avoid grammar growth without real user value. | High | Predicted |
| 7 | Implement the local developer-assistance learning store. | Explicit opt-in, per-project isolation, inspect/export/reset/pause, no source upload, provenance and deterministic replay. | Privacy risk; default off and store only the minimum accepted preference signals. | Medium | Predicted |
| 8 | Add profile-guided optimization selection. | Benchmarks show a measurable benefit; learned state changes strategy only and all output passes semantic verification. | Reject noisy or stale profiles; keep an unprofiled deterministic baseline. | Medium | Predicted |
| 9 | Integrate explainable learning into Reaper Studio. | Suggestions show rationale, confidence and preview diff; acceptance is explicit and undoable. | No silent source edits or background telemetry. | Medium | Predicted |
| 10 | Enforce the scorecard in CI and release documentation. | Performance budgets, cross-backend conformance, semantic tests and privacy checks gate strong claims. | Avoid brittle hardware-specific absolute thresholds; use named target profiles and controlled runners. | Medium | Predicted |

## Verification record

- `cmake -S . -B build -DREAPER_BUILD_TESTS=ON` — **NOT RUN** here.
- `cmake --build build --target reaper-optimizer-tests` — **NOT RUN** here.
- `ctest --test-dir build -R native-optimizer --output-on-failure` — **NOT RUN** here.
- `make verify-all` — **NOT RUN** here.

No performance benchmark has been run. The implementation is not described as faster in measured wall-clock terms until the benchmark stage records evidence.
