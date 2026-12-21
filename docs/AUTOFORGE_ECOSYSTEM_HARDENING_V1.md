# VHS AutoForge Ecosystem Hardening Standard v1

**Status:** normative engineering adoption map  
**Applies to:** Reaper, DAK, Pytyliki, OPlague, VentuSample, Kaskad, Ynifed and MEMENTO  
**Purpose:** turn the supplied 250-step roadmap and the useful ideas in `auto_forge_core` into repository-specific, evidence-gated engineering work.

> This document defines ownership and acceptance criteria. It does not claim that roadmap items are implemented. AutoForge is an engineering method, not a new runtime or a reason to copy one generic framework into every repository.

## 1. Governing rule

Apply a proposal only where it belongs to the repository's domain and current implementation boundary. A roadmap item, declaration, manifest, generated file, mock, or successful metadata check is not implementation evidence. Do not widen a project's scope merely because a task appears in the 250-step list.

The current `auto_forge_core` sample is a design sketch, not production-ready code. In the supplied source, transform execution and post-verification are not wired into the transform loop; `seal_all` does not run the global verification pass; important helpers are stubs; and the pact hash covers only a small subset of state. Do not copy or publish it as a working engine until these gaps are redesigned, implemented, and independently tested. Verify Reaper syntax and imported type/runtime contracts before translating the pseudocode into `.rpr`.

## 2. Shared engineering contract

Every non-trivial transformation or state-changing API must satisfy the following contract, with requirements scoped to the actual resource it owns.

### 2.1 Explicit API semantics

For every public API, record its normative signature, accepted values and invalid values, ownership/borrowing rules, mutation behavior, possible errors, side effects, determinism class, resource bounds, and lifecycle preconditions/postconditions. Keep the machine-readable contract, implementation, generated API reference, and tests consistent.

### 2.2 Transactional transformation pipeline

A transformation follows:

`validate preconditions -> execute against mutable state -> validate postconditions -> commit`

If execution or post-validation fails, return a typed error and leave the observable state unchanged, unless a documented API explicitly supports partial progress. Do not silently skip verification, convert an unknown result into success, or use placeholder validators in a production path. A seal/finalize operation must verify first, publish the sealed state only after all required checks pass, and define repeated-call behavior.

### 2.3 Ownership and resource lifecycle

For each resource-bearing public type, define the applicable transitions, for example:

`Created -> Mutable -> Sealed -> Verified -> Consumed/Released`

Define who owns backing storage, whether references are borrowed or retained, what cleanup consumes, and how aliasing, double release, use-after-release, and mutation after sealing are handled. Do not impose this lifecycle on immutable values that do not own resources.

### 2.4 Bounds, arithmetic and failure behavior

Validate enum values, indices, pointers, slices, counts, lengths and versions before access. Use checked arithmetic for size, offset, alignment, range and allocation calculations before pointer arithmetic or copying. Bound memory, files, recursion, queues and execution time at untrusted boundaries. Test empty-but-valid structures as well as malformed and maximum-size inputs. Error paths must not leave partially changed state or leak owned resources.

### 2.5 Determinism and integrity

Declare which choices are seed-dependent. The same canonical input, source revision, toolchain, target, options, dependency set, seed and environment contract must produce the same canonical result across clean repeated runs. A seed may alter only explicitly declared optimization or sampling choices; it must not alter semantics or verification acceptance.

Integrity evidence must be computed over a versioned canonical representation of all relevant inputs and outputs—not just counts, sizes or a seed. Include the applicable source/configuration identity, target, options, dependency/toolchain versions, normalized intermediate representation, ordered transformations, feature set, ABI/format version, emitted bytes, symbols and relocations. Use a documented collision-resistant digest for tamper-evidence; keep reproducible-build identity separate from a security signature or trusted attestation.

### 2.6 Conformance and evidence

Each changed public behavior needs positive, negative, malformed-input, boundary, empty-state and deterministic-replay coverage where applicable. State-changing APIs also need failure-atomicity and lifecycle tests. Cleanups must be idempotent and preserve live references. Compiler, runtime, hardware and file-format claims require end-to-end tests on the named target; mocks and metadata-only tests prove only their own scope.

Publish exact commands, target profile, toolchain/revision, test result, artifact digest and remaining limitations. Keep `implemented`, `partial`, `experimental`, `planned`, `blocked` and `not applicable` distinct. Never turn an unrun check into a pass.

