> **Authority:** Portfolio priority and task order are governed exclusively by [SOVEREIGN-ROADMAP.md](../SOVEREIGN-ROADMAP.md). This document is a subordinate safety/architecture specification; its capability descriptions are not evidence that a host adapter exists.

# Reaper Evolution Safety and Execution Policy Specification v1

**System ID:** `reaper.apex.universal-engineering-evolution/v1`  
**Short name:** Reaper APEX  
**Canonical language:** Reaper (`.rpr`)  
**Canonical repository:** `Ivan-VHS/Reaper`  
**Status:** normative engineering protocol; implementation maturity remains evidence-based  
**Applies to:** every engineering task that has a Reaper, code, architecture, automation, integration, testing, build, runtime, compiler, toolchain, or system-design dimension.

> **One task. The whole Reaper capability map. One coherent implementation. One measurable improvement to the next task.**

---

## 1. Executive contract

Reaper APEX defines how work across the Ivan-VHS engineering ecosystem is discovered, designed, implemented, verified, and carried forward. It turns the instruction “use Reaper in every task and improve Reaper while doing so” into a repeatable engineering system rather than a slogan.

For every engineering task, the implementer must inspect the canonical Reaper repository at the level relevant to the requested change, identify existing language and infrastructure capabilities, and make an explicit Reaper contribution. The contribution may be a `.rpr` implementation, compiler/runtime/IR improvement, standard-library capability, backend or ABI adapter, Reaper-authored policy, typed contract, integration module, conformance fixture, test harness, code-generation path, build-tool feature, or a documented and tested bridge to an existing host implementation.

The requirement is universal participation, not universal replacement. A task written primarily in Python, C, C++, Rust, JavaScript, or another stack still uses the complete Reaper repository as its architecture and capability source. Reaper must contribute where it provides a real semantic, orchestration, contract, tooling, verification, or implementation benefit. Existing native ownership, compatibility, performance constraints, external APIs, security boundaries, real-time guarantees, and domain-specific languages remain authoritative. A C driver does not become Reaper code merely to satisfy a slogan; it gains Reaper-owned declarations, checked interfaces, integration tests, and higher-level policy where that is the correct boundary.

Reaper APEX is cumulative. Each task should leave behind reusable capability: code, a contract, a test, a diagnostic, a target profile, a verified lowering step, a documented adapter, a migration tool, or a clear evidence record. The next task should be able to build on that asset. “Exponential evolution” describes the compounding effect of reusable improvements; it is not a promise that performance, features, or project maturity increase at a mathematically exponential rate. Claims remain tied to measurements and tests.

This document is a governance and engineering contract. It does not certify that an individual compiler stage, runtime service, backend, kernel feature, hardware path, or cross-repository adapter is already implemented. Every implementation status must be established from source and fresh verification evidence.

## 2. Normative language

The words **MUST**, **MUST NOT**, **REQUIRED**, **SHOULD**, **SHOULD NOT**, and **MAY** express protocol requirements.

- **MUST** means a task cannot be considered conformant without the requirement, unless a documented blocker makes it impossible in the current environment.
- **SHOULD** means the requirement is expected; an exception needs a concrete technical reason recorded in the task result.
- **MAY** means the choice is optional and must not be represented as a completed capability merely because it is listed here.
- **Reaper participation** means a meaningful, inspectable contribution from the Reaper language or its repository: implementation, contract, policy, tool, test, adapter, or compiler/platform improvement.
- **Full-repository inspection** means checking the repository structure and the relevant source, tests, contracts, build configuration, CI and project instructions, not just searching one isolated file. Depth is proportional to risk and scope; it does not mean reading every byte of a large repository on every small task.
- **Infrastructure layer** means any layer required to make a feature compile, link, load, execute, interact with a host, or be verified.
- **Evidence** means a source reference, reproducible command result, test output, benchmark artifact, ABI fixture, target run, or explicitly recorded limitation.

## 3. The nine APEX laws

### Law 1 — Reaper is always part of the engineering analysis

For every engineering task, inspect the canonical `Ivan-VHS/Reaper` repository. Identify relevant existing modules before proposing a new abstraction. If the task is outside the Reaper repository, inspect the Reaper side and the destination project's ownership and integration contract. A task that cannot use Reaper directly still needs an explicit assessment of the appropriate Reaper contract, adapter, test, or non-participation boundary.

### Law 2 — Every task leaves a Reaper contribution

A non-trivial engineering task MUST add or improve at least one Reaper-owned artifact or produce a specific, evidence-backed explanation of why no source change is warranted. Preferred contributions are executable `.rpr` code, a reusable standard-library function, IR or runtime capability, typed integration contract, backend binding, target description, conformance fixture, tool, diagnostic, or Reaper-authored test. “We looked at Reaper” alone is not a contribution. When no change to the Reaper repository is justified, record the reusable Reaper boundary and the reason in the task result; do not invent empty modules to satisfy a count.

### Law 3 — Build the missing layer, not a bypass

When a requested feature is blocked by a missing parser construct, type rule, IR operation, verifier invariant, lowering rule, runtime service, ABI definition, target backend, loader behavior, or kernel service, identify that missing layer and implement the smallest correct end-to-end path. Do not hide the gap behind a host-language shim and then call the feature Reaper-native. A compatibility shim can be a valid migration step if it is explicitly bounded, tested, and not misrepresented as native implementation.

