# Reaper adoption matrix v1 — nine repositories

**Authority:** Ivan-VHS/Reaper  
**Matrix ID:** vhs.reaper.nine_repository_adoption.v1  
**Version:** 1.0.0  
**Coverage:** Reaper, Pytyliki, OPlague, VentuSample, DAK, Kaskad, Ynifed, MEMENTO and SAM.

## Intent

This is the common implementation and evidence matrix for Reaper across the nine connected repositories. Reaper owns shared language semantics and policy. Each repository keeps its own product, data, native implementation and domain ownership.

A Reaper source file is an executable policy surface only to the extent that the pinned reference runtime supports the constructs it uses. Presence of a source file, schema, feature catalogue or workflow is not evidence of production readiness.

## Repository ownership matrix

| Repository | Primary stream | Reaper responsibility | Explicit boundary |
|---|---|---|---|
| Reaper | Language Engineering | Grammar, compiler policy, Typed IR, verifier, reference runtime, stdlib, bootstrap and tooling | Native C17 and self-hosting remain partial until parity evidence exists. |
| Pytyliki | Hardware & Native Engineering | High-level policy and versioned native ABI contracts | Pytyliki owns bounded processor, memory, compute, device and host mechanisms. |
| OPlague | Domain & Integration Engineering | Read-only inspection policy, evidence classification and diagnostics | No driver load, device mutation, package installation or privileged action. |
| VentuSample | Domain & Integration Engineering | Offline audio policies, presets, sample-pack composition and render orchestration | Existing C++20 DSP remains domain-owned until verified replacement; Reaper is not on the real-time path. |
| DAK | Hardware & Native Engineering | OS policy, service contracts and user-space orchestration | DAK owns OS-specific source; Pytyliki owns bounded hardware mechanisms; preserve freestanding C constraints. |
| Kaskad | Domain & Integration Engineering | Mathematical record validation, source indexing and reproducible research reports | Preserve all research claims, proofs, citations and epistemic statuses; computation is not proof. |
| Ynifed | Domain & Integration Engineering | Federation policy, typed contracts, lifecycle and provenance | YNI remains declarative; no arbitrary execution, GitHub writes or credential access. |
| MEMENTO | Domain & Integration Engineering | RIFT contracts, pure projections, local persistence and undo policy | No hidden clock reads, background polling or implicit remote transport. |
| SAM | Domain & Integration Engineering | Canonical PR eligibility and safe auto-merge policy | Only the explicit GitHub adapter performs network effects; no bypass, force-push or immediate merge. |

Detailed role statements, baseline notes and project-specific phase gates are stored in the machine-readable matrix.

## Shared adoption phases

1. **P0 — Inventory.** Identify current source, callers, tests, formats, ABI and domain-owned implementation. Preserve pre-existing behavior.
2. **P1 — Ownership and contract.** Add a Reaper contract with explicit inputs, outputs, effects, bounds, source provenance and failure behavior.
3. **P2 — Executable source and regression tests.** Run the contract through the pinned Reaper reference runtime; add positive and failure fixtures.
4. **P3 — Differential and boundary parity.** Compare against the repository's current implementation. Test malformed input, overflow, resource limits, cancellation, recovery and privacy as applicable.
5. **P4 — Reviewed promotion.** Promote only the exact component whose checks pass and whose owner approves. Keep unqualified components in compatibility/bootstrap state.

## Promotion gate

Promotion is fail-closed. All of the following are required:

- Reaper parse and conservative static type check pass.
- The local Reaper contract runs on the pinned Reaper reference runtime.
- Positive, negative, malformed-input and boundary tests pass.
- Existing domain implementation remains in place until differential parity is demonstrated.
- Cross-repository source dependencies are pinned to immutable commit SHAs.
- A human review approves the promotion. CI does not self-approve or merge.

## Repository-local installation

Every repository receives:

- federation/reaper-adoption.v1.rpr — executable local ownership and boundary contract.
- .github/workflows/reaper-adoption.yml — parse, static-check and reference-runtime execution for the local contract plus this central matrix.

The eight peer repositories pin the Reaper toolchain checkout to the immutable commit that introduced this matrix. The Reaper repository validates its central matrix and its own local profile directly.

## Security and migration invariants

- Reaper policy evaluation is deterministic and bounded. No implicit shell, network, clock, device, driver, filesystem mutation or GitHub side effect is granted by a contract.
- Effects require an explicit host boundary and a separately reviewed capability contract.
- Native ABI use requires an explicit version, exact library path and bounded arguments.
- Unknown or unqualified adapters are inspect-only; failure or ambiguity blocks promotion.
- Keep single-owner-per-module boundaries. Do not move domain source merely to make repository layouts uniform.
- Preserve public APIs, ABI, serialized formats, source maps, numeric behavior, licenses, attribution and provenance.
- Never delete bootstrap code until replacement parity, negative tests and target-runtime evidence are available.

## Current status

This change adds the common matrix and local executable profile contracts. It does not claim that all nine projects have reached P4 or that every Reaper feature is production-ready. CI results and reviewed parity evidence determine maturity per repository and per component.