## 2.7 Live input and immutable frame snapshots (conditional)

When a subsystem accepts continuous, device, sensor or interactive input, ingress must be explicit and event-driven. Do not hide polling loops, timers or implicit sampling inside domain logic. Capture a validated, immutable `InputState` at the declared frame/transaction boundary; consumers observe that snapshot rather than a mutable device buffer. Define sequence/timestamp ordering, stale-input expiry, cancellation, disconnect and queue-overflow behavior, and test each path. These requirements are **not applicable** to static research corpora, ordinary batch calculators or offline render paths unless they actually add a live-input subsystem.

## 2.8 Interactive UX integrity (conditional)

For interactive surfaces, apply the ecosystem's resilient-UX principles without inventing UI features for headless components:

- **Undo-first:** destructive or state-changing actions are reversible where the domain permits it; recovery restores the complete prior state and relationships, not just the visible item. A transient toast is not the undo record.
- **Context-first:** expose relevant actions at the point of work through focused shortcuts, command palettes or contextual menus where they materially reduce navigation.
- **Useful-by-default:** default views and empty states provide a meaningful next action without inventing data or permissions.
- Preserve focus, selection, accessibility and responsive layout behavior across state transitions. Presentation-only changes must not mutate domain state.
- State the exact boundary of reversibility. Never promise rollback for an operation whose persistence, external side effects or multi-resource transaction cannot be restored.

## 3. Ownership map for the 250-step roadmap

| Roadmap area | Primary owner | Adoption boundary |
|---|---|---|
| 1–50: IR, type system, CFG/SSA, optimization, register allocation, stack and ABI | Reaper | Compiler semantics and verified compiler pipeline. Native implementation requires separate target evidence. |
| 51–100: instruction selection, target lowering, scheduling, object formats, symbols, relocations, debug and unwind | Reaper | Only targets and object formats actually implemented and covered by conformance tests. |
| 101–150: allocators, memory/concurrency primitives, runtime, diagnostics and self-hosting | Reaper + Pytyliki; DAK for OS enforcement | Reaper owns language/runtime semantics; Pytyliki owns bounded native mechanisms; DAK owns kernel and OS enforcement. GC, JIT, futex and similar facilities are conditional, not universal requirements. |
| 151–200: printers, parsers, build tooling, incremental work, PGO, sanitizers, fuzzing, formal checks, SBOM and rollback | Reaper, with repository-specific test owners | Tooling and verification are shared by contract, but tests and evidence remain owned by the system they validate. |
| 201–250: packages, updates, storage, filesystems, devices, graphics, audio, network, init and shell | DAK + Pytyliki; OPlague and VentuSample for their bounded domains | DAK owns OS features and enforcement; Pytyliki owns reusable native mechanisms; OPlague remains read-only; VentuSample remains an offline audio product. |

Kaskad, Ynifed and MEMENTO consume selected verification and durability principles, not the compiler or operating-system feature list.

## 4. Repository-specific adoption gates

### Reaper — language, compiler, runtime and toolchain

**Adopt:** the IR/type/CFG/SSA foundation; verified optimization passes; liveness and register allocation; target lowering; ABI/object/relocation/debug/unwind work; deterministic build artifacts; compiler conformance, fuzzing and regression coverage.

**Acceptance gates:**
- The Semantic Core and conformance corpus remain normative; prototype/reference paths do not acquire authority by implication.
- Every optimization pass declares preconditions, preserved invariants, failure behavior and post-verifier. The pipeline actually invokes both execution and post-verification.
- SSA, CFG, type/effect/capability and ownership checks reject malformed programs with stable diagnostics.
- Register allocation, stack layout, calling convention, object writing and relocation are validated against target-specific fixtures and executable end-to-end tests.
- Integrity hashes cover canonical compilation identity and outputs. Repeated clean builds are compared byte-for-byte for every claimed reproducible target.
- A feature is marked native/production only after the emitted artifact executes correctly on the stated target. Self-hosting and parity remain evidence-gated.

**Do not adopt:** unimplemented pseudo-opcodes, fake emitters, unconditional-success validators, arbitrary runtime features, or a generated backend framework before the language and target contract exists.

### DAK — operating system, kernel, boot, services and desktop

**Adopt:** resource-lifecycle discipline for kernel objects; checked memory/range arithmetic; event and interrupt boundaries; scheduler and IPC invariants; capability-ledger integrity; filesystem/block-device transactions; package/update snapshots; driver and system-service conformance.

