# Reaper Ecosystem Application Adoption Implementation Plan

> **For agentic workers:** Use this plan task-by-task. Keep each repository change on a focused feature branch and open a reviewable pull request. Steps use checkbox syntax for tracking.

**Goal:** Deliver one real, runnable Reaper application in each of the nine repositories, using Reaper for application policy/orchestration and retaining only justified native mechanisms behind versioned contracts.

**Architecture:** Reaper Core is the compiler/runtime authority. Each consumer repository owns its domain application package and tests. Cross-repository contracts are versioned and capability-gated; no shared monolithic runtime is introduced.

**Tech Stack:** Reaper .rpr, Reaper compiler/VM/native backend, repository-native C/C++/Rust/Qt/Windows adapters where required, GitHub Actions, JSON Schemas and reproducible build tooling.

**Spec:** docs/superpowers/specs/2026-12-13-reaper-ecosystem-application-adoption-design.md

## Global Constraints

- Reaper owns new general application behavior, domain policy and orchestration.
- Native code remains only for runtime/compiler backend, OS interfaces, hardware, ABI, DSP, UI hosting or measured performance.
- Preserve each repository's AGENTS.md, language profile, workstream map, public APIs, ABI, data formats, IDs and supported behavior.
- No ambient host effects; unknown or unavailable capabilities fail closed.
- No new product code in an unrelated language; migration code is allowed only as a documented compatibility boundary.
- Every code task starts with a failing Reaper-native or repository-native regression test.
- Every code PR includes a validated .vhs/tasks/<task-id>.json manifest if required by the target repository's engineering agreement.
- No production-ready claim without current-commit clean build, tests, security checks and domain-specific evidence.
- Do not delete legacy implementations before Reaper parity and an independently reviewed migration.

## Review Focus

- A Reaper module parses but is not actually runnable by the repository's pinned Reaper toolchain.
- A host adapter accidentally grants more authority than the operation requires.
- A migration changes serialized state, ABI, result ordering, numeric behavior or observable error semantics.
- A deterministic output depends on wall-clock time, filesystem order, locale, ambient environment or an unpinned dependency.
- An application passes happy-path fixtures while malformed, boundary or interrupted operations violate its contract.

---

## Task 1: Reaper Core — close the compiler/runtime/bootstrap gates

**Repository:** Ivan-VHS/Reaper

**Files to inspect/change as the design is decomposed:**
- selfhost/compiler.rpr, selfhost/typed_ast_core.rpr
- selfhost/typed_ir.rpr, selfhost/typed_lowering.rpr, selfhost/optimizer_core.rpr
- selfhost/ir_verify.rpr, selfhost/span.rpr, selfhost/source_map.rpr
- scripts/bootstrap_check.py, tests/, .github/workflows/typed-compiler-pipeline.yml
- docs/REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md

**Interfaces:**
- Consumes: current grammar and Semantic Core v1; existing Reaper-authored compiler pipeline and Pytyliki DABI64 boundary.
- Produces: one verified typed control-flow representation shared by optimizer, VM and native backend, then a deterministic multi-stage bootstrap contract.

- [ ] Audit current Typed AST, IR, CFG/SSA and bootstrap behavior against the spec and record Known/Inferred/Unknown evidence.
- [ ] Expand Reaper-authored Typed AST over all currently supported grammar forms, including lexical scopes, functions, branches and loops; reject unsupported constructs with stable diagnostics.
- [ ] Extend typed IR to explicit functions/basic blocks/control-flow edges and SSA identity; validate unique definitions, operand availability, phi predecessor coverage, dominance and effect propagation.
- [ ] Add pre/post verifier gates for each optimizer/lowering pass; add differential tests preserving evaluation order, short-circuit behavior, errors, effects and source maps.
- [ ] Route VM and native backends through the same verified typed IR contract; keep unsupported operations explicit.
- [ ] Define runtime allocator/frame/error/resource/host-service contracts and move only justified host mechanisms behind Pytyliki ABI.
- [ ] Replace bootstrap preflight-only evidence with clean staged builds: Reaper 0 -> Reaper 1 -> Reaper 2, fixed toolchain/target metadata, byte-for-byte artifact comparison and conformance at every stage.
- [ ] Run the compiler, runtime, backend and bootstrap workflows on clean runners; update the roadmap only with observed evidence.

