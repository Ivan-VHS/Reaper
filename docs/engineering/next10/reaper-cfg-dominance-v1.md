# NEXT-10 — Reaper CFG dominance and typed execution foundation

**Task:** reaper-cfg-dominance-v1  
**Baseline commit:** 4cfb0a4bae6edd41d9e111eaa19ef5d23d251e5f  
**Branch:** feat/reaper-ecosystem-adoption-2026-12-13  
**Status:** Stage 1 test-first implementation in progress.

## Known / Inferred / Unknown

### Known
- Reaper selfhost/typed_ir.rpr documents a linear v1 def-use rule and explicitly disclaims general CFG dominance/SSA.
- selfhost/vhs_ir_core.rpr verifies VHS-IR v1 but only permits same-block earlier-definition uses.
- reaper/vhs_ir_v2.py has a bounded reference verifier for typed basic blocks, edges, dominator sets, cross-block value use and block argument type checks.
- docs/VHS_IR_V2_UNIFIED_EXECUTION.md already defines VHS-IR v2 as the staged cross-language IR contract; it does not claim all adapters/backends are complete.
- The current C17 Typed IR module src/typed_ir.c validates its own v1 records but does not implement a reusable graph-dominance operation.
- GitHub Actions can execute the repository's Reaper and C17 tests; this session has no local checkout in which to run those commands.

### Inferred
- A reusable, deterministic dominator analysis is the smallest meaningful bridge between Reaper's current linear Typed IR and the v2 verifier's CFG contract.
- A C17 implementation with caller-owned buffers can provide a native counterpart without introducing allocation or runtime dependencies.

### Unknown
- Full function-level Reaper Typed AST lowering into VHS-IR v2 is not yet wired.
- Native Pytyliki verifier parity for the full v2 contract remains a separate qualification gate.
- The final cross-platform execution/runtime profile and complete backend support matrix remain open.

## Ten-stage horizon

| Stage | Outcome and dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Reaper and C17 dominator primitive; starts from existing CFG contracts | Diamond, loop, invalid-edge, unreachable and workspace-capacity tests pass in both implementations | Reaper reference runner may reveal syntax/runtime differences; keep the slice pure and bounded | High | In progress |
| 2 | Reaper-authored VHS-IR v2 graph/value verifier using the dominator primitive | Cross-block use is accepted only when definition dominates; malformed IDs/edges reject with stable diagnostics | Keep initial supported opcodes closed; do not widen backend support | Medium | Predicted |
| 3 | Block-parameter and edge-argument verification | Positive/negative block argument count and type fixtures pass | Avoid reintroducing phi semantics alongside block parameters | Medium | Predicted |
| 4 | Differential verifier corpus against the existing VHS-IR v2 reference | Every supported positive/negative corpus item agrees on accept/reject and diagnostic class | Python remains oracle only during parity migration | Medium | Predicted |
| 5 | Shared Typed IR/HIR/MIR/LIR mapping for the verified CFG subset | Source/type/effect/ownership/provenance preserved across all stages | Legacy IR adapters remain versioned; no in-place schema mutation | Low | Predicted |
| 6 | Optimization pre/post-verification and conservative dataflow | Constant-fold/DCE fixtures preserve results, effects, errors and source maps | Disable unsupported transforms on multi-block graphs | Medium | Predicted |
| 7 | Reaper VM executes only verified CFG modules with explicit budgets/capabilities | Step/time/memory/effect denial fixtures plus execution parity | Current Python-hosted runtime remains transitional | Medium | Predicted |
| 8 | Native backend consumes the same verified representation | C17 and target ABI conformance on supported targets; unsupported cases fail closed | Do not overclaim ELF/object/link support | Low | Predicted |
| 9 | Reaper 0 to Reaper 1 to Reaper 2 deterministic bootstrap | Clean isolated rebuilds, pinned tools/target metadata, stage conformance and reproducible artifacts | Bootstrap requires wider frontend coverage; keep a bounded bootstrap subset | Low | Predicted |
| 10 | Pytyliki first full application client using versioned native ABI | Reaper app runs the actual ABI adapter and passes parity/conformance | Block until the core's required verifier/runtime gate is stable | Medium | Predicted |

## Stage 1 acceptance

- [ ] Reaper .rpr verifier computes deterministic dominator sets for diamond and loop CFGs.
- [ ] C17 API uses caller-owned workspace; no hidden allocation or global mutable state.
- [ ] Unknown successors, duplicate block IDs, unreachable blocks, missing entry and insufficient workspace fail closed.
- [ ] Reaper and C17 fixtures are wired into repository CI.
- [ ] The same graph results are produced in both implementations.
- [ ] Roadmap status is updated only after fresh CI evidence.
