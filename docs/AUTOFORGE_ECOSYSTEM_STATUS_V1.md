# AutoForge Ecosystem Status v1

**Coordinator:** Reaper  
**Registry:** `federation/autoforge-ecosystem.v1.json`  
**Binding schema:** `schemas/vhs.autoforge-repository-binding.v1.schema.json`  
**Adoption standard:** `docs/AUTOFORGE_ECOSYSTEM_HARDENING_V1.md`

## Purpose

This document records the current automation boundary across the eight connected Ivan-VHS repositories. It makes documented ownership and execution safety machine-checkable. It does not claim that every documented feature has been implemented or that an autonomous coding runtime is deployed.

The registry identifier `plaguecore-v1` is retained to match existing repository bindings. It is explicitly classified as an identifier only. No production AutoForge runtime is claimed by that name.

## Current execution state

All eight repository profiles currently use:

- `observe` as the default mode;
- `observe` and `propose` as the enabled modes;
- `apply` blocked until a concrete host adapter is implemented and independently verified;
- source mutation disabled;
- topic branches and pull requests as the only future source-promotion path;
- a human maintainer as merge authority.

This is an honest, enforced baseline—not a claim of autonomous implementation. Existing CI workflows primarily validate repository-specific code, contracts, plans and evidence. A successful roadmap or manifest check does not implement a feature.

## Repository ownership and automation boundaries

| Repository | Primary responsibility | Automation boundary |
|---|---|---|
| Reaper | Language semantics, compiler, runtime, toolchain policy and cross-repository orchestration | Plan, inspect and validate language/toolchain work. Source apply remains blocked pending a real Git/workspace/sandbox host. |
| Pytyliki | Bounded native mechanisms, processor/ISA inspection, memory and compute services, C ABI contracts | Run bounded native builds/tests and host controls with explicit, reversible capabilities; current-thread affinity is available through a lease. Frequency/voltage/MSR/firmware and driver writes remain gated without qualified adapters. |
| OPlague | Device/driver evidence, provenance-preserving parsers, reviewed plans and Windows driver/device lifecycle | Validate package evidence and apply approved Windows INF/device operations through the managed executor with elevation, exact confirmation, journal and recovery reporting. |
| VentuSample | Audio/DSP product ownership, deterministic offline rendering and audio-format processing | Validate DSP, render determinism, WAV/pack formats and offline jobs. Real-time device hosting is not implied. |
| DAK | Operating system, kernel, boot, user-space services, desktop and capability enforcement | Validate pinned source and OS contracts. Host hardware actions use the explicit Windows agent/native adapters; they are not claimed as kernel-owned Duck driver services. |
| Kaskad | Mathematics-first research corpus, exact computational evidence, claims, proofs and reproducible experiments | Validate source/index/evidence consistency. Engineering checks must never change theorem, proof or epistemic status. |
| Ynifed | Decision-context archive, typed federation manifests, temporal graph and durable provenance | Validate bounded manifests, graph invariants, archives and evidence. No arbitrary code, repository writes or network execution from YNI. |
| MEMENTO | Local-first attention workspace, RIFT contracts, lifecycle, persistence, undo and local outbox semantics | Validate local state/persistence contracts and deterministic projections. A local outbox is not proof of remote delivery. |

Repository-specific engineering agreements and the AutoForge adoption standard remain authoritative. This table does not transfer ownership or authorize cross-repository source copying.

## Requirements before enabling apply

Reaper's native transaction API defines the required callback boundary in `docs/REAPER_AUTONOMOUS_EVOLUTION.md`. A concrete host adapter must supply and prove all required capabilities:

1. Cryptographically verified, time-bounded repository grants and per-path write scope.
2. Exact base revision verification and a fresh isolated workspace.
3. Path confinement, symlink/reparse-point escape rejection and atomic replacement.
4. A registry of approved check IDs executed without network access and with enforced CPU, memory, process, file and output limits.
5. Atomic topic-branch publication using create-if-absent/compare-and-swap semantics; no force updates.
6. Durable tamper-evident audit records, conditional rollback and a recovery store.
7. Real Git/workspace integration tests on each supported host, including failure and crash-recovery cases.

The current native fake host tests exercise the transaction state machine; they are not security evidence for a real filesystem, Git implementation or operating-system sandbox.

A source-generation agent/provider is a separate integration boundary. It must have a declared identity, authorization model, isolated execution environment, bounded inputs/outputs, provenance, cancellation and independently verified results. This registry does not claim that such a provider is configured or authorized.

## Promotion rules

- Documentation, generated plans, manifests, catalogues and metadata checks never promote a feature to implemented.
- Feature maturity changes require a real source implementation plus relevant tests and target-specific CI evidence.
- Failed checks remain failed or blocked; automated recovery may only retry an explicitly allow-listed, bounded check under its own policy.
- A proposal may be prepared on a topic branch after the required host capability exists. It is promoted only by a pull request and reviewed under repository protection.
- Human review/merge authority, release approvals, deployment boundaries, hardware write protections and scientific review gates remain in force.
- No automated process may weaken tests, bypass branch protections, force-push, directly update `main`, advance external source pins, publish releases or perform destructive host operations merely because a document describes them.

## Verification

The `autoforge-ecosystem-contract` workflow validates the central registry, the Reaper binding and the seven peer bindings from their default branches. It is read-only and has no source-write or pull-request-write permission. It runs on relevant changes, weekly and by manual dispatch.
