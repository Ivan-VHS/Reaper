# Adaptive Distillation and Domain Ownership Standard (ADP) v1

**Status:** normative ecosystem policy  
**Policy owner:** Reaper  
**Federation-manifest owner:** Ynifed  
**Applies to:** the ten repositories listed in the ownership registry  
**Machine-readable registry:** [`.vhs/adaptive-distillation-ownership.v1.json`](../.vhs/adaptive-distillation-ownership.v1.json)  
**Schema:** [`schemas/adaptive-distillation-ownership.v1.schema.json`](../schemas/adaptive-distillation-ownership.v1.schema.json)

## 1. Intent

ADP makes cross-repository learning possible without turning the ecosystem into one oversized repository, one shared runtime, or a dense dependency mesh.

The operating principle is **domain monopoly with federated cooperation**:

- Each domain has exactly one canonical repository that owns its meaning, normative contract, source implementation and compatibility decisions.
- Other repositories may consume a published, versioned interface or evidence artifact. They do not become co-owners of the producer's domain.
- A useful idea may be distilled, adapted and reimplemented locally. Copying peer source files, schemas, runtime modules or directory trees is not the default integration method.
- The default relationship between two repositories is **no dependency**. A relationship exists only when a named producer, consumer, artifact, version, effect and verification method are recorded.

"Monopoly" here means exclusive responsibility for a defined domain artifact. It does not mean that one repository controls the entire ecosystem. The point is to prevent competing sources of truth, duplicated engines and blurred responsibilities.

## 2. Authority is deliberately split

There are three different authorities; they must not be collapsed into one:

1. **Reaper owns this cross-project policy** and the general Reaper language/router semantics. It arbitrates routing and policy conflicts but does not own peer product domains.
2. **Each domain repository owns its own product semantics and implementation.** Reaper cannot redefine Kaskad mathematics, Duck OS kernel behavior, Kungen curriculum, or any other peer domain.
3. **Ynifed owns YNI federation-manifest semantics and the declared repository-edge ledger.** YNI describes explicit relationships; it does not execute peer code, merge source trees or perform GitHub writes.

SAM owns automated fleet merge execution as a separate, narrow operational authority. That does not make SAM the owner of every repository's release or CI policy.

## 3. Non-negotiable rules

### 3.1 One canonical owner per domain artifact

Every public contract, language grammar, canonical schema, product algorithm, domain catalogue and state machine has one owning repository. The owner maintains its normative definition, implementation, version history, conformance fixtures and deprecation policy.

A consumer may maintain:
- a client adapter;
- a pinned copy of a published schema for local validation;
- compatibility fixtures and generated code, when regeneration points to the producer's source;
- a mapping from the producer's contract into its own domain model.

A consumer may not:
- publish a competing canonical version of the producer's contract;
- silently fork or patch the producer's implementation;
- copy the producer's module tree into its own source tree;
- expose the producer's internal types as its own public API without an explicit adapter;
- claim that a planned or contract-only edge is a runtime dependency.

### 3.2 Contracts before connections

Every permitted cross-repository flow records at least:
- producer and consumer repository IDs;
- one named artifact or capability;
- immutable interface/schema ID and version;
- transport (release package, published API, CLI result, or immutable evidence file);
- allowed effects and prohibited effects;
- input bounds, ownership/lifetime and failure semantics where applicable;
- compatibility policy and evidence required to accept an update.

No undocumented import, shared mutable state, shared database ownership, hidden network call or implicit runtime dependency is permitted.

### 3.3 Default-deny topology

No all-to-all repository mesh is created. An absent edge means **no contract and no permission to depend**. A useful pattern learned from another project does not itself create an integration edge.

The current six-member YNI manifest and its thirty directed non-self pairs remain unchanged by this ADP v1 adoption. This policy catalogue covers ten domains, but it does not silently expand YNI's graph. Adding a YNI member or edge requires a separately versioned Reaper policy decision and a corresponding Ynifed manifest change.

Kungen remains outside the YNI runtime federation by default. Its martial-arts curriculum and school governance do not acquire software-runtime dependencies merely because it belongs to the same owner's project portfolio.

### 3.4 Adapt, do not transplant

