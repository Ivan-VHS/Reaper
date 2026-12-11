# Verified Realization Kernel v1

**Status:** implemented C17 native runtime slice; repository-wide adoption remains partial until each owning subsystem has real callbacks and CI evidence.

## Purpose

The realization ledger separates five materially different states:

| State | Meaning |
|---|---|
| `declared` | A name/version exists, but no executable implementation is bound |
| `implemented` | Complete capture, execute, post-verify and restore callbacks are bound |
| `verified` | The actual operation ran and its post-verifier returned a canonical SHA-256 evidence digest |
| `released` | Every entry passed local verification and the global verifier accepted the complete ledger |
| `blocked` | Recovery failed; the entry cannot run or be released |

A roadmap item, declaration, generated file, mock, parser, or callback pointer alone never becomes a released feature.

## Execution contract

Each entry follows:

`capture -> execute -> post-verify -> verified`

If execution or post-verification fails, the complete captured state is restored. A failed restore moves the entry to `blocked`. Snapshot storage is caller-owned and bounded; the runtime does not allocate, access the filesystem, launch processes, use the network, or infer implementation code from prose.

The callback contract is deliberately domain-specific. The callback must perform the actual operation for the feature being registered. The kernel only controls lifecycle, failure atomicity, evidence shape and release gating; it does not invent the semantics of an arbitrary function.

## Release contract

`reaper_realization_seal` refuses an empty ledger or any entry not in `verified`. It computes a SHA-256 digest over the canonical sealed ledger identity (ABI, generation, entry count, IDs, versions, release states, attempt counts and per-entry evidence digests), calls the global verifier, and only then publishes all entries as `released`. Failed global verification leaves the ledger unsealed and entries unchanged.

The seal is idempotent. Once sealed, no declaration, binding or execution can change the released ledger.

## Limits and evidence boundary

- Capacity is fixed at 128 entries; IDs are bounded to 95 ASCII characters.
- Every callback is required; no implicit success callback exists.
- The operation verifier must return a 64-character hexadecimal SHA-256 digest of the canonical feature evidence.
- A local verifier establishes only its declared feature postconditions. The global verifier is responsible for the repository's complete acceptance checks.
- Passing this module's tests proves the lifecycle and rollback mechanism, not that every repository roadmap item has been implemented.
- Hardware, filesystem, compiler, DSP, network and product features still require their own domain-owned implementation and target-qualified tests.

## Build and test

The module is part of the Reaper C17 static core and the native CTest suite:

`cmake -S . -B build -DREAPER_BUILD_TESTS=ON`
`cmake --build build --parallel 2`
`ctest --test-dir build --output-on-failure`

The regression suite covers declared-only entries, missing callbacks, successful execution, local and global verification, deterministic sealed state, execution failure, post-verification failure, malformed evidence, snapshot bounds, rollback failure and immutable sealing.

## Reaper evolution-policy integration

`reaper_realization_evolution_gate_verify` is the supplied global-verifier adapter for the existing `reaper_evolution_evaluate` policy. It rejects empty or malformed evidence digests, unverified ledger entries, and any evidence set that has not met the configured policy. When no custom policy is supplied, initialization uses Reaper's conservative defaults: at least one positive test, one negative test, 1,000 fuzz cases and 100 differential cases. The existing policy also requires specification, implementation, compatibility, security review, rollback, and maintainer approval; performance claims require passing before/after evidence.

The regression test proves that otherwise verified work remains unreleased until maintainer approval is present, and only then reaches `released`. This is release gating, not automatic source-code synthesis or automatic merging.