**Acceptance gates:**
- Boot, ELF, memory-map, syscall, driver, DABI64 and on-disk contracts remain versioned and target-qualified.
- Kernel, host tooling and user-space services stay separate. Host builds or desktop simulations never count as kernel execution.
- Every device, driver, storage and privileged operation is capability-gated, bounded, auditable and recoverable; ordinary tests remain read-only.
- QEMU/ISO evidence names the exact firmware, architecture, image and tested boot path. A smoke test is not proof of general hardware support.
- State-changing storage, package and update operations define atomicity, rollback and crash-recovery behavior.
- Native target features are not declared shipped from a policy document or catalog entry alone.

### Pytyliki — native systems and processor mechanisms

**Adopt:** CPUID/ISA and usable-state qualification; target descriptors; bounded memory/arena/pool APIs; SIMD and numerical kernels; C ABI ownership rules; benchmark integrity; platform-adapter conformance.

**Acceptance gates:**
- Reported CPU features distinguish processor support from OS-enabled execution state; unsupported instructions are never executed as a side effect of discovery.
- Every public C ABI function defines widths, alignment, ownership, buffer capacity, error mapping and version compatibility.
- Numeric operations define overflow, precision, rounding and deterministic behavior; benchmarks separate warm-up, measured runs, checksums and integrity checks.
- Hardware access is bounded and capability-gated. Read-only is default; firmware, erase, write and protection changes require explicit authorization and a recovery plan.
- C11/Python compatibility remains a migration bridge until a Pytyliki replacement passes output, ABI and target parity gates.

### OPlague — read-only device and driver-package inspection

**Adopt:** bounded parsers, staged validation, provenance-preserving evidence, canonical fingerprints, safe archive inspection, structured result/error contracts and replayable audit cases.

**Acceptance gates:**
- Device inventory and package inspection remain read-only. No install, load, unload, repair, firmware write or host configuration mutation is introduced by a parser or adapter.
- INF, ZIP, UDRV, PE and SYS inputs are treated as untrusted; paths, entry counts, decompressed sizes, compression ratios, offsets, integer arithmetic and recursion are bounded.
- A hardware-ID match remains a candidate relationship, never a compatibility certificate. Unknown telemetry stays unknown.
- Evidence records retain source, version, digest and inspection limits. Tamper-evident hashes are not described as digital signatures.
- Cross-platform offline inspection and Windows-only live inventory are tested and labelled separately.

### VentuSample — deterministic offline audio and DSP

**Adopt:** deterministic render identity; bounded DSP graph execution; numeric/audio safety contracts; WAV and pack-format validation; golden audio vectors; reproducible export manifests and license/source provenance.

**Acceptance gates:**
- The engine remains offline unless a separate real-time audio architecture is explicitly designed and verified. Do not imply DAW, VST/AU host or hardware-driver capabilities.
- Validate PCM dimensions, frame counts, channel counts, sample rates, buffer lengths and byte-size arithmetic before allocation or copying.
- DSP parameters, feedback, wet levels, peak control and numerical limits are explicit; malformed graphs fail without partial render publication.
- Same seed, preset, parameters, source hashes and engine version produce the same canonical render within the documented exactness/tolerance policy.
- C++20 DSP remains the declared implementation until a Pytyliki replacement passes numerical, audio-golden, performance and pack-parity gates.

### Kaskad — mathematical corpus and computational evidence

**Adopt:** exact arithmetic, canonical serialization, deterministic reference vectors, finite enumeration, reproducible experiment records, provenance and independent verification.

**Acceptance gates:**
- Definitions, axioms, claims, proofs, counterexamples and epistemic statuses remain the scientific source of truth.
- Proof, independent review, finite exhaustive verification, computational observation and numerical approximation remain distinct evidence classes.
- Exact discrete results use exact arithmetic. Approximations identify units, precision, rounding mode, assumptions and error bounds.
- Every experiment pins algorithm/version, seed, data checksum and source revision; results are independently reproducible.
- Engineering refactors never rewrite a theorem, proof, definition, notation or claim status. Computation does not promote a conjecture to a theorem.

### Ynifed — decision-context archive and temporal graph

**Adopt:** explicit snapshot lifecycle and typed relationships; graph and temporal invariants; atomic storage mutations; archive-format validation; append-only audit integrity; deterministic diff/export.