### Law 4 — One semantic authority

Source meaning is defined once by the Reaper language specification and canonical semantic implementation. The reference runtime, VM, C17 compatibility route, native backend, LSP, Studio, CLI, formatters, linters, and integrations are consumers of the same semantics. They must not invent independent evaluation order, type conversions, effects, ownership, error rules, or operator behavior. During migration, multiple execution routes may coexist only behind explicit conformance and parity gates.

### Law 5 — Preserve the owning stack and domain

Reaper participation does not transfer ownership of another repository's domain engine. Use Reaper for general product logic, policy, workflow orchestration, contracts and tests where appropriate. Use the owning technology for bounded native mechanisms, kernel internals, audio DSP, external platform SDKs, UI frameworks, drivers, and code that has a hard ABI or real-time constraint. A cross-language boundary is a first-class design element, not an architectural defect.

### Law 6 — No unverified capability inflation

A design, schema, registry row, comment, example, build stub, or green documentation check does not mean a feature is implemented. Use the maturity vocabulary in Section 11. Keep backend support, runtime support, target support, and self-hosting status separate. Never claim a full self-hosted compiler, direct object writer, native parity, hardware access, or OS service unless the exact path was built and exercised.

### Law 7 — Evidence is part of the implementation

Every behavioral change includes positive and negative tests, boundary tests, malformed-input behavior, deterministic checks where relevant, and appropriate target/runtime verification. Native mechanisms require ABI or target evidence. Compiler changes require semantic and differential conformance tests. System changes require failure/recovery tests and explicit privilege review. Performance claims require reproducible measurements and workload disclosure.

### Law 8 — Reuse before expansion

Search the complete relevant Reaper capability map and current project code before creating new modules, services, formats, registries, runtimes, schedulers, adapters, or databases. Extend the canonical implementation. Consolidate duplicates only with compatibility evidence. Do not create new layers merely to make the architecture look more sophisticated.

### Law 9 — Each change improves the next change

Leave behind reusable code, test fixtures, diagnostic contracts, target profiles, build recipes, migration support, or reliable documentation. Record a lesson only when it is durable and useful. Use the existing Reaper task-evolution/journal facilities when available; do not create a second competing memory system. A recorded trend can propose an RFC, but it must never silently mutate grammar, ABI, trust policy, release state, or protected branches.

## 4. Universal task routing

Every task receives one primary workstream and optional secondary workstreams, consistent with the repository's existing VHS Language Work Router and local `.vhs/workstream-map.v1.json` files. The three engineering workstreams remain distinct:

1. **Language Engineering** — Reaper grammar, semantic core, typed representations, compiler, runtime, libraries, CLI, Studio, LSP/DAP, package/build tools and language-level conformance.
2. **Hardware & Native Engineering** — target-specific mechanisms, C ABI, DABI64, platform characterization, kernel/driver-facing code, native execution, memory and hardware interfaces. Reaper participation occurs through explicit contracts, policy, code generation or tests, with the owning native project implementing the mechanism.
3. **Domain & Integration Engineering** — application behavior, workflows, domain services, cross-repository adapters, automation, data contracts and product integration. Reaper provides typed logic, orchestration, contracts, or test coverage when useful.

A task MUST have exactly one primary stream. Secondary streams are allowed only when there is a real, named interface or verification dependency. The primary stream is determined by the owner of the behavior being changed, not by the language in which the first file happens to be written.

The existing language router and ownership maps remain authoritative for language selection. Reaper APEX adds a universal Reaper-participation requirement; it does not erase Pytyliki, Oplag, Ventu, Ynifed, OPlague, DAK, VentuSample, Kaskad, or any other project's declared ownership. When a task is clearly a language task, inspect all relevant language tracks and choose the earliest verified blocker in the source-to-conformance path. When a task is an application task, do not turn it into a new language implementation exercise unless the language layer is genuinely blocking the product feature.

## 5. Mandatory repository reconnaissance

Before implementation, the agent MUST establish a small repository map based on current source, not memory alone.

### 5.1 Canonical Reaper scan

At minimum, inspect:

- root `README.md`, `ARCHITECTURE.md`, `AGENTS.md`, `SYSTEM_CONTEXT.prompt`, `CONTRIBUTING.md`, and any local instructions;
- relevant language specification, semantic-core rules, diagnostics and public API/ABI contracts;
- existing implementation modules for the requested capability;
- `.rpr` source, self-hosted source, native headers/sources, generated bindings and compatibility wrappers as applicable;
- unit, integration, conformance, fuzz, regression and target tests associated with the path;
- `pyproject.toml`, CMake/build definitions, package data, test configuration and dependency constraints;
- `.github/workflows`, required CI behavior, release workflows and repository security policy;
- current task journal/evolution tooling, migration notes and the latest relevant implementation audit.

Do not infer current implementation from a README statement when the source tree contradicts it. Do not infer completeness from file names. A folder named `native_backend` may be experimental; a runtime file may cover a subset; a backend registry may only describe planned adapters. Confirm callable entrypoints and their tests.

### 5.2 Destination repository scan

For an external repository, inspect its root instructions, architecture, language profile, workstream map, ownership manifest, actual source and tests, build graph, CI, and integration contract. Identify the exact artifact owner. Check whether a Reaper adapter or integration already exists. Preserve the destination's established conventions and all local instructions that are stricter than this document.