**Exit:** each claimed compiler feature is represented in the normative spec and a conformance corpus; all IR consumers pass the common verifier; bootstrap stages rebuild deterministically. Full self-hosting is not claimed before the chain actually passes.

## Task 2: Pytyliki — first full Reaper client

**Repository:** Ivan-VHS/Pytyliki

**Interfaces:**
- Consumes: Reaper package/application contract and a versioned Pytyliki C11 native ABI.
- Produces: runnable Reaper Workbench orchestration for processor inventory, bounded measurements, profile management and evidence reports.

- [ ] Inspect local AGENTS.md, language profile, workstream map, C ABI headers and current workbench workflows.
- [ ] Define a Reaper application manifest and typed request/result/error records.
- [ ] Add Reaper-native tests for supported profiles, invalid parameters, unavailable capabilities, measurement bounds and deterministic report ordering.
- [ ] Implement .rpr application modules that call only the declared ABI adapter; verify ABI version, widths, ownership, buffer lifetime and error mapping.
- [ ] Differentially compare Reaper application outputs with existing CLI/workbench behavior.
- [ ] Keep measurement kernels, CPU probing and target-specific mechanisms in C11; do not port performance-sensitive primitives merely for language uniformity.
- [ ] Add repo-local CI conformance and document supported/unsupported application features.

**Exit:** a clean checkout runs the Reaper application against the real C ABI and passes parity/conformance tests.

## Task 3: OPlague — read-only diagnostics application

**Repository:** Ivan-VHS/OPlague

**Interfaces:**
- Consumes: read-only device/package evidence providers and Reaper application contracts.
- Produces: Reaper-driven inspection plans, normalized findings, review decisions and evidence reports.

- [ ] Inspect local engineering rules, OPL/OPLAG ownership and the existing Rust/Python/host inspection surfaces.
- [ ] Define typed inspection request, evidence record, unknown-state and error contracts.
- [ ] Add negative tests for malformed packages, oversized input, untrusted paths, unsupported signatures and missing device metadata.
- [ ] Implement Reaper application workflows using bounded read-only adapters.
- [ ] Preserve the invariant that no workflow installs, removes, enables, unloads, executes or modifies drivers/devices.
- [ ] Compare normalized evidence with current inspector results and wire the Reaper conformance suite into CI.

**Exit:** read-only workflow is executable, evidence is traceable and all mutation attempts remain impossible through the exposed adapter.

## Task 4: Ynifed and SAM — federation and merge policy

**Repositories:** Ivan-VHS/Ynifed, Ivan-VHS/SAM

**Interfaces:**
- Consumes: Reaper typed contracts, Ynifed durable decision records, SAM merge-gate data and narrow GitHub effects.
- Produces: Reaper-driven decision/federation workflows and fail-closed merge eligibility/queue plans.

### Ynifed
- [ ] Preserve YNI as its own declarative federation language and the existing C11 front end.
- [ ] Add Reaper modules for decision lifecycle, contract evaluation, repository graph reasoning and provenance assembly.
- [ ] Keep archive persistence behind its existing storage adapter; prohibit arbitrary GitHub writes, network and repository mutation from YNI/Reaper policy.
- [ ] Verify IDs, chronology, optimistic version conflicts, exports and reachability parity.

### SAM
- [ ] Keep Reaper as the canonical human-readable merge policy contract.
- [ ] Add tests for absent/pending/failed CI, draft PRs, unresolved threads, insufficient approvals, blocking labels and stale head SHAs.
- [ ] Keep the only write-side GitHub operation in a narrow adapter that requests auto-merge; never immediately merge.
- [ ] Verify idempotency, audit records, permission failure and race handling before enabling any queue automation.

**Exit:** both applications run from Reaper source, preserve their respective domain boundaries and fail closed when proof or permission data is incomplete.

## Task 5: MEMENTO and Kaskad — deterministic workflows

**Repositories:** Ivan-VHS/MEMENTO, Ivan-VHS/Kaskad

### MEMENTO
- [ ] Inspect RIFT/Capsule schemas, lifecycle transitions, undo semantics and local persistence.
- [ ] Implement Reaper orchestration for typed task/memo/alert operations and pure projections with explicit now_ms.
- [ ] Test save/restore, interrupted writes, stale/duplicate outbox deltas, cancellation, retry, undo and malformed state.
- [ ] Retain native persistence/Qt boundaries where needed; do not claim remote delivery or mesh transport from a local outbox.

