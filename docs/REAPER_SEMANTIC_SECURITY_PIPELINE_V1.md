# Reaper Semantic Security Pipeline v1

**Status:** bounded compiler/host contract; incremental adoption
**Owner:** Reaper Language Engineering
**Native boundary:** C17 semantic admission gate
**Compatibility:** no `.rpr` grammar change; existing effect annotations, public capability tokens and TypeChecker result format are preserved.

## 1. One pipeline, four cooperating mechanisms

The first integrated slice connects the four 2026 trend entries through one ordered pipeline:

`source → TypeChecker / ownership → constraint unifier → effect-row inclusion → proof IR → host capability verification → C17 admission gate`

- **type-solve:** `TypeConstraintSolver` unifies explicit `TypeRef` equations. Variables must be declared, constructors/references are invariant in this v1 solver, and the occurs check rejects recursive bindings such as `T = List<T>`. Existing source-level numeric widening remains the TypeChecker's responsibility.
- **effect-row:** `EffectRowSolver` checks required-row inclusion. A declared open tail absorbs missing known labels; unrelated unresolved tails are rejected rather than guessed. Source effect names come from `reaper.typecheck`, not the separate host task-local effect-binding vocabulary.
- **proof-ir:** `ProofIR` records stable source-type, ownership, effect-row, type-unification and capability outcomes. Its SHA-256 digest detects record mutation; it is an evidence envelope, not a theorem prover or security grant.
- **cap-affine:** `AffineCapabilityLedger` wraps the existing HMAC `CapabilityAuthority`. It verifies principal, resource, action, expiry and revocation, keeps the authority lock over the protected operation, and consumes affine tokens after successful authorization. Reusable tokens remain explicitly opt-in.

## 2. Native admission contract

`include/reaper/semantic_gate.h` and `src/semantic_gate.c` provide a bounded C17 gate.

Each gate instance receives declared and host-granted source-effect masks, host-granted capability-action masks, the subset of capability bits whose tokens are affine, and proof-kind bits verified by the trusted Reaper analysis/host adapter.

Each call request names its required effects, capabilities, proof kinds and affine token uses. Admission order is deterministic: validate masks → ensure effects were declared → ensure effects were granted → ensure capabilities were granted → ensure required proof kinds are verified → reject reused affine bits → commit affine consumption.

The C gate does **not** verify HMAC signatures, mint capabilities, interpret source code or independently prove compiler facts. The trusted host must first verify original `CapabilityToken` objects and build the mask configuration from a valid `ProofIR`. The gate is a final consistency check, not an OS sandbox. A gate instance belongs to one execution context and must be externally serialized.

## 3. Stable masks

Source effects follow the 12-name vocabulary in `reaper/typecheck.py`: bridge, clock, console, ffi, filesystem, hardware, memory, network, process, random, security and ui.

Native capability actions use a smaller explicit vocabulary: bridge-invoke, clock-read, console-input/output, ffi-invoke, filesystem-read/write, hardware-access, memory-allocate/unsafe, network-connect, process-spawn, random-read, security-authorize and ui-update. The generic HMAC authority continues to support other action names; only these named actions can be represented in the C mask bridge.

Proof bits represent four gates: type, effect-row, ownership and capability. A missing proof bit denies a call only when the call explicitly requires that proof kind.

## 4. Verification

Python regressions are in `tests/test_semantic_security.py`; native contract coverage is in `tests/test_semantic_gate.c`. CMake exposes `reaper_semantic_gate`, links it into `reaper_core`, and registers `native-reaper-semantic-security-gate`.

Focused commands:

```sh
python -m unittest tests.test_semantic_security -v
cc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -I include src/semantic_gate.c tests/test_semantic_gate.c -o test_semantic_gate
./test_semantic_gate
```

## 5. Explicit limits

This increment does not add open-row syntax to `.rpr`, source-level capability declarations, a general theorem prover, a borrow-checker replacement, or in-process FFI token verification in every backend. Existing static type/effect/ownership passes remain authoritative for source analysis. Promotion beyond this v1 contract requires parser/typed-IR source maps, differential backend checks and host-side capability adapter evidence.