### 5.3 Scope-sensitive depth

A one-line documentation typo does not require a complete native compiler audit. A new source-language feature does. A public ABI change requires inspecting all known producers and consumers. A memory-management change requires checking allocation, ownership, cleanup, error and cancellation paths. A cross-repository protocol change requires both ends and their compatibility fixtures. Record what was inspected and what could not be inspected.

### 5.4 Reconnaissance output

The implementation plan MUST include:

- primary workstream and task owner;
- Reaper modules/contracts found and reused;
- destination modules/contracts found and reused;
- missing layer or explicit reason a new layer is unnecessary;
- compatibility and security boundaries;
- tests and exact verification commands;
- intended artifacts and migration path.

This list should be short for a small task and detailed for a compiler, runtime, ABI, kernel, or cross-repository change.

## 6. What counts as Reaper participation

The required participation is capability-based. Choose the smallest contribution that materially strengthens the requested work.

### 6.1 Direct Reaper implementation

Implement application logic, state transitions, validation, deterministic workflow behavior, domain policy, reusable transformations, source processing, test orchestration or system policy in `.rpr` when the current language/runtime supports the required behavior. Prefer existing standard-library and platform APIs. Avoid building a second implementation of an existing feature.

### 6.2 Compiler or language contribution

When Reaper itself cannot express or compile the requested behavior, extend the canonical frontend, semantic model, type/effect system, canonical IR, verifier, optimization, lowering, backend, runtime, or diagnostics. A language feature is not complete when only the parser accepts it. The full feature contract is specified in Section 7.

### 6.3 Runtime and platform contribution

Implement missing host-service abstractions, resource handles, scheduler or I/O integration contracts, runtime profiles, memory/string/collection primitives, error mapping or platform-facing dispatch where Reaper owns the behavior. Delegate actual OS privilege, device control and target-specific low-level operations to their owning platform projects.

### 6.4 Reaper-authored contracts and policies

A `.rpr` contract, machine-readable manifest, schema, target profile, effect policy, migration description or backend descriptor is valid participation when it is consumed by executable validation or tests. A file added only for visual completeness is not.

### 6.5 Reaper interoperability

A task implemented in another language may add a typed Reaper-facing adapter, generated binding, stable C ABI definition, serialization contract, test vector, conformance harness, or differential test. Both sides MUST agree on ownership, layout, versioning, errors, cancellation and resource release.

### 6.6 Reaper verification contribution

A Reaper task can improve the ecosystem by adding fixtures, semantic cross-checks, protocol validators, ABI layout tests, differential execution, fuzz targets, target runners, diagnostics or reproducible benchmark harnesses. Tests must execute a meaningful behavior and fail when the contract is broken.

### 6.7 Evidence-backed no-op

For a narrowly scoped task where no Reaper source change is technically appropriate, state the assessment: which Reaper modules were inspected, which existing contracts already cover the boundary, why changing them would duplicate ownership or weaken compatibility, and which external implementation remains the owner. Reuse and run the relevant Reaper contract/tests where possible. This exception avoids empty changes; it is not a path to skip Reaper analysis.

## 7. The complete language-feature gate

Any new or changed Reaper language construct, type, operator, intrinsic, built-in function or source-level behavior MUST be evaluated end to end.

1. **Specification:** define syntax, meaning, evaluation order, precedence, typing, errors, effects, ownership and compatibility.
2. **Lexing:** recognize tokens and preserve source byte offsets, line/column behavior and malformed-input diagnostics.
3. **Parsing:** build the canonical syntax representation, reject invalid forms deterministically and preserve source spans.
4. **Resolution:** resolve identifiers, modules, overloads, imports, scopes and visibility according to one rule set.
5. **Typing:** enforce operand/result types, generic rules, conversion policy, overflow policy and target-independent constraints.
6. **Effects/capabilities:** declare I/O, state, process, network, clock, device, shell, FFI, thread or unsafe effects. Require host-issued capabilities where authority is needed.
7. **Semantic model:** preserve evaluation order, short-circuiting, ownership, lifetime, cleanup, errors and cancellation semantics.
8. **Canonical IR:** lower the feature into typed, versioned and verifiable canonical IR with source provenance. Do not encode semantic meaning only in a backend-specific side channel.
9. **Verification:** reject malformed IR, type mismatches, invalid control flow, illegal capabilities, resource violations and unsupported target operations before execution or code emission.
10. **Optimization:** preserve observable semantics; provide before/after verification and differential tests. Optimizers must not invent effects or discard required cleanup.
11. **Execution:** update the reference runtime/VM as applicable. Runtime behavior must agree with the specification and canonical IR.
12. **Native lowering:** implement each claimed target route explicitly. Unsupported targets must fail with a stable diagnostic before publishing an artifact.
13. **ABI/runtime calls:** define argument/result layout, ownership, error mapping, stack alignment, unwind/cleanup, calling convention and versioning.
14. **Tooling:** update formatter, LSP, DAP, Studio, CLI, syntax highlighting, completion and documentation examples where affected.
15. **Conformance:** add positive, negative, boundary, malformed, differential, deterministic and resource-limit fixtures.
16. **Migration:** preserve old source and serialized contracts or provide a versioned migration with rollback and deprecation evidence.

