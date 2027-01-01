# Reaper DAK Hyper-Kinetic Target — Tenfold Uplift Contract

**Status:** target contract and engineering programme; not a claim that the kernel or compiler is already hardware-qualified.  
**Target:** `x86_64-unknown-dak` · `DABI64` · freestanding · little-endian · 64-bit.  
**Canonical source language:** Reaper (`.rpr`) for every owner-authored kernel, service, compositor, desktop, app, test and build module.

## Goal

Make Reaper the sole authoring language for DAK OS. The compiler must produce the freestanding kernel image, user-space service images and application packages directly from Reaper source. Machine-specific instructions are emitted by the Reaper backend from typed target intrinsics; handwritten C, C++, Rust, Python and Assembly are not part of the final product source set.

Python is permitted only as a temporary stage-0 bootstrap host while a Reaper stage-1 compiler rebuilds itself. That dependency closes only after deterministic stage-2 rebuilds and differential conformance pass. Build scripts and test logic must migrate to Reaper; YAML may remain as declarative CI wiring.

## Ten compiler uplift pillars

| # | Reaper subsystem | Required engineering result | Acceptance evidence |
|---:|---|---|---|
| 1 | Frontend and source model | Incremental lexer/parser, canonical AST, byte-accurate spans, robust recovery and stable diagnostics. | Golden corpus, malformed-source corpus, span round trips. |
| 2 | Semantic authority | Complete name/module resolution, fixed-width types, generics, effects and capability checking. | Positive/negative type/effect fixtures; no implicit privilege. |
| 3 | Ownership and memory | Ownership/borrow analysis for surfaces, buffers, handles, mappings and shared-memory leases. | Stale-generation, alias, use-after-close and escape tests. |
| 4 | Verified IR | Typed HIR/MIR, SSA values, explicit CFG, dominance, verifier and source provenance. | IR verifier rejects malformed dominance, types, effects and terminators. |
| 5 | Optimization | Constant propagation, DCE, value numbering, alias/effect analysis, escape analysis and bounded loop optimization. | Differential semantics and per-pass correctness tests; no transformation crosses effects unsafely. |
| 6 | Deterministic execution | Reaper VM with fuel, stack, heap, allocation and output quotas; deterministic traps and runtime errors. | Fuel exhaustion, heap exhaustion, recursion bounds and deterministic replay. |
| 7 | Native target backend | Direct machine-code lowering for DABI64 x86_64 first, then AArch64 and RV64; typed interrupt, atomic, page-table, MMIO, scheduler and presentation intrinsics. | Instruction-level fixtures, ABI probes and disassembly-independent byte conformance. |
| 8 | Object and image toolchain | ELF64 sections, symbols, relocations, segment permissions, linker, kernel entry and reproducible image writer. | Relocation fixtures, malformed ELF rejection, link map and byte-for-byte builds. |
| 9 | Freestanding system library | Reaper-native runtime, allocator interfaces, atomics, interrupt-safe primitives, IPC, timers, device and graphics APIs. No libc or host runtime in the final image. | Link closure report with zero foreign runtime symbols. |
| 10 | Self-hosting and delivery | Stage-1 Reaper compiler builds stage-2; Reaper CLI/package/test/build tools; reproducible signed release pipeline. | Stage-2 compiler hash match, clean-room build, QEMU boot suite and signed hardware evidence. |

“Tenfold” is treated as a ten-pillar capability and verification uplift, not as a measured 10× speed claim. Performance improvements are claimed only after a stable benchmark baseline exists. The benchmark corpus must report compile throughput, incremental rebuild latency, peak memory, object size, boot-to-shell time and frame p95/p99.

## DAK target contract

`targets/dak/hyper_kinetic_target_v1.rpr` defines the DABI64 freestanding target, compiler feature gates and privileged compiler-lowered intrinsics. An intrinsic is not a host callback: it must lower into the target instruction sequence or a verified in-kernel mechanism with a declared effect and capability requirement.

The target contract currently enumerates ten intrinsic families: IRQ mask/restore, atomic compare-exchange, page map, TLB invalidation, context switch, syscall entry, MMIO read/write and frame presentation. The DABI64 constant-result emitter is the first native implementation slice. The remaining privileged intrinsic families are still descriptors, not implemented native effects.

## End-state source policy

- Runtime/application source: Reaper only.
- Kernel, boot, driver, compositor, Mora and session services: Reaper only.
- Build tools, tests, package tools, fuzz harnesses and system utilities: Reaper only.
- Generated ELF, machine code, manifests and signed images: compiler outputs, not separately authored source.
- Assembly, C, C++, Rust and Python source: migration inputs only; never linked as final authored runtime modules.
- Declarative CI workflow files may remain YAML; executable checks called by them must be Reaper.

## Promotion gates

A module moves from `policy-contract` to `native-lowered` only when its Reaper source compiles to a verified native artifact and the artifact is exercised in the target. A subsystem moves to `hardware-qualified` only after QEMU and physical-hardware evidence exists. A DAK release is blocked until source-language closure, self-hosted compiler evidence, native artifact evidence, boot tests and hardware evidence all pass.

## Current limitation

The repository already contains a Reaper-authored compiler pipeline, bytecode VM, x86-64 code-generation slices and ELF writers. This branch adds a first DABI64 native code-generation slice: a 32-byte x86-64 function body that writes an i64 DuckCallResult through R11, places DUCK_STATUS_OK in EAX and returns. The encoder is exercised by positive/negative Reaper tests on the reference engine and VM. It is deliberately limited to a constant i64 return; it is not full IR-to-DABI64 lowering, general call/argument lowering, relocation/link support or a kernel image. The end-to-end compiler and native backend remain bounded/experimental; the existing DAK kernel and desktop still contain C/Assembly/C++ integration. This contract starts the migration and does not claim those files have already been replaced.
