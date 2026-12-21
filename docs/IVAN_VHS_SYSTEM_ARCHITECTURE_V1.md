# Ivan-VHS System Architecture v1
## From local primitives to a connected portfolio

**Status:** normative portfolio architecture  
**Portfolio:** Ivan-VHS  
**Scope:** Pytyliki, Reaper, OPlague, VentuSample, DAK, Kaskad, Ynifed, MEMENTO, SAM and Kungen  
**Architecture form:** adaptive layered monoliths with explicit, versioned portfolio boundaries.

## 1. Purpose

Every repository is a complete product or knowledge system within its own declared scope. Its core, contracts, domain systems, frameworks, services, applications, tools, visual language, build path, diagnostics and release evidence must form one coherent local architecture.

The repositories also strengthen one another. Each project is reviewed as a potential source of tested mechanisms, contracts, algorithms, authoring patterns, evidence and operational practices. Useful contributions are distilled and adapted to the receiving project's language, domain and maturity. Code ownership is never transferred merely to make directory trees look alike.

The architecture is therefore **locally complete and selectively connected**. It is not a requirement that every repository import every other repository or host every kind of application.

## 2. Portfolio invariants

1. Each repository has one documented product identity, primary domain and owner for every canonical artifact.
2. The local core is the lowest stable layer. It does not depend on applications, user interfaces or higher-level workflows.
3. Dependencies point downward within a repository. Cross-repository dependencies cross only declared, versioned interfaces.
4. Domain algorithms remain in their domain-owning repository.
5. Shared contracts describe data, types, effects, errors, lifecycle and compatibility; a contract alone does not prove a working implementation.
6. A peer contribution is accepted only after source inspection, license/provenance review, compatibility analysis, adaptation, tests and an ownership decision.
7. No repository is required to implement a daemon, plugin host, event bus, GUI or flagship application when that capability is outside its product purpose.
8. Host-only, simulated, specified, experimental and implemented capabilities remain visibly distinct.
9. No global mutable singleton is required. Components receive the narrow context and capabilities they need.
10. Build, tests, security, diagnostics, documentation and reproducibility are cross-cutting controls, not afterthoughts.

## 3. The local architecture

The following layers are logical responsibilities. Existing paths are mapped in each repository's .vhs/repository-architecture.v1.json; path names are not implementation evidence.

| Layer | Responsibility | Dependency rule |
|---|---|---|
| **L0 — Foundation** | Primitive values, checked arithmetic, memory/resource rules, errors and minimal runtime support | Zero or explicitly bounded dependencies |
| **L1 — Contracts** | Domain types, schemas, ABI, serialized records, events and lifecycle contracts | Depends on L0 only |
| **L2 — Systems and subsystems** | Canonical domain engines and resource-owning mechanisms | Depends on L0–L1 |
| **L3 — Frameworks** | Reusable lifecycle, composition, UI, plugin, serialization, test and workflow frameworks where applicable | Depends on lower layers and declared domain APIs |
| **L4 — Subroutines and services** | Small reusable operations, pipelines and higher-level orchestration | Lower subroutines do not know about UI; orchestration composes services |
| **L5 — Applications and tools** | System applications, focused mini-tools, CLI, editors, inspectors and developer tools | Consume supported APIs; do not duplicate domain logic |
| **L6 — Product experience** | Main app, workbench, handbook, research portal or other primary user-facing composition | Composition root; no new domain implementation hidden in the shell |
| **Cross-cutting — Design** | Tokens, assets, icons, typography, layout, motion and accessibility | Shared visual contract; no business logic in presentation |
| **Cross-cutting — Delivery** | Build orchestration, configuration, testing, observability, security, packaging and release | Every layer is checked through evidence appropriate to its risk |

### 3.1 Local core

The core is a narrow owner of stable primitives and shared runtime rules. Do not create one universal mega-core. A repository may have a few cohesive core libraries if they own genuinely different resources or ABIs. Core initialization must be deterministic, teardown ordered and failures explicit.

### 3.2 Types and schemas

Use domain types for values whose units, ranges or ownership matter. Examples include bytes, nanoseconds, sample rates, frame counts, memory offsets, claim identifiers and versioned record IDs. Plain integers remain acceptable for ordinary indices and counts that have no separate invariant.

Schemas are the source of truth for cross-process or cross-repository data. They define versions, required fields, unknown-field policy, bounds, error responses and migration behavior. Generate bindings only from a pinned schema source; generated code is not hand-edited.

### 3.3 Events and state