A feature may be released with a documented subset, but the supported subset MUST be explicit. Parser acceptance is not proof of executable support. Reference VM support is not proof of native backend support. Native lowering is not proof of loader or target runtime support.

## 8. Canonical compiler graph

The intended compiler graph remains a single, one-way pipeline:

```text
Source
  -> Tokens / SourceMap
  -> Syntax AST
  -> Resolved AST
  -> Typed Semantic Model
  -> Canonical Typed IR
  -> Verified HIR
  -> SSA MIR
  -> Optimized MIR
  -> Target LIR
  -> ABI Lowering
  -> Instruction Selection / Register Allocation
  -> Object Emission
  -> Link / Package
  -> Loader / Runtime
  -> Observable Program Result
```

The actual repository may contain several transitional routes: legacy Python-hosted compilation, the canonical reference checker, a bytecode VM, C17 AOT, self-hosted Reaper source, and native target experiments. They may coexist while their responsibilities and maturity are explicitly recorded. They must converge on the same semantic authority and must not silently claim parity.

### 8.1 Stage ownership

- **Lexer and parser:** source syntax, spans, recovery and AST shape.
- **Resolver:** names, imports, scopes, visibility and symbol identity.
- **Type/effect checker:** types, effect sets, capability requirements and diagnostics.
- **Typed AST / Semantic Model:** canonical resolved and typed meaning.
- **Typed IR / FlowIR:** source-independent executable intent, explicit types, effects, provenance and control flow.
- **HIR:** language-oriented operations after semantic checking, preserving high-level ownership and cleanup.
- **MIR:** explicit control-flow graph, SSA or equivalent data-flow form, explicit blocks and terminators.
- **LIR:** target-ready primitive operations, virtual registers and explicit ABI interactions.
- **Backend:** instruction selection, register allocation, stack frame, calling convention and emission.
- **Runtime:** services that cannot or should not be fully lowered to target instructions.
- **Loader/linker:** relocation, symbol resolution, permissions and executable startup.

One stage must not reach backward into a later stage to reconstruct source meaning. The backend consumes verified target-ready intent; it does not re-run the type checker. The runtime does not reinterpret syntax. Studio does not own a second parser. The loader does not accept unverified compiler metadata as authority.

### 8.2 IR invariants

Each IR version MUST define:

- type identity and representation rules;
- operation IDs and operand/result arity;
- block, terminator and control-flow validity;
- value definition and use rules;
- dominance and phi/block-argument semantics when SSA is used;
- constant and numeric overflow behavior;
- memory effects, aliasing and volatility where applicable;
- ownership, borrow, drop and cleanup semantics;
- exception/error/cancellation behavior;
- capability/effect requirements;
- source provenance, source map and stable diagnostic mapping;
- target-independent layout rules and target-specific layout metadata;
- serialization format, version and validation limits.

IR verification must be deterministic, bounded and safe on hostile input. It must validate identifiers, counts, nesting, payload sizes, block references, type tables, operation tables, offsets and resource budgets before deep allocation or recursive traversal.

### 8.3 IR migration and canonicality

The project may have Typed AST, HIR, MIR, LIR, bytecode, semantic graph or other named forms. Their existence does not automatically make one canonical. Designate the normative boundary for each route, define conversions and verifiers, and record why older forms remain. Migrate one consumer at a time using differential fixtures. Do not rename or delete an IR form for aesthetics.

## 9. Runtime architecture

The runtime is a set of explicit services behind a stable execution profile, not a bag of host calls.

### 9.1 Runtime profiles

Define named, versioned profiles for at least the relevant environments: hosted development, deterministic test, sandboxed application, native AOT, freestanding or kernel-facing, and constrained/embedded. A profile specifies available services, memory model, scheduler model, error transport, threading, filesystem/network availability, capabilities, clock source, resource budgets and shutdown behavior. A profile name is not evidence that all of its services exist.

### 9.2 Runtime domains

The runtime architecture SHOULD keep these concerns independently testable while presenting consistent language semantics:

- value representation and type metadata;
- allocation, arenas, heap limits and ownership cleanup;
- strings, bytes, arrays, collections, maps and iterators;
- arithmetic, conversions, overflow and numeric helpers;
- I/O abstractions, streams and bounded buffers;
- files and paths behind explicit host authority;
- process and environment access behind capability gates;
- threads, tasks, synchronization and cancellation;
- clocks, deadlines, timers and deterministic test clocks;
- errors, result values, traces and diagnostic correlation;
- resource handles, leases, transactions and finalization;
- module loading, native calls and FFI boundaries;
- runtime reflection and compiler metadata where supported.

### 9.3 Memory and ownership

Each allocation has a documented owner, lifetime and release path. Avoid invisible global allocators and hidden process-wide state. Bound allocation by profile or operation budget. Large inputs must be length-checked before allocation. Cleanup must run on success, error, cancellation and early return paths. If the language does not yet implement ownership or borrow semantics, do not claim compiler-enforced safety; use explicit handle APIs and verifier/runtime checks appropriate to the current subset.

### 9.4 Strings and collections

String encoding, normalization policy, byte length, character length, slicing semantics and invalid-sequence behavior must be specified. Collection mutation rules, iteration invalidation, ordering, hashing stability and allocation behavior must be explicit. Iterators own or borrow their underlying values in a documented way. A runtime container is not safe merely because its C structure is hidden behind a Reaper function.