### Kaskad
- [ ] Preserve mathematical sources, axioms, proofs, citations and epistemic statuses unchanged.
- [ ] Implement Reaper workflows for typed research records, claim indexing, experiment manifests and deterministic report assembly.
- [ ] Keep exact arithmetic/reference kernels in their declared owner; pin algorithm versions, seeds, dataset hashes and source revisions.
- [ ] Test exact vectors, overflow, invalid records, repeatability and provenance.
- [ ] Never promote computation or finite verification to proof of a theorem.

**Exit:** both workflows are reproducible and traceable; domain source material and existing state formats remain compatible.

## Task 6: DAK — Reaper application/system layer

**Repository:** Ivan-VHS/DAK

- [ ] Inspect kernel/boot/driver ABI, capability ledger, host services, application shell and local workstream map.
- [ ] Define a Reaper application service contract for user-space lifecycle, orchestration and capability requests.
- [ ] Implement Reaper modules for supported service/application workflows through a narrow host broker.
- [ ] Test denied capabilities, malformed IPC, resource exhaustion, stale handles, path traversal and host failures.
- [ ] Keep kernel, boot, memory manager, drivers, compositor primitives and privileged host operations native.
- [ ] Verify hosted application behavior separately from real DAK kernel/desktop-session claims.

**Exit:** Reaper applications execute in the declared host/runtime path without gaining implicit kernel or host authority.

## Task 7: VentuSample — Reaper production orchestration

**Repository:** Ivan-VHS/VentuSample

- [ ] Inspect audio engine, DSP ownership, deterministic rendering contract, seed/style profiles and audio-device boundaries.
- [ ] Define a Reaper session manifest with versioned seed, style, bounded parameters, source IDs and export policy.
- [ ] Implement Reaper workflows for project setup, generation orchestration, sample/chop routing, preset validation and export manifests.
- [ ] Keep C11/C++ DSP, audio buffers and device I/O in the native engine.
- [ ] Test exact seed replay, parameter boundaries, invalid assets, cancellation, output checksums and engine-version mismatch.
- [ ] Compare generated metadata and audio-level invariants with existing native workflows.

**Exit:** the Reaper session workflow drives the real DSP engine and produces reproducible exports without replacing the DSP core.

## Task 8: Portfolio closure — nine executable applications

**Repositories:** all nine above.

- [ ] Verify each repository has a runnable .rpr entrypoint, manifest, typed contracts, explicit effects and versioned host adapters.
- [ ] Run each repo's conformance suite and cross-repository contract tests on the current head.
- [ ] Verify clean builds, deterministic artifacts, security analysis and release packaging per supported target.
- [ ] Confirm branch protection, required CI checks, review policy and safe auto-merge behavior before enabling automation.
- [ ] Compare each application's Reaper output with the old implementation; retire only the exact legacy slice that has proven parity.
- [ ] Publish per-repository maturity and known-limit reports; no blanket production-ready badge.

**Exit:** all nine repositories have an independently runnable Reaper application and current evidence. Production readiness is granted per app/version/target, not to the portfolio by assertion.

## Initial NEXT-10 forecast

| Stage | Work | Dependency | Status at plan creation |
|---:|---|---|---|
| 1 | Typed AST expansion and semantic coverage audit | Current grammar/Semantic Core | Ready to decompose |
| 2 | CFG/SSA typed IR and verifier | Stage 1 | Planned |
| 3 | Optimizer preservation gates | Stage 2 | Planned |
| 4 | Shared VM/native typed IR consumption | Stages 2–3 | Planned |
| 5 | Runtime resource/effect contract | Stage 4 | Planned |
| 6 | Deterministic bootstrap chain | Stages 1–5 | Planned |
| 7 | Pytyliki ABI application | Stages 4–6 | Planned |
| 8 | OPlague read-only application | Stage 7 pattern/contract | Planned |
| 9 | Ynifed/SAM workflows | Core + repo contracts | Planned |
| 10 | MEMENTO/Kaskad, DAK, VentuSample and portfolio gates | Core + prior application patterns | Planned |

Forecast entries are not completion claims. Refresh this horizon after each verified milestone and update the status table with current commit/test evidence.