For every proposed adoption:
1. identify the donor's actual working mechanism and the problem it solves;
2. name the receiving repository and the local requirement it satisfies;
3. check language, lifecycle, ABI, data, security, licensing and performance compatibility;
4. adapt locally behind the receiver's public boundary;
5. preserve provenance and producer version;
6. add local tests for behavior and contract compatibility;
7. reject the transfer when its maintenance cost, overlap or semantic drift exceeds its value.

A rejection is a valid outcome and must not be treated as unfinished integration.

### 3.5 Single-writer state

A repository may store a local projection or cache of peer data, but only the owning repository can authoritatively mutate the source-of-truth record. Cross-project writes require an explicit command/API owned by the producer, with authorization, idempotency and audit behavior. No project writes directly into another project's database or private working files.

### 3.6 No cargo-cult directories

A root directory is justified only by a real local owner, local content and a local lifecycle. Do not create empty or generic mirrors of `federation/`, `integrations/`, `automation/`, `mora/`, `neural-system/`, `math/`, `modules/` or other peer structures merely to make repository trees look alike.

- `federation/`: local producer/consumer contracts and local manifest fixtures only; the canonical graph and YNI semantics belong to Ynifed.
- `integrations/`: thin adapters owned by the receiving repository; never a second implementation of the producer.
- `automation/`: repository-local domain automation; fleet GitHub merge automation belongs to SAM.
- `mora/`: only adapters or panels for the canonical Duck OS/MORA desktop; no competing shell, compositor or desktop-session source.
- `schemas/`: schemas for contracts owned locally, plus clearly pinned consumer fixtures; no shadow canonical schema.
- `math/`: local mathematics only; Kaskad owns the K3 research system and its claims.
- `design-system/`: local product identity and components, not a copied global design system unless a named versioned contract exists.

Existing directories are not deleted merely because a name is shared. Audit their contents first, identify live ownership and consumers, then submit any removal or migration as a separate tested change.

### 3.7 No central product monolith

The policy coordinator does not become a universal runtime, plugin host, shared database, dependency container or repository of copied peer modules. Each repository retains its own build, release, security and test lifecycle. The shared layer is the contract and routing policy, not one merged implementation.

## 4. Canonical domain ownership

