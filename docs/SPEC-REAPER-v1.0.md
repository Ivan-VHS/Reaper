# SPEC-REAPER-v1.0

**Specification ID:** `reaper.language.v1`  
**Plan IR:** `reaper.plan-ir/v1`  
**Status:** frozen base profile; extension points are versioned separately  
**Target date:** 2026-12-02

This specification freezes the implementable Reaper v1.0 boundary. It does not promote every reserved token, design note, backend experiment or library descriptor into the language.

## 1. Language ownership and boundary

Reaper is the policy, planning and orchestration language in the Ivan-VHS toolchain. Its v1.0 responsibilities are:

- declarative policies, constraints, budgets and admission rules;
- dependency graphs, plan validation and lifecycle/state-transition rules;
- compatibility contracts and versioned interfaces;
- deterministic reports and hand-off descriptions for specialist tools.

Reaper does not directly perform privileged hardware operations. It can describe required capabilities and delegate to a trusted Pytyliki/KREMNIY or DAK adapter. A declaration never grants authority.

Pytyliki owns low-level system primitives, target layouts, address-domain contracts, hardware-facing validation and object-level integration. KREMNIY is the hardware-first declarative profile of Pytyliki, not a competing general-purpose language or runtime. DAK owns OS policy enforcement, kernel/driver authority and runtime services. Repository OS consumes the versioned repository, package, build and artifact contracts; it does not acquire execution authority from a Reaper plan.

## 2. Normative v1.0 source boundary

The v1.0 executable source grammar is the implemented grammar in [REAPER_LANGUAGE_GRAMMAR_V1.md](REAPER_LANGUAGE_GRAMMAR_V1.md), paired with [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) and [the token catalogue](../language/token_catalog.json).

The following are normative for this profile:

- statements: import, export, make, vary, change, emit, yield, craft, when/otherwise, each/in, loop/while and expression statements;
- declarations use `:=`; a single `=` is not assignment;
- the canonical flow operator is `::`;
- current literal, expression, precedence, scoping, evaluation-order, error and resource-limit rules are those stated by the referenced grammar and Semantic Core;
- localized executable aliases are exactly those listed by the grammar specification;
- parser acceptance is not evidence of backend support; each backend must declare its supported subset in conformance metadata.

Reserved words without parser productions remain reserved, not implicitly implemented. The grammar document is authoritative for exact EBNF, tokenization and precedence; this document does not duplicate it with a second grammar that could drift.

### Frozen versus experimental

| Area | v1.0 status |
|---|---|
| Implemented grammar and Semantic Core v1 | stable |
| Reaper Typed Registry v1 descriptor API | stable as a library contract; not first-class aggregate syntax |
| Plan IR v1 | stable, defined in section 4 |
| Parser-level struct/enum/trait/impl declarations | experimental / not accepted unless a later grammar says otherwise |
| Ownership/borrow checking, HIR/MIR lowering and full typed effects | experimental |
| Native aggregate lowering and direct ELF/PE/Mach-O emission | not part of the v1.0 guarantee |
| Hardware execution, MMIO, DMA, IRQ entry and privilege transitions | delegated contracts only; never implied by source syntax |

A feature becomes stable only after its grammar/semantic contract, positive and negative fixtures, deterministic outputs, diagnostics and backend support declaration land together.

## 3. Target and execution model

The Reaper policy language and Plan IR are target-descriptive, not target-executing. A plan must name its target and ABI contract when a downstream artifact depends on them.

The ecosystem's initial low-level qualification target is `x86_64`, `LP64`, little-endian, `ELF64`, System V AMD64 function-call convention (`sysv64`), freestanding, with `no_alloc` enabled. DAK's `DABI64` is a distinct OS/kernel ABI and must not be silently called `sysv64`. A target declaration must choose one exact ABI.

For a freestanding x86_64 kernel profile, the downstream compiler must disable the SysV red zone (`-mno-red-zone`) and must not assume a hosted C runtime, process loader, allocator or OS service. This is a target/toolchain constraint, not a claim that Reaper emits such objects today.

## 4. Reaper Plan IR v1

Plan IR is a versioned interchange representation for policies and execution plans. It is separate from `reaper.ir.v1`, which is the existing target-neutral basic-block IR. Plan IR is not bytecode and is not an authorization token.

### 4.1 Module shape

A plan contains:

