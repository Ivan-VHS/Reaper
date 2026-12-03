# Reaper Typed Backend Integrity v2 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Enforce one coherent set of atomic, structural, semantic and compatibility invariants across Reaper Typed IR, HIR, MIR and target LIR.

**Architecture:** Strengthen the existing Reaper-native Typed IR verifier as the owner of node identity, def-use ordering, operand shape, types and effect sets. Make each lowering transition preserve the same node contract, then introduce LIR v2 because LIR v1 currently discards effects. Keep the current bounded linear lowering scope and reject unsupported work explicitly.

**Tech Stack:** Reaper `.rpr` self-hosted compiler modules, Reaper conformance programs, GitHub Actions.

**Spec:** `docs/TYPED_COMPILER_PIPELINE_V1.md` and `docs/REAPER_SEMANTIC_CORE_V1.md`.

## Global Constraints

- Reaper source owns semantic policy and compiler-stage contracts; do not add another implementation language for compiler logic.
- Preserve Typed IR v1 and existing public stage behavior unless a versioned contract change is necessary.
- LIR v2 must preserve effects, type identity, spans, payload and exact SourceMap provenance.
- Do not claim CFG/SSA completeness, native object emission, full backend parity or DAK ABI readiness.
- Keep the DAK profile-only target blocked before ABI-dependent LIR.
- Each stage fails closed on malformed, unsupported or inconsistent input.

## Review Focus

- Forward references and unknown operands must not pass a linear verifier.
- An operation with an invalid operand count or type relation must not lower.
- Effect sets must be known, duplicate-free and transitively preserved.
- A store/terminator must not be consumed as a value.
- LIR register assignments and SourceMap entries must agree exactly with MIR.

---

### Task 1: Atomic Typed IR validation

**Files:**
- Modify: `selfhost/typed_ir.rpr`
- Test: `selfhost/typed_ir_tests.rpr`

**Interfaces:**
- Consumes: `typed_ir_validate(module)`
- Produces: deterministic `RPR-TIR-0017`–`RPR-TIR-0024` diagnostics for unsupported operations, invalid/duplicate effects, invalid arity, forward use, type mismatch, void-value use and omitted inherited effects.

- [ ] Add negative fixtures for each invariant and verify they fail before implementation.
- [ ] Add the smallest Reaper-native verifier rules that make those fixtures pass.
- [ ] Run `python -m reaper selfhost/typed_ir_tests.rpr`.

### Task 2: Stage-preserving HIR/MIR/LIR lowering

**Files:**
- Modify: `selfhost/typed_lowering.rpr`
- Test: `selfhost/typed_lowering_tests.rpr`

**Interfaces:**
- Consumes: `typed_ir_validate`, `hir_validate`, `mir_validate`, target platform contracts.
- Produces: `lir_validate(module)` for `LIR_MODULE_V2` and `lowering_contract_validate(typed, hir, mir, lir, platform)`.

- [ ] Add regressions for mismatched HIR, MIR and LIR metadata and for effect loss.
- [ ] Add LIR v2 with explicit effect preservation and deterministic register mapping.
- [ ] Run `python -m reaper selfhost/typed_lowering_tests.rpr`.

### Task 3: Normative engineering contract and acceptance

**Files:**
- Modify: `docs/TYPED_COMPILER_PIPELINE_V1.md`
- Modify: `.github/workflows/typed-compiler-pipeline.yml` only if test-path coverage requires it.

**Interfaces:**
- Consumes: the verified stage invariants and the existing CI conformance entry points.
- Produces: one canonical six-invariant model mapping the overlapping Ivan-VHS/Vyunенко principles to executable backend gates.

- [ ] Document the single invariant model, versioning rule, fail-closed behavior and current limits.
- [ ] Verify both focused Reaper fixtures and inspect the final branch diff.
- [ ] Create one cohesive pull request; do not merge without successful required checks.