| Repository | Sole domain authority | Explicitly not its domain |
|---|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Reaper language syntax/semantics, compiler/runtime/toolchain, general language policy and this ecosystem's cross-project routing standard | Peer DSL grammars, OS kernel, audio DSP, hardware inventory, math claims, martial-arts doctrine, fleet merge execution |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Bounded native systems mechanisms, processor/ISA/SIMD facts, memory/ABI primitives and reproducible host measurements | Driver inventory/package verdicts, OS kernel policy, audio-domain DSP, general language semantics |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device inventory, hardware-ID evidence, driver-package/signature metadata, OPL/OPLAG inspection workflows | Installing/loading/modifying drivers, firmware changes, general CPU benchmarking, kernel ownership |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | All audio-domain implementation: sample generation/chopping, DSP, sequencing, arrangement, audio routing, offline render and sample-pack contracts | General-purpose compiler, generic hardware inventory, OS kernel or cross-repository merge control |
| [Duck OS repository](https://github.com/Ivan-VHS/DAK) | Duck OS boot/kernel/platform services, native OS contracts, device lifecycle, and the canonical MORA desktop/session shell | General-purpose language semantics, generic benchmark engine, driver-package inspection, audio product modules |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | K3 mathematical definitions, notation, axioms, claims, proof records, counterexamples and scientific conclusions | General-purpose proof compiler, OS/runtime, generic developer tooling as the research source of truth |
| [MEMENTO](https://github.com/Ivan-VHS/MEMENTO) | RIFT task/memo/alert contracts, attention-workspace lifecycle, deterministic projections, local persistence, recovery and undo | Inter-repository topology, fleet merge operations, general engineering-decision archive |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | YNI manifest grammar/validation, repository identities and directed-edge declarations, typed federation contracts, read-only reachability traces, and ecosystem engineering-decision records | Peer source trees, peer domain implementations, network/GitHub mutation, general-purpose language runtime, task/reminder lifecycle |
| [SAM](https://github.com/Ivan-VHS/SAM) | Automated GitHub pull-request eligibility, speculative merge-queue planning and fleet auto-merge requests | General project CI, immediate/bypass merges, language semantics, domain code ownership |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | KUNGEN school identity, Okinawan New-School Shotokan doctrine, THE QUIET FORM, curriculum, technical/methodical standards, assessment and school-specific safety/sport rules | General software platform, programming-language/toolchain, OS, audio or hardware product modules |

### 4.1 Collision arbitration

When two repositories appear to own the same concept, the following boundaries apply:

- **Processor capability and benchmark evidence:** Pytyliki. **Device/driver package facts:** OPlague. **Kernel/device lifecycle:** Duck OS.
- **General-purpose language semantics:** Reaper. **Specialist language/domain rules:** the repository listed as their owner in this table. Reaper may provide syntax/runtime support without owning the domain meaning.
- **Audio, DSP, sample and arrangement behavior:** VentuSample only. Other repositories must not grow parallel audio modules.
- **K3 mathematics and the truth status of claims:** Kaskad. Compiler output and finite computation are supporting evidence, not proof.
- **Operational tasks, memos and alerts:** MEMENTO. **Architecture/federation decisions and repository-edge history:** Ynifed.
- **Cross-repository routing policy:** Reaper. **YNI edge manifest:** Ynifed. **GitHub fleet auto-merge side effects:** SAM.
- **MORA shell/session/compositor:** Duck OS. Other projects may contribute an adapter or panel, not a second desktop shell.
- **Karate doctrine and methods:** Kungen. Other projects may help publish materials, but may not become a second curriculum or technical authority.

If an ownership row must change, update this standard and registry in the same reviewed change as the producer/consumer contract and affected local boundary documents. No ownership transfer is implied by code appearing in another repository.

## 5. Permitted integration lanes

The registry contains the initial allowed lanes. The lanes are intentionally sparse:

- Reaper supplies language/runtime, work-routing policy and shared typed orchestration/capability-admission contracts; it does not absorb peer product code or implement peer domain engines.
- VentuSample may provide the versioned `RPR-FED-005 / ventusample.audio` backend contract to Reaper for bounded offline audio workflows. Reaper owns orchestration/admission; VentuSample alone owns audio algorithms, DSP graphs, rendering, presets and audio state. The binding is specified with a narrow existing-tested path, not evidence of full runtime parity. The Reaper Content Foundry renderer is not an alternate route and remains removed.
- Pytyliki may supply bounded native primitives to Duck OS and, after parity evidence, to VentuSample or OPlague through explicit interfaces.
- OPlague may supply read-only device/package evidence to Duck OS; it never controls device lifecycle.
- Kaskad may use Reaper workflow support and separately attributable finite-computation evidence; neither becomes a mathematical source of truth.
- MEMENTO may run its documented Reaper reference examples; RIFT remains MEMENTO-owned.
- Ynifed records and validates declared relationships but does not execute those relationships.
- SAM consumes its Reaper policy contract and is the only automated fleet merge controller.
- Kungen has no software-runtime dependency by default.

These lanes do not authorize direct imports. An interface must be separately published, pinned and tested before a consumer implementation depends on it.

## 6. Evidence and change procedure

Before accepting any cross-project contribution, the PR must include:
1. source repository and exact source revision;
2. local requirement and the reason the receiving owner accepted it;
3. contract/schema version and ownership;
4. adaptation notes (what changed and what was intentionally not imported);
5. local positive, negative, malformed-input and boundary tests appropriate to the behavior;
6. compatibility, license, security and resource-bound review;
7. rollback/deprecation plan for a breaking contract.

For documentation-only adoption, validate links, registry JSON/schema consistency, repository IDs, owner uniqueness and local boundary wording. Do not claim test/build verification for commands that were not run.

## 7. Enforcement and exceptions

- Every non-trivial task names exactly one primary repository and one primary workstream.
- Cross-project secondary owners are listed only for explicit versioned interfaces.
- Unlisted repository pairs are isolated by default.
- A feature request that belongs to another owner is routed, not cloned.
- A local adapter may transform a peer contract but cannot redefine it.
- Exceptions require a short Architecture Decision Record naming the reason, duration, owner and exit/removal condition.
- Security, licensing, safety or compatibility uncertainty blocks adoption until resolved.

## 8. Adoption status

This v1 policy catalogues ten repositories and their intended authority boundaries. It does not claim that all existing directories, modules or dependencies have already passed a complete code-level audit. Existing overlap is recorded as review debt; removals and source migrations require separate, evidence-backed PRs.

The policy does not expand the YNI six-repository manifest or its thirty directed pairs. It establishes the domain ownership rules used to decide whether any future edge is justified.