### 9.5 I/O and resources

I/O APIs declare effects and capabilities. Resource handles must be typed, bounded and released exactly once. Async operations define cancellation, deadlines, backpressure and shutdown. A failed acquisition must not leak a partial resource. File, network, database, process, device and GPU operations remain host-owned mechanisms unless a particular runtime profile explicitly implements them.

### 9.6 Concurrency

Concurrency semantics require explicit scheduling, memory visibility, cancellation points, error propagation, task lifetime, join behavior, queue limits and shutdown rules. Never introduce unbounded queues or implicit detached work. Do not claim data-race freedom without an enforced ownership or synchronization model and relevant tests. Real-time paths must avoid locks, unbounded allocation and blocking I/O.

## 10. Backend federation and target architecture

Backends are capability-qualified consumers of verified IR. Target selection must be explicit and reproducible. The backend must reject unsupported operations instead of emitting stubs, silently choosing a different ABI, or pretending a host compiler is native Reaper code generation.

A target pack SHOULD include:

- target triple and architecture feature set;
- object format, linker and loader expectations;
- ABI version and calling convention;
- integer, pointer, alignment and endianness rules;
- stack alignment, red-zone and register preservation rules;
- unwind, exception and cleanup support;
- TLS, atomics, threading and runtime profile;
- system-call/service boundary where relevant;
- CPU feature selection and minimum target guarantee;
- required runtime libraries and their versions;
- supported IR operations and unsupported-feature diagnostics;
- conformance fixtures and target execution evidence.

### 10.1 x86-64

The x86-64 backend must be described by a versioned target profile. Hosted System V and Windows x64 ABI behavior remain distinct. Validate register use, stack frame, shadow space where relevant, stack alignment, callee-saved state, relocation types, object format, symbol naming, unwind metadata and entrypoint startup. A hosted C compiler path is a compatibility route, not proof of a direct Reaper assembler or object writer.

### 10.2 ARM64

ARM64 support requires explicit AAPCS64 behavior, register preservation, stack alignment, relocation handling, object format, platform calling conventions and target-specific tests. Do not infer support from a successful cross-compilation of C generated by Reaper.

### 10.3 E2K / Elbrus

E2K work must be isolated behind a target pack and verified assembler/backend route. Any VLIW scheduling, instruction bundling, register-window assumptions, memory-ordering, cache behavior and ABI layout require toolchain and hardware/emulator evidence. Optimization ideas such as fixed-point specialization, cache alignment, CPU pinning or vector packing are hypotheses until measured on the named target. Preserve a portable baseline.

### 10.4 WebAssembly and constrained targets

A WASM target must declare the exact module/component profile, imports, memory limits, table and stack assumptions, WASI or host API version and capability model. Embedded and freestanding targets must define startup, allocator availability, panic/error handling, I/O availability, stack limits, interrupt restrictions and static data placement. Do not claim a freestanding runtime while depending on hosted libc startup.

### 10.5 Backend federation

The existing backend federation contract remains authoritative for project roles. Reaper owns canonical language semantics, typed domain-facing contracts, effect admission, backend selection, dispatch policy and diagnostics. Pytyliki owns the bounded native mechanisms delegated to it. DAK owns kernel and OS policy and service implementation. OPlague owns its diagnostics and read-only device/package domain. VentuSample owns its offline audio/DSP domain. Kaskad owns its mathematics and research evidence. Other projects retain their declared owner. A registry entry is not implementation evidence.

## 11. ABI, FFI and native boundaries

Every ABI is a public contract. Specify:

- ABI name, major/minor version and compatibility policy;
- type layout, width, alignment, endianness and padding;
- parameter/result passing and ownership transfer;
- string/byte encoding and length representation;
- error/status representation and stable code mapping;
- pointer lifetime, mutability and aliasing rules;
- allocation/free ownership and allocator compatibility;
- callbacks, reentrancy, thread affinity and concurrency;
- cancellation, deadline and shutdown behavior;
- target restrictions and feature negotiation;
- symbol naming, visibility, calling convention and unwind policy;
- backward-compatibility fixtures and generated header/source consistency.

A foreign call must validate caller-controlled lengths, pointers, tags, enum values, version fields and resource limits. Do not trust an adapter merely because it is local. FFI code must translate failures into stable Reaper diagnostics without erasing the underlying cause. Do not pass language-managed object layouts to native code as an accidental ABI; use explicit C-compatible or DABI64 structures.

## 12. Kernel and operating-system integration

Reaper is not automatically the owner of an operating-system kernel. DAK remains the kernel/OS owner, and Pytyliki remains the owner of the assigned low-level native mechanisms. Reaper owns its language-facing system APIs, effect/capability policy, target backend, DABI64 contract and application/service orchestration.

For OS-facing work:

- keep user mode and kernel mode responsibilities separate;
- make syscall and service contracts versioned and bounded;
- treat capabilities as host-issued authority;
- specify process, thread, memory and handle lifecycle;
- define IPC message limits, ordering, timeout, cancellation and peer failure;
- define VFS and storage consistency, journaling and recovery semantics;
- keep drivers and privileged code in their owning native project;
- validate address ranges, alignment, page permissions and integer overflow;
- test malformed requests and partial failure paths;
- never treat a host simulation as real hardware validation.