**Acceptance gates:**
- Snapshot state transitions and relation types are validated, including temporal ordering and cycle policy; rejected transitions do not partially update the graph.
- SQLite transaction/WAL and backup behavior are tested under interruption, reopen, concurrent access and recovery. A successful in-memory operation is not proof of durable commit.
- EVSP exports validate header, version, lengths, CRC and resource bounds before import; malformed archives are rejected atomically.
- Audit verification checks chain continuity and content; optional signatures are reported separately from hashes and no trusted timestamp is implied without an authority.
- Covenant and risk scores remain heuristics, not semantic proof or calibrated probabilities. Reaper contracts and Python host adapters retain their documented boundary until parity evidence supports migration.

### MEMENTO — local-first attention workspace and RIFT

**Adopt:** typed sticker lifecycle; deterministic projections; explicit time injection; atomic Capsule persistence; complete Undo snapshots; durable idempotent outbox state; responsive MORA policy.

**Acceptance gates:**
- Notification projections remain pure functions of the graph and an explicit `now_ms`; no hidden wall clock, polling loop or implicit push side effect is introduced.
- Lifecycle transitions are typed and reversible where promised. Undo preserves complete before/after state and all relevant relationships after transient UI affordances disappear.
- Capsule save/restore is tested for atomicity, versioning, malformed input, interruption and state equivalence.
- Outbox deltas carry stable idempotency keys, durable delivery state and explicit retry/cancellation semantics. A local model is not described as peer discovery or a working mesh transport.
- Responsive/accessible layouts do not change domain state; native execution and storage claims remain gated by Reaper runtime evidence.

## 5. Cross-repository integration rules

- Reaper owns general language semantics, compiler policy, application/domain orchestration and the typed contracts used to request services.
- Pytyliki owns bounded low-level mechanisms and target-qualified native services. It does not become the owner of application policy.
- DAK owns OS architecture, privileged enforcement, kernel/device integration and release evidence.
- OPlague and VentuSample remain separate domain products; shared native services are consumed only through versioned, capability-scoped contracts.
- Kaskad, Ynifed and MEMENTO keep their scientific, decision-archive and local-first domain authorities. They may consume Reaper/Pytyliki support without surrendering their source-of-truth boundaries.
- Every cross-repository interface identifies producer, consumer, version, ownership, errors, resource limits, compatibility policy and conformance fixtures. No hidden dependency or unversioned shared state.

## 6. Execution order and change control

1. **Inventory:** record current tree, source of truth, public APIs, resource types, workflows, tests, dependencies and current commit. Classify observations as Known, Inferred or Unknown.
2. **Contract:** close ambiguous API, ownership, lifecycle, error and determinism semantics before implementation.
3. **Safety:** fix bounds, checked arithmetic, partial mutation, false-success stubs and incomplete verification paths before adding optimization or scope.
4. **Conformance:** add positive, negative, boundary, empty-state, replay, tamper and failure-atomicity tests for the affected component.
5. **Implementation:** change one bounded domain slice at a time. Keep generated/vendor inputs and compatibility bridges under their existing source-of-truth rules.
6. **Evidence:** run the exact affected checks and target-qualified end-to-end validation; update feature status and owner documentation only from observed results.
7. **Review:** use a focused branch and PR. Do not merge, publish releases, change branch protection or perform risky hardware/firmware actions without the applicable authorization.

Do not add another generic CI workflow merely to announce this standard. Extend the existing owner-specific validation pipeline only when a concrete automated check is identified, has a test fixture, and does not duplicate an existing gate.

## 7. Minimum release checklist

- [ ] Public signatures and semantic contracts are explicit.
- [ ] Ownership and lifecycle rules are defined for each public resource.
- [ ] All untrusted boundaries use checked arithmetic and explicit resource limits.
- [ ] Precondition, execution and postcondition checks actually run; failures are typed and atomic.
- [ ] Integrity covers canonical relevant state and output; reproducibility claims are tested separately.
- [ ] Positive, negative, boundary, empty-state and replay tests cover changed behavior.
- [ ] End-to-end evidence matches the exact target and feature claim.
- [ ] Cross-repository contracts are versioned and ownership is unambiguous.
- [ ] Documentation distinguishes implemented, partial, experimental, planned, blocked and not applicable.
- [ ] The reviewed diff is focused and no unrelated naming, formatting or architectural churn was introduced.