Use typed in-process events when decoupling has measurable value. Critical real-time, interrupt and boot paths use bounded records and avoid allocation or blocking. Cross-repository communication is not an implicit global event bus: use explicitly exchanged artifacts, pull requests, versioned APIs or user-authorized federation. Local state has one canonical owner.

### 3.4 Frameworks and subroutines

Frameworks standardize recurring mechanics, not every possible feature. A framework must have at least one real consumer, a stable contract and tests. Keep lower-level operations small and deterministic; place multi-step orchestration in upper services. Avoid circular dependencies and generic helper warehouses.

### 3.5 Applications and tools

System applications protect and operate the product itself. Small tools perform one focused task with low startup and resource cost. Both consume the same domain API and design tokens as the flagship experience. Headless use remains supported where the product needs it.

### 3.6 Design and product experience

The parent Ivan-VHS signature may use the portfolio's established black, warm-white and signal-yellow visual language. Individual products keep their own identity, palette and accessibility needs. Shared tokens may be generated into several languages from one reviewed source. Design files and assets remain versioned source material.

## 4. Portfolio ownership

| Repository | Canonical center | Owns | Must not absorb |
|---|---|---|---|
| **Pytyliki** | Native Core / Silicon Trace | Hardware characterization, bounded native mechanisms, processor and performance evidence | General compiler policy, audio production, kernel policy or driver mutation |
| **Reaper** | Language Core / VHS Foundry | General language semantics, compiler, IR, policy and cross-project orchestration | Other projects' domain engines or unverified hardware operations |
| **OPlague** | Device Core / Steward | Device and driver inventory, package evidence, approved lifecycle planning and receipts | Generic processor benchmarking, kernel ownership or audio DSP |
| **VentuSample** | Audio Core / CrateGraph | Audio sources, DSP, musical time, routing and deterministic offline rendering | Generic device management or an independent general compiler |
| **DAK** | Kernel Core / Nest | Boot, kernel, memory, scheduler, syscall and native OS service contracts | Replacing host-side inspection tools or owning compiler semantics |
| **Kaskad** | Mathematical Core / K3 Proof Atlas | Mathematical definitions, claims, proof obligations, exact computation and publication | General application infrastructure or claims that computation proves a theorem |
| **Ynifed** | Decision Core / Decision Mesh | Decision records, alternatives, evidence provenance, graph and durable archive | A general compiler, task engine or hardware implementation |
| **MEMENTO** | Record Core / RIFT Capsule | Tasks, memos, alerts, reminders, lifecycle and local persistence | Formal decision semantics, repository merge control or hidden GitHub polling |
| **SAM** | Merge Core / Gatehouse | PR evidence, merge eligibility, queue planning, auto-merge requests and receipts | Hosting-platform merge execution or bypassing required protections |
| **Kungen** | Method Core / Curriculum Atlas | Authored curriculum, technique catalogue, lesson progression, assessment and learning handbook | Artificial OS services, general-purpose software runtime or unverified lineage claims |

## 5. Adaptive contribution model

Every peer is considered as a possible donor, but no peer is copied wholesale. For each candidate contribution:

1. Identify the exact donor artifact and its owner.
2. Inspect source, tests, licenses, maturity and current consumers.
3. State the recipient problem that the contribution solves.
4. Choose the smallest reusable principle, algorithm, tool or contract.
5. Adapt naming, language, storage, errors and lifecycle to the receiving repository.
6. Add a versioned boundary only when data or execution crosses repository ownership.
7. Add regression and conformance tests; compare behavior against a reference where needed.
8. Record provenance, accepted scope, rejected scope and retirement conditions.

### 5.1 Portfolio contribution routes

| Donor | Useful contributions | Primary recipients / limits |
|---|---|---|
| **Reaper** | Typed policy contracts, compiler-backed workflow definitions, orchestration and conformance conventions | Shared portfolio workflows; it does not become the owner of recipient domain logic |
| **Pytyliki** | Checked native primitives, memory/CPU mechanisms, bounded parsing and performance evidence | DAK, OPlague, VentuSample and Reaper through explicit APIs and parity gates |
| **OPlague** | Device identities, package metadata, hardware-ID evidence and lifecycle receipts | DAK and Pytyliki as evidence artifacts; inspection does not certify a driver |
| **VentuSample** | Deterministic DSP algorithms, sample transformations, audio graph semantics and signal test fixtures | Reaper may call declared audio workflows; audio implementation remains in VentuSample |
| **DAK** | Boot/ABI contracts, process and service boundaries, native session constraints | Applications targeting DAK; no host app is treated as a native OS service without proof |
| **Kaskad** | Exact arithmetic references, formal definitions, proof obligations and counterexample discipline | Mathematical or numeric components in Reaper/Pytyliki; finite computation is not a general proof |
| **Ynifed** | Decision snapshots, provenance, alternatives, compatibility rationale and read-only impact traces | All projects as optional records; no peer runtime or implicit network access |
| **MEMENTO** | Typed task/reminder references, lifecycle and time-handling patterns | Projects needing explicit follow-up; the referenced task remains canonical in MEMENTO |
| **SAM** | Merge eligibility, queue planning, idempotency, audit and CI evidence conventions | Repository delivery workflows; SAM requests host auto-merge but does not perform the merge |
| **Kungen** | Structured curriculum, progressive instruction, assessment rubrics and human-readable practice records | Onboarding, documentation and educational material where relevant; no forced code dependency |