A Reaper runtime can target DAK through a stable service ABI without embedding the DAK kernel into the language runtime. Likewise, a DAK kernel can be implemented in C/assembly while Reaper provides user-facing service policy, startup metadata, typed IPC clients and integration tests.

## 13. Security, capability model and supply-chain integrity

Security is an architectural property and a release condition, not an afterthought.

### 13.1 Authority

No ambient filesystem, process, shell, network, clock, device, GPU, audio, native-library or kernel authority. Effects declare intent; the host issues actual capabilities. The verifier validates that the program is allowed to request the capability in the selected profile. The runtime checks the capability at the operation boundary. The underlying host service checks its own authority again.

### 13.2 Resource safety

Bound input sizes, parser nesting, IR records, module counts, recursion, instructions/steps, heap, stack, file descriptors, queue slots, output bytes and deadlines. Reject over-budget workloads deterministically. Cancellation must release owned resources and leave state consistent.

### 13.3 Untrusted inputs

Treat source files, package metadata, serialized IR, plugin descriptors, FFI payloads, IPC messages, model outputs and build artifacts as untrusted at their trust boundary. Validate before allocation, execution, linking or privileged dispatch. Fuzz the parsers and verifiers. Do not expose raw host pointers or unrestricted reflection to untrusted code.

### 13.4 Supply chain

Pin toolchain and dependency versions where practical. Record build provenance. Separate source identity from artifact identity. Sign release artifacts only through an explicit configured process. Keep credentials out of source, logs, CI artifacts and task journals. Use least-privilege workflow permissions and avoid untrusted pull-request code receiving secrets.

### 13.5 Threat modeling

For new runtime services, ABI surfaces, package operations, code execution paths, native plugins or privileged integrations, record assets, trust boundaries, attackers, attack surface, mitigations, residual risks and tests. Security-sensitive behavior requires reviewer approval and must not be auto-promoted from a successful test alone.

## 14. Testing and conformance pyramid

Testing must follow the path from local invariant to real target behavior.

1. **Unit tests:** small pure functions, type rules, helpers, diagnostics and data structures.
2. **Contract tests:** schemas, manifests, ABI layouts, runtime APIs and adapter envelopes.
3. **Parser/IR fuzz tests:** hostile syntax, serialized input, invalid graph structures and limits.
4. **Conformance tests:** language behavior and canonical evaluation rules.
5. **Differential tests:** reference runtime vs VM, native backend vs reference behavior, generated bindings vs source schema.
6. **Integration tests:** compiler to linker/loader/runtime, Reaper to host adapter, services to storage and IPC.
7. **Target tests:** actual target ABI, object format, executable startup and hardware/emulator route.
8. **Performance tests:** reproducible workloads and regression thresholds.
9. **Recovery tests:** cancellation, timeout, crash, partial write, resource exhaustion and rollback.
10. **Release tests:** reproducible package, metadata, signature/provenance and upgrade compatibility.

For each behavior, include positive, negative, malformed and boundary cases. Add regression fixtures for every discovered bug. Tests must fail for a real violated condition. Avoid assertions that only check a file exists or a registry count when the goal is runtime behavior.

## 15. Cross-repository integration model

Each repository owns its domain. Reaper provides shared language semantics, typed contracts, policy, orchestration, compilation and conformance where appropriate. Integrations must use explicit versioned interfaces and keep one owner per artifact or mechanism.

| Project | Domain owner | Appropriate Reaper contribution | Boundary that must remain separate |
|---|---|---|---|
| Reaper language/toolchain | Reaper | Canonical semantics, compiler, runtime, IR, tools and system libraries | Native providers and OS implementation remain delegated |
| Pytyliki | Pytyliki | Reaper-facing contracts, policy, codegen targets and cross-check fixtures | Bounded native C11 mechanisms, hardware probing and host characterization |
| DAK OS | DAK | DABI64 target, typed service clients, policy and IPC contracts | Kernel, boot, scheduler, VFS, privileged services and driver ownership |
| OPlague | OPlague | OPL semantic integration, typed policy and verified local adapter | Device/package inspection and reversible domain transactions |
| VentuSample | VentuSample | Audio workflow contracts, typed orchestration and integration tests | DSP, offline audio processing, device callbacks and audio product ownership |
| Kaskad | Kaskad | Typed computational support and reproducible tooling interfaces | Mathematical definitions, proofs and research evidence status |
| Other application repositories | The repository's declared owner | Reaper logic modules, stable APIs, contracts, build integration and tests | Product-specific frameworks, host SDKs and domain state |

The table is a boundary guide, not a substitute for each repository's actual ownership manifest. Before changing a cross-repository capability, inspect both repositories and update both sides' contract/tests in the same reviewed migration when a shared public contract changes. If the second repository cannot be changed in the current task, record the compatibility state and do not claim end-to-end completion.

## 16. Task lifecycle: from request to reusable capability

### Phase A — Interpret

Translate the request into observable outcomes and constraints. Identify whether it is code, architecture, build, bug fix, migration, performance, security, documentation, or research. Resolve ambiguity from current repository context before asking for information already present. Do not expand the scope merely because the architecture offers many possible layers.

### Phase B — Discover

