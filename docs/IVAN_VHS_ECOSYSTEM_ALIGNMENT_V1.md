# Ivan-VHS Ecosystem Alignment — Coordination Charter v1

This charter coordinates the eight repositories currently returned by the linked Ivan-VHS GitHub account. The inventory is a repository-access snapshot, not a claim that every source file, integration or capability has been audited.

## Repository inventory (observed on 2026-12-09)

| Repository | Product boundary / source evidence | Coordination responsibility |
|---|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Flow-first language, reference runtime, compiler/tooling and Studio; owns application/domain policy and language contracts | Canonical cross-project policy, versioned integration contracts, producer/consumer compatibility |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Processor, memory, device and bounded native mechanisms; current project contract still records C11/bootstrap and Reaper components | Native mechanisms, hardware/OS-facing services, measurements and low-level ABI evidence |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Windows-first read-only device/driver evidence and package inspection workbench | Read-only hardware/package evidence, deterministic report formats; no driver install or execution |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Offline audio/DSP product; Qt/C++ implementation and deterministic pack/render contracts | Audio domain, DSP, deterministic sample/pack outputs and visual design specific to audio workflows |
| [DAK](https://github.com/Ivan-VHS/DAK) | Duck OS product repository: kernel, boot, device, runtime and host tooling | Duck OS/kernel/boot/syscall/driver contracts; strict separation of freestanding and hosted components |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Scientific/numerical software, formal/research and computation domain | Numerical correctness, reproducibility, unit/precision and scientific API contracts |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | Engineering decision archive, YNI repository-graph language and bounded contract-proof prototype | Decision provenance, graph validation and explicitly scoped proof outcomes |
| [MEMENTO](https://github.com/Ivan-VHS/MEMENTO) | Local-first RIFT task, memo and alert records with native C11 libraries and host application | Typed record/state contracts, bounded persistence, deterministic projections and recovery |

This table is a first-pass repository-level inventory, not a full dependency graph or a claim that every listed capability is complete. Each project owner must validate its row against current source, project contract, build graph and CI.

## Shared rules

1. Preserve each repository's existing AGENTS.md, architecture constitution, project contract, hierarchy, language profile, schemas and security policy. Resolve contradictions through a reviewed, versioned decision—not by bulk copying.
2. Contract-first integration: identify producer, consumer, canonical schema/API/ABI, version policy, compatibility window, error semantics, trust/capability boundary and test vectors before connecting implementations.
3. Model dependencies as a directed graph. Reaper's policy/contracts and Pytyliki's native primitives are upstream only where declared; DAK, OPlague, VentuSample and Kaskad retain independent domain boundaries. Do not introduce cycles or hidden runtime coupling.
4. Read-before-write in every repository: inspect clean baseline, branch/HEAD, AGENTS.md, workflows, manifests, schemas, public API/ABI, generated sources and downstream consumers. Never overwrite an existing standard blindly.
5. No language monoculture. Reaper/Pytyliki ecosystem language goals do not silently replace an established native toolchain in DAK, VentuSample, OPlague or Kaskad. Migration requires a parity matrix, explicit replacement path, compatibility plan and retirement gate.
6. Evidence is mandatory. Capability status must be backed by current source and reproducible tests. Separate implemented, partial, simulated, delegated, host-dependent and planned.
7. Security defaults: least privilege, deny-by-default capability admission, bounded parsing/resource use, safe path handling, no secret leakage, no untrusted driver/kernel/module execution, and no privileged host mutation without explicit scoped action.
8. Shared UI/design language is a token and accessibility contract, not identical screens. Product-specific information architecture and native platform conventions remain intact.
9. Reproducibility: pin toolchains and dependencies where appropriate, validate schema/version compatibility, preserve deterministic fixtures and capture command/target/revision/results.
10. CI/release: protect default branches; do not bypass reviews or required checks. Integrate in dependency order only after checks pass. Draft/conflicting PRs and unstable checks remain open; no force push or destructive branch cleanup.

## Workstreams and completion gates

- Architecture & ownership: publish an owner/boundary map and identify overlapping or contradictory contracts with exact file references.
- API/ABI/schema: compare versioned contracts and consumer usage; add compatibility/conformance fixtures before changes.
- Build/toolchain: inventory toolchains, dependency locks, target matrices, reproducible build steps and generated-code provenance.
- Security/DevSecOps: reconcile threat models, permissions, secret scanning, supply-chain checks and artifact provenance without weakening stricter local controls.
- Design/UX: map shared tokens, typography, accessibility and state semantics to each product's native UI; avoid copying a mobile shell into desktop/OS products.
- Documentation/localization: link canonical sources, remove contradictory duplicate guidance only after migration references exist, keep README claims evidence-backed and maintain supported locales.
- Integration/release: build a validated DAG, compatibility matrix, CI evidence and release/rollback plan.

## Required execution sequence

1. Snapshot all eight default branches and inspect their governance, architecture, contracts, workflows and dependencies.
2. Produce a cross-repository mismatch register with severity, exact evidence, affected consumers, proposed resolution and rollback.
3. Establish/confirm canonical contracts and ownership through focused PRs; do not change runtime behavior in the inventory pass.
4. Implement independent contract/test fixes in parallel only when their dependency edges are clear.
5. Integrate upstream contracts first, then adapters/consumers; update pins only with compatibility evidence.
6. Run each repository's native checks plus cross-repository conformance, build and security checks.
7. Publish verified status, unresolved conflicts, owners/reviewers and release readiness. A created issue/PR is coordination—not completion.

## Current status

- Eight repositories were returned by the linked GitHub account's repository listing on 2026-12-09.
- Repository trees and root README files were inspected for all eight; selected contributor and documentation-control files were sampled. This is not a complete source, dependency, CI-run, collaborator or branch-protection audit.
- No team/collaborator has been assigned or contacted by this charter. Review responsibility must be confirmed from actual repository permissions and active contributors.
- No repositories have been merged, force-pushed, mass-edited or released as a result of this document.