- `schema`: exactly `reaper.plan-ir/v1`;
- `plan_id`: stable lowercase identifier;
- `plan_version`: SemVer;
- `target`: architecture, triple, ABI, pointer width, byte order, memory model and allocator policy;
- `compatibility`: required language/Plan IR versions and versioned contract IDs;
- `nodes`: named policy/check/operation/artifact/handoff nodes with dependencies, state history, requested capabilities, effects and resource budgets.

Node IDs are unique within a plan. Dependencies refer to node IDs in the same plan; self-dependencies and duplicate edges are invalid. The graph must be acyclic. A stable topological order uses lexicographically sorted node IDs as the tie-breaker for every ready frontier.

### 4.2 Lifecycle

The allowed states are `declared`, `validated`, `admitted`, `running`, `succeeded`, `failed`, `blocked` and `cancelled`.

Allowed transitions:

- `declared -> validated | blocked`
- `validated -> admitted | blocked`
- `admitted -> running | blocked | cancelled`
- `running -> succeeded | failed | blocked | cancelled`

A history starts at `declared`, each adjacent pair must be an allowed transition, and the final history item equals the node's current state. v1.0 defines no implicit retry transition; retry is a new node/plan with explicit provenance.

### 4.3 Resource and capability rules

Resource budgets are non-negative integers. `allocator: "none"` requires `allocations: 0`. Nodes request capabilities explicitly; plans cannot grant them. Hardware effects such as `mmio`, `phys`, `port` and `dma` are annotations for downstream admission, never direct Reaper operations.

### 4.4 Canonicalization

Canonical Plan IR preserves semantic array order where order matters (notably state history), sorts node records by ID, sorts set-valued arrays (dependencies, requirements, effects and contract IDs), and serializes object keys lexicographically. The canonical UTF-8 JSON representation ends in one LF. The same input must produce byte-identical canonical output and the same stable topological order.

### 4.5 Stable Plan IR diagnostics

| Code | Meaning |
|---|---|
| `RPR-PLAN-E001` | malformed plan or missing required field |
| `RPR-PLAN-E002` | duplicate or invalid node identity |
| `RPR-PLAN-E003` | missing, duplicate or self dependency |
| `RPR-PLAN-E004` | dependency cycle |
| `RPR-PLAN-E005` | invalid state or state transition |
| `RPR-PLAN-E006` | invalid target/ABI tuple |
| `RPR-PLAN-E007` | allocation requested under no-allocator profile |

Diagnostics are stable identifiers; prose may be clarified without changing the code's meaning.

## 5. Compatibility and versioning

- Toolchain packages use SemVer.
- This language profile is `reaper.language.v1`; its specification release is `1.0.0`.
- The plan interchange contract is `reaper.plan-ir/v1`; it is independently versioned from the source grammar and basic-block IR.
- Additive optional data may be introduced only when the schema explicitly permits it. Removing, reinterpreting or changing required fields requires a new schema version.
- Every RFC must state motivation, compatibility impact, migration path, implementation, positive/negative tests and rollback strategy.
- A target ABI change, object-format change or change in memory/address semantics is a contract change, not a patch release.

## 6. Conformance requirements

A release may be called **Plan-IR-v1 conformant** only when all valid and invalid Plan IR fixtures pass, diagnostic codes match, graph ordering and canonical bytes are deterministic, and the CI workflow is green.

The existing language seed suite remains a separate and narrower gate. It covers only its manifest corpus and must not be described as 100% whole-language coverage or full native backend parity.

## 7. Ecosystem integration

- **Pytyliki/KREMNIY:** consumes target, ABI, layout and capability requirements; validates address domains and hardware contracts; supplies hardware-facing object and binary inspection.
- **DAK:** enforces grants, kernel/driver capabilities, ABI and lifecycle policy. The plan is an input to admission, never a privilege grant.
- **Repository OS:** binds source revision, build profile, dependencies, package identity, artifact digest, provenance and compatibility contract into the repository/package lifecycle. It must distinguish engineering repositories from package/artifact repositories.
- All integrations pin exact contract versions and preserve deterministic failure codes and evidence references.

## 8. Known implementation boundaries at v1.0

This profile standardizes the Plan IR contract and its verifier/conformance corpus. It does not claim that every existing Reaper compiler backend consumes Plan IR, that the current parser has first-class policy syntax, or that Reaper emits x86_64 ELF objects. Those require separate implementation evidence and are intentionally not inferred from a passing Plan IR validation suite.