Inspect the Reaper repository and target project according to Section 5. Search for existing code and contracts. Read relevant tests. Determine the authoritative source of truth and current maturity. Check whether a similar subsystem already exists under a different name.

### Phase C — Route

Choose one primary workstream. Identify language and domain ownership. Determine the Reaper participation point. Select the smallest useful end-to-end slice and list the infrastructure layers it depends on.

### Phase D — Design

Define inputs, outputs, errors, side effects, ownership, limits, capability requirements, versioning and compatibility. Draw the data path where multiple layers are involved. Define what the implementation will explicitly not support.

### Phase E — Implement

Change the canonical owner first. Build through existing module boundaries. Add missing Reaper infrastructure if it blocks the requested behavior. Do not create a second source of truth. Use host-language adapters only at explicit boundaries. Keep every operation bounded and failures recoverable.

### Phase F — Verify

Run formatting, static checks, unit tests, contract tests, conformance, integration and target tests appropriate to the changed path. Use the repository's actual commands. Record exact outcomes. If the environment cannot run a target test, state that it is unverified and provide a reproducible command or fixture.

### Phase G — Integrate

Synchronize documentation, schemas, registries, generated outputs, CI and downstream consumers. Keep changes focused and reviewable. Create a feature branch and pull request. Do not bypass branch protection, required reviews or CI. Use Auto-Merge only when repository policy allows and all gates are satisfied.

### Phase H — Evolve

Record the reusable improvement and remaining blocker using the existing Reaper task-evolution journal if available. Capture durable findings, not private user data. Do not convert one task's result into an automatic language or ABI change. Feed recurring evidence into a reviewed RFC or roadmap decision.

## 17. Maturity and evidence vocabulary

Use the following statuses consistently:

- **specified** — behavior and contract are documented; no executable implementation is implied.
- **planned** — accepted direction with a future implementation slice; not implemented.
- **scaffolded** — structural files, interfaces or stubs exist; core behavior is incomplete.
- **partial** — a named subset works; supported operations and gaps are explicit.
- **implemented** — source behavior exists and relevant tests pass in the stated environment.
- **verified** — implementation passed the full set of applicable contract, integration and target checks for the stated profile.
- **qualified** — the exact release artifact passed the defined compatibility, security, performance and target qualification process.
- **deprecated** — still supported under a declared compatibility window but scheduled for removal.
- **retired** — removed after migration and compatibility obligations were met.

Every status MUST be scoped. Prefer “partial: scalar i64, one basic block, hosted x86-64 C17 path” over “native compiler supported”. Prefer “verified: Linux x86-64, GCC version X, test suite Y” over “works on Linux”. A backend's overall status cannot exceed the weakest required stage for the feature being claimed.

## 18. The compounding evolution model

Reaper APEX treats a task as a capability investment. The value of a change is not only the immediate behavior; it is also the reduction in effort and risk for future changes.

A useful task should improve one or more of these reusable assets:

- **Expressiveness:** source language can express a previously unsupported, useful operation.
- **Semantic precision:** fewer ambiguous rules, stronger types/effects or better diagnostics.
- **Intermediate representation:** a new verified operation, control-flow capability or provenance feature.
- **Execution:** reliable runtime service, VM operation, native path or profile.
- **Portability:** target pack, ABI fixture, adapter or compatibility layer.
- **Safety:** stronger bounds, capabilities, cleanup, parser verification or recovery behavior.
- **Developer velocity:** shared compiler API, LSP, formatter, CLI, build cache or reusable test fixture.
- **Reliability:** differential tests, fuzz corpus, deterministic builds, rollback and release evidence.
- **Integration:** one stable cross-project contract that eliminates duplicated logic.
- **Knowledge:** concise, current documentation and a searchable evidence record.

### 18.1 Compounding, not hype

The desired progression is a capability graph: an IR improvement unlocks runtime lowering; runtime lowering unlocks a standard-library API; the API unlocks multiple applications; those applications add real-world tests; the tests strengthen the implementation and reduce regressions. That is a compounding sequence of dependencies and reuse. It must not be represented as exponential performance growth or guaranteed feature velocity.

### 18.2 Reuse multiplier

When prioritizing work, consider how many later tasks can reuse the asset, how much duplicated code it removes, how many failure modes it prevents, and whether it unlocks a blocked end-to-end path. A tiny foundational verifier can be more valuable than a large isolated feature. Prefer reusable vertical slices over speculative horizontal scaffolding.

### 18.3 Evolution evidence

Record the baseline, change, test coverage, compatibility impact, measurable improvement and remaining limitations. If a task merely rearranges source without improving a contract or behavior, do not count it as a language capability improvement. If performance did not improve measurably, do not claim a speed improvement; a correctness or maintainability gain is still valid.

## 19. CI and GitHub integration

The repository MUST encode the Reaper APEX contract into its development workflow.

### 19.1 Required change discipline

- Work on a focused feature branch.
- Keep the pull request aligned to one primary workstream.
- List the Reaper contribution and destination-owned contribution separately.
- Identify changed infrastructure layers and contract versions.
- Include test commands and actual results.
- Record unverified targets and external dependencies.
- Update architecture/docs/schema/registry when the public contract changes.
- Do not commit generated artifacts without their source-of-truth update.
- Do not weaken required checks or branch protections to land the change.