A relationship may be marked **not applicable**. This is an explicit architecture decision, not a failure to collaborate. The complete ten-project portfolio map is separate from the existing six-repository language federation and does not silently expand that federation or Ynifed's current directed-link contract.

## 6. Build, test and operational framework

Each repository owns its build and release path. Shared portfolio conventions do not replace its toolchain.

- **Build:** deterministic inputs, pinned toolchains, content-based incremental work where supported, generated-code provenance and reproducible artifacts.
- **Configuration:** schema validation, explicit precedence, safe defaults and atomic updates where persistent state is changed.
- **Testing:** unit, integration, end-to-end, property/fuzz, boundary, compatibility and performance tests according to risk. Preserve a small deterministic reference path.
- **Architecture enforcement:** dependency-direction checks, schema validation, API/ABI compatibility checks and detection of undeclared peer imports.
- **Diagnostics:** stable codes, structured records, source/revision correlation and useful remediation.
- **Security:** least authority, bounded inputs, explicit effects, safe failure and auditable recovery.
- **Delivery:** CI can build, test, package and request auto-merge under policy. It cannot invent successful evidence, bypass review or silently merge its own change.

## 7. Portfolio naming and visual language

Use [Ivan-VHS Naming Standard v1](IVAN_VHS_NAMING_STANDARD_V1.md). Product/domain names remain primary; VHS is reserved for genuinely shared artifacts. Prefer precise technical names over ornamental layer names. Directory maps reflect the product's existing topology; do not mass-move source to imitate this document.

The parent-brand signature is not a global product reskin. Shared surfaces may reuse the portfolio mark and tokens; each repository retains the visual identity required by its audience.

## 8. Implementation roadmap

### Phase 0 — Inventory and ownership
Map real files, owners, language surfaces, maturity and current CI. Record present paths separately from planned work. Do not infer implementation from a directory name.

### Phase 1 — Foundation and contracts
Stabilize the smallest local core and versioned domain contracts. Add schema validation, checked bounds, stable errors and dependency-direction checks.

### Phase 2 — One complete vertical slice per repository
Select one useful end-to-end path in each domain: a benchmark receipt, compiled program, device-inspection case, audio print, DAK boot/process path, mathematical claim record, decision archive, task lifecycle, merge receipt or curriculum lesson.

### Phase 3 — Reusable frameworks and tools
Extract only mechanics proven by multiple real consumers. Integrate CLI, diagnostics, config, test harnesses and focused developer tools through the same APIs.

### Phase 4 — Product composition
Connect the workbench, desktop, handbook, research portal or main application to the canonical services. Keep headless and recovery paths available where required.

### Phase 5 — Peer transfer and evidence
Accept cross-repository contributions one interface at a time. Run conformance tests against donor fixtures, document compatibility and update the portfolio ledger.

### Phase 6 — Release readiness
Require reproducible builds, documented supported environments, passing tests, security and migration review, complete user documentation and verified release artifacts. “100%” means every declared acceptance criterion is evidenced; it is not a claim that every conceivable feature exists.

## 9. Completion contract

A repository is not complete because its folders exist or its architecture document is long. Completion requires:

- every in-scope component has an owner and a real implementation or an explicit not-applicable decision;
- every public contract has version, bounds, errors, compatibility and tests;
- every app and tool uses canonical domain services;
- dependency direction is checked in CI;
- design, localization, accessibility and error recovery are covered where relevant;
- build, tests, packaging and recovery are reproducible;
- cross-repository imports and artifacts are declared and validated;
- implemented, experimental, specified and planned capabilities are accurately labelled.

Each repository profile records the current path map and the next audit needed. It is a starting ledger, not a completion certificate.
