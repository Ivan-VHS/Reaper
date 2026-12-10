# NEXT-10: Reaper bounded memory kernel and ecosystem adoption

**Task:** `reaper-bounded-memory-kernel-v1`  
**Target:** Reaper language/native runtime  
**Branch:** `feat/bounded-memory-kernel-v1`  
**PR:** [#748](https://github.com/Ivan-VHS/Reaper/pull/748)  
**Updated:** 2026-12-09

## Known / Inferred / Unknown

### Known
- Reaper owns language semantics, compiler/runtime contracts, target lowering and public Reaper APIs.
- Pytyliki already provides a distinct C memory subsystem with typed views, arenas, marks, pools and checked arithmetic.
- Reaper previously had a Python memory ledger but no separate native C bounded-memory library.
- Reaper's AST and token APIs have existing allocation/ownership behavior; replacing them in place would risk ABI and ownership regressions.
- Existing federation contracts already assign Pytyliki as a native mechanism provider, DAK as an OS/runtime boundary, Kaskad as optional mathematical evidence, OPlague as read-only device/package evidence, and VentuSample as the audio/DSP owner.
- Local checkout failed because this environment could not resolve `github.com`. No local native build or CTest result is claimed.

### Inferred
- A Reaper-owned C17 arena/view library is a useful additive foundation and a safe first adoption of Pytyliki's memory lessons.
- AST/VM arena adoption should follow only after allocation call sites and object lifetimes are mapped and benchmarked.

### Unknown
- Whether the new C17 source compiles warning-free on every supported compiler and platform until CI completes.
- Whether allocator-backed views materially improve compiler throughput or peak memory; no benchmark has been run.
- Which AST, token, bytecode, VM and LSP allocations can safely move to arenas without changing observable ownership or lifetime.

## Ten stages

| # | Stage / outcome | Reason and dependency | Evidence / acceptance gate | Risk and contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inventory Reaper and peer repository ownership, source contracts, current open PRs and build workflows. | Prevent duplicate work and accidental domain transfer. | Existing source files, federation map, open PR list and CMake/test registration inspected. | Stale PR/branch state; re-read the target before every follow-up. | High | Verified |
| 2 | Classify peer capabilities using SJD merge dispositions and bounded contexts. | Only reusable, owner-compatible features belong in Reaper. | Pytyliki memory mechanisms identified as inspiration; DAK, Kaskad, OPlague, VentuSample, Ynifed and MEMENTO boundaries retained. | Whole-repo copying would create coupling; use versioned ports/adapters instead. | High | Verified |
| 3 | Specify additive Reaper memory ABI v1 and explicit ownership/lifecycle rules. | Contracts must precede runtime adoption. | `include/reaper/memory.h` and `docs/MEMORY_ARENA_V1.md` define statuses, arena marks, views, allocation and release rules. | Public struct misuse; fields are private-by-contract and object move/copy/reinit is prohibited while live. | High | Implemented; CI pending |
| 4 | Implement checked arena and typed-view operations. | Provides bounded allocation and safe byte views for compiler/runtime consumers. | `src/memory.c` includes overflow/range checks, alignment, matched allocators, epochs, secure wipe and overlap-safe copies. | Platform-specific edge cases; resolve with strict CI and sanitizers before adoption. | Medium | Implemented; CI pending |
| 5 | Integrate native library, installation, docs and regression test target. | The capability must be discoverable and buildable, not isolated source. | CMake adds the leaf library to `reaper_core`, install targets, and `native-memory-kernel-v1` CTest. | Existing target graph may expose build issues; fix only from CI evidence. | High | Implemented; CI pending |
| 6 | Establish clean Debug and Release C17 build plus full CTest on the exact PR head. | Source review alone does not prove compilation or execution. | `Reaper Native C` and `Native C17 compiler evidence` workflows complete successfully on current PR HEAD. | Local DNS blocks checkout; use repository CI; failed checks remain failed until fixed and rerun. | High | Blocked / awaiting CI |
| 7 | Add toolchain-specific hardening where the CI matrix identifies a real gap. | Confirm ABI, warnings, lifetime and secure-wipe behavior on supported hosts. | GCC/Clang/MSVC compile and runtime checks, plus sanitizers where available; no speculative portability claims. | Sanitizer or host coverage may be unavailable; document the exact unverified target. | Medium | Predicted |
| 8 | Map AST/parser/IR/bytecode/VM allocation sites and design an additive arena adapter. | The semantic core roadmap identifies memory ownership and VM execution as incomplete. | An opt-in `reaper_parse_expression_in_arena` path now builds arena-owned ASTs, keeps the legacy heap path, compares node/span parity and rewinds on parse/capacity failure. Remaining consumers still need a lifetime map and measured baseline. | Existing callers may rely on individual frees; retain the old allocator path and use opt-in adapters. | Medium | In progress |
| 9 | Define cross-repo conformance for the Reaper-owned memory ABI and Pytyliki native provider. | Reuse peer capabilities without source duplication or version drift. | Versioned fixtures check sizes, alignments, statuses, overflow, ownership and explicit unsupported states. | Do not require identical layouts unless the contract explicitly says so; use adapters for different ABI versions. | Medium | Predicted |
| 10 | Verify an end-to-end compiler/runtime allocation improvement and update pins/docs only after evidence. | The request is ecosystem-level; benefit must be demonstrated in real compiler workloads. | Reproducible before/after benchmark, parity/conformance suite, memory budgets, CI evidence and reviewed compatibility notes. | No measurable win or semantic regression: keep the new kernel additive and do not migrate that consumer. | Medium | Predicted |

## Current execution evidence

- PR #748 is open against `main`; it is not merged.
- The branch is ahead of `main` and contains only the five intended memory-kernel paths.
- CI runs have been observed queued/pending; no successful build or CTest result has yet been observed for the current head.
- The native parser now has an opt-in arena consumer; all existing heap-parser callers retain their original API and free semantics.
- No compiler-wide allocator migration, native loader, privileged DAK operation, or cross-project release is claimed.