### 19.2 Workflow gates

A governance workflow may verify the presence and structure of the APEX document, policy manifest, root agent instructions and required links. That workflow proves governance wiring only. It must not be described as compiler, runtime, backend or system verification.

The normal CI remains responsible for source tests and build checks. Language changes require the relevant parser/type/IR/runtime/backend suites. Native changes require ABI and target checks. Cross-repository changes require both sides' contract fixtures when both sides are part of the change.

### 19.3 Pull request record

Every non-trivial PR SHOULD include a short task record with the following fields:

- task outcome and primary workstream;
- Reaper scan performed and relevant modules found;
- Reaper contribution (path, contract, test or tool);
- destination repository owner and host stack preserved;
- infrastructure layers changed or explicitly not changed;
- behavior and compatibility impact;
- tests/commands, target profile and result;
- measured performance or resource impact when claimed;
- maturity status and remaining blockers;
- downstream repositories/contracts requiring coordinated follow-up.

### 19.4 Merge and release

Auto-Merge may be used only when configured and all required checks, reviews, branch protection, signed-off policy and CODEOWNERS requirements are satisfied. A successful merge does not imply a release. Release qualification uses the exact tagged source and generated artifacts.

## 20. Task result and reusable evolution journal

Where the existing Reaper task-evolution implementation is available, use it as the canonical task record mechanism. Do not create a parallel journal or duplicate schema. The task record should separate observed facts from proposals and identify:

- task ID and timestamp;
- primary and secondary workstreams;
- repository and changed paths;
- Reaper participation type;
- relevant compiler/runtime/IR/backend/ABI layers;
- implementation summary;
- test evidence and exact commands;
- blocked or unavailable checks;
- durable observation and proposed follow-up;
- compatibility and security review state.

Journal data must not contain secrets, tokens, private user information, sensitive machine-specific paths or raw environment dumps. A trend is a signal for human review, not automatic permission to alter the language or release process. Keep failed and blocked tasks visible so the system does not learn only from success cases.

## 21. AI agent operating contract

Any coding agent operating in a participating repository MUST:

1. read the root instructions and relevant local instructions;
2. inspect the canonical Reaper repository for the current task's relevant capabilities;
3. inspect the destination repository's actual ownership map and source;
4. preserve the declared owner of every implementation and public contract;
5. identify the Reaper contribution before coding;
6. add the required runtime/IR/backend/ABI/OS infrastructure when it is genuinely missing and within the task boundary;
7. use the smallest correct end-to-end slice;
8. implement in Reaper where supported and valuable, without deleting required host-language code;
9. add tests at the semantic and infrastructure boundaries affected;
10. run available verification and report what was not run;
11. update task evolution records without duplicating the existing system;
12. never claim a source path, repository scan, code change or test that did not occur.

If Reaper source is unavailable in the environment, the agent MUST say that it could not inspect or change the repository. It may use known repository context to form a provisional plan, but it must not claim full-repository use. If GitHub access is unavailable, it must not imply that a commit or PR exists. If a local target is unavailable, state the test as unverified rather than failed or passed.

## 22. Acceptance criteria for APEX conformance

A non-trivial engineering task is APEX-conformant when all applicable criteria are true:

- the current Reaper repository and destination repository were inspected at appropriate depth;
- one primary workstream and the correct domain owner were selected;
- existing Reaper code/contracts were reused or a concrete gap was identified;
- a meaningful Reaper contribution was made, or an evidence-backed no-op exception was recorded;
- the original stack and its compatibility boundaries were preserved;
- every missing enabling layer in the chosen vertical slice was addressed or explicitly delegated;
- interfaces are versioned and inputs, outputs, effects, ownership, errors and resource limits are explicit;
- tests cover positive, negative and boundary behavior relevant to the change;
- exact verification commands and outcomes are reported;
- documentation, schemas, manifests and CI are aligned with changed behavior;
- maturity claims match source and evidence;
- a reusable capability or durable finding is recorded for subsequent work;
- no secrets, private data, unsupported claims or branch-policy bypasses were introduced.

A small typo fix may satisfy a shortened profile, but a compiler, runtime, backend, ABI or kernel feature must satisfy the full applicable feature and target gates.

---

# Implementation profiles

The following profiles convert the universal laws into concrete task procedures. Choose one primary profile and combine others only where the task crosses a real boundary.


## 23. Exceptions and execution boundaries

A task may choose a different implementation route only when the default would break an existing contract, duplicate domain ownership, violate a real-time or resource constraint, introduce a security risk, or impose unjustified deployment cost. Record the affected rule, inspected evidence, owning project, selected alternative, residual risk and revisit condition. A valid example is keeping a driver in DAK/Pytyliki while Reaper owns its typed service contract and tests. An invalid example is declaring Reaper irrelevant because the requested application happens to use Python. Do not create empty Reaper modules to satisfy a checklist; deliver a meaningful reusable boundary or record an evidence-backed no-op.

## 24. Operating rule

For every engineering request, ask: which behavior is changing, who owns it, what does the complete Reaper repository already provide, and which enabling layer is actually missing? Then implement the smallest complete path with Reaper participation, preserve the host stack, verify the boundary and leave the next task with a stronger reusable capability. The compounding effect must be visible in code, contracts, tests or measurements—not marketing claims.
