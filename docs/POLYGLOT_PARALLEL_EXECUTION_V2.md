# Polyglot Fabric — Parallel Mixed-Language Execution v2

**Owner:** Reaper language runtime  
**Execution model:** explicit mixed-syntax blocks with isolated worker processes  
**Status:** parallel execution implemented for the registered Reaper multisyntax frontends; external language adapters remain separately qualified.

## What this adds

A single `.polyglot` source file can contain several registered syntax blocks. With `--parallel`, independent blocks execute in separate worker processes rather than one after another. Worker processes avoid the Python GIL for CPU-bound frontends and isolate each block's interpreter state. Results and emitted output are merged in source order so a build log and test report remain reproducible.

Example:

```text
%% python
print("from the Python subset")

%% forth
2 3 + .

%% brainfuck
++++++++[>++++++++<-]>+.
```

Run it with:

```sh
python -m reaper.multisyntax examples/polyglot-fabric/conformance.polyglot --polyglot --parallel --jobs 3 --json
```

Without `--parallel`, existing sequential behavior is preserved.

## Scheduling guarantees

- Every block is parsed and matched to an explicitly registered frontend before execution.
- Parallel blocks run in separate spawned worker processes; language state is isolated between blocks.
- Output and result records are collected in original source order, not completion order.
- `--jobs N` bounds concurrent workers; by default the scheduler uses available CPU count, capped by block count and 32 workers.
- The global step budget is split evenly across blocks (remainder assigned to earlier blocks); the sum of block budgets never exceeds `--steps`.
- Each block receives the same explicit input text. Blocks do not implicitly share variables, memory or mutable state.
- If one worker fails, the operation fails and does not report a successful completed program.
- Parallel result values are copied as bounded JSON-compatible snapshots. Unsupported runtime objects are represented by their type and a `snapshot_available: false` marker.

## Mixed-language interoperability and complete applications

This executor handles blocks whose frontends are registered in Reaper's multisyntax runtime. Current built-in frontends are Reaper, the documented safe Python subset (not CPython), pipeline, Lisp, Forth, Brainfuck and Befunge-93.

Other repository languages (for example C/C++, Rust, Go, Swift, C#, Java/Kotlin, JavaScript/TypeScript, SQL and shell) participate through their actual compiler/runtime adapters. A source-language entry in a portfolio or toolchain catalogue is not proof that its compiler is installed or that its runtime is enabled. Such adapters must declare their exact toolchain version, target triple, ABI, dependencies, capabilities, source maps, memory ownership, cancellation and resource limits, and pass platform conformance before execution is admitted.

Cross-language calls use a versioned C ABI for in-process native boundaries or a versioned IPC/WASM boundary for managed, isolated or remote components. The host owns authorization; unknown and unverified adapters remain denied or inspect-only. No implicit shell interpolation, runtime download, auto-install, or arbitrary plugin loading is performed.

A complete application may therefore be a reproducible bundle of native libraries, managed assemblies and separately launched services with one dependency graph and release manifest. It is not required to become one binary if its languages need different virtual machines or operating-system runtimes.

## Real-time and safety boundary

The process-pool mode is for ordinary application, tooling and build work. It must not run inside hard-real-time audio callbacks, kernel interrupt handlers, device MMIO/DMA paths or other latency-critical contexts. Those areas require bounded native adapters with target-specific timing evidence and no blocking, allocation or process spawning on the critical path.

## Verification

The Reaper multisyntax tests cover the sequential path, parallel workers, deterministic result ordering, block budgets and invalid worker limits. The reusable conformance workflow runs a three-frontend mixed-file smoke test and validates each consuming repository's `POLYGLOT_FABRIC.json` inventory.
