# VHS Language Work Router v1.1

**Status:** normative cross-repository work-selection contract  
**Coordinator:** Reaper  
**Canonical language tracks:** Pytyliki, Oplag, Ventu, Reaper and Ynifed  
**Workstreams:** Language Engineering · Hardware & Native Engineering · Domain & Integration Engineering  
**Machine-readable registry:** [`.vhs/language-work-router.v1.json`](../.vhs/language-work-router.v1.json)  
**Registry schema:** [`vhs.language-work-router.v1.schema.json`](../schemas/vhs.language-work-router.v1.schema.json)  
**Local repository map:** [`.vhs/workstream-map.v1.json`](../.vhs/workstream-map.v1.json)  
**Local map schema:** [`.vhs/workstream-map.v1.schema.json`](../.vhs/workstream-map.v1.schema.json)

## 1. Purpose and governing model

This router separates engineering work by the kind of artifact being changed, then selects the language and repository that canonically own that artifact. It is an ownership and decision contract, not a language merger, universal compiler, build system or autonomous background service.

The ecosystem uses **five canonical language tracks** with different identities:

- **Pytyliki** — low-level systems language.
- **Oplag** — cloud-oriented language.
- **Ventu** — syntax-oriented language.
- **Reaper** — general-purpose systems and orchestration language.
- **Ynifed** — decision-context language.

The existing four-project compiler/interchange federation remains an implementation subset. It tracks Reaper, VENTU, Pytyliki and OPLAG interfaces; it does not remove Ynifed from the five-track work catalog, nor does it claim that all five have independent executable frontends today.

A language's intended identity and its shipped implementation maturity are separate facts. The registry records both. A conceptual role never upgrades an absent parser, runtime, cloud adapter or native backend to implemented status.

## 2. The three workstreams

Every non-trivial task receives exactly **one primary workstream**. A secondary workstream is included only when a concrete artifact crosses an owned interface.

| Workstream | Owns | Typical output |
|---|---|---|
| **Language Engineering** | Language identity, syntax, grammar, lexer, parser, diagnostics, AST, type/effect semantics, IR, compiler, runtime, toolchain, IDE/LSP and conformance | Versioned language specification, parser/compiler stage, typed IR, runtime feature, conformance corpus |
| **Hardware & Native Engineering** | CPU, ISA/SIMD, memory, allocator, ABI, target-specific mechanisms, native host services, hardware measurement and bounded device integration | Native primitive, target profile, ABI contract, bounded benchmark, hardware IR and capability evidence |
| **Domain & Integration Engineering** | Domain semantics, applications, workflows, cloud/resource models, audio processing, device evidence, decision archives, integration and orchestration | Domain model, product workflow, adapter contract, archive format, offline render path, evidence report |

### Classification rule

Classify by the **semantic responsibility of the change**, not by the folder where the file happens to live:

| Repository | Language surface | Primary responsibility | Hard boundary |
|---|---|---|---|
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Pytyliki, Iron Syntax, PFL, System Array | Native systems mechanisms, CPU/SIMD, memory, ABI, bounded hardware/host operations | The C11 core and partial language surfaces do not prove a complete Pytyliki compiler or physical hardware backend |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | OPL `.opl`; separate OPLAG `.oplag` track | Device/driver/package evidence, reviewed transaction plans, Windows driver install/update and exact PnP device lifecycle | Keep OPL and OPLAG distinct; all host changes go through the managed executor with independent evidence, elevation and operator confirmation |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | VENTU `.vnt`; Ventu Audio Script `.vas` | Audio-domain semantics, DSP and deterministic offline rendering | Keep the existing C++20/C11 DSP implementation until a Pytyliki replacement passes parity; no real-time device-driver claims |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Reaper `.rpr` | Canonical general-purpose language, compiler semantics, product policy and cross-domain orchestration | Native hardware mechanisms are delegated to Pytyliki through versioned contracts; compiler maturity is evidence-gated |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | Reaper source-level contracts plus a Python host-I/O compatibility adapter | Decision snapshots, alternatives, lifecycle, temporal graph, audit and durable archive | Not a separate language/runtime and not a hardware implementation target |

Shared roots such as `src/`, `docs/`, `tests/` and `tools/` are not exclusive ownership zones. The local maps contain navigation hints; they do not authorize mass file moves or artificial directory replication.

## 3. Five canonical language tracks and actual maturity

| Language | Identity | Canonical repository | Current implementation evidence | Next blocking gap |
|---|---|---|---|---|
| **Pytyliki** | Low-level systems | [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Native C11 core and C ABI; bounded structural hardware syntax surfaces. Full semantic compiler, typed lowering and physical hardware backend remain incomplete. | Complete the parsed-source → typed Hardware IR semantic path with ownership, address spaces, effects and target constraints. |
| **Oplag** | Cloud-oriented | [OPlague](https://github.com/Ivan-VHS/OPlague) | OPLAG `.oplag` v1 has a bounded lexer/parser and deterministic static JSON manifest compiler for declared platform resources. No live provider API, network control plane or deployment backend is shipped. | Specify provider-neutral cloud resources, service topology, dependencies, identity and policy as versioned data before considering an execution adapter. |
| **Ventu** | Syntax-oriented | [VentuSample](https://github.com/Ivan-VHS/VentuSample) | VENTU `.vnt` audio-graph profile is specified, but lexer/parser/runtime are not shipped. The repository also has a separate bounded VAS `.vas` DSL and an existing offline renderer. | Implement the `.vnt` lexer, parser, source spans, AST and graph type checker before claiming an executable frontend. |
| **Reaper** | General-purpose systems | [Reaper](https://github.com/Ivan-VHS/Reaper) | Bounded reference lexer/parser and bytecode VM are implemented; native C17 AOT and parts of semantic/tooling parity remain partial. | Unify the normative grammar, typed AST/IR, reference VM and native pipeline behind differential conformance. |
| **Ynifed** | Decision context | [Ynifed](https://github.com/Ivan-VHS/Ynifed) | Decision snapshots, temporal relations, audit and durable archive are implemented. A dedicated Ynifed grammar/parser/runtime is not shipped; current `.rpr` contracts are Reaper-owned and statically checked. | If an independent executable language is required, freeze its decision-context grammar and temporal semantics before adding a parser and typed model. |

### Related language surfaces — do not conflate them

| Surface | Repository | Identity and boundary |
|---|---|---|
| **OPL `.opl`** | OPlague | Separate read-only inspection DSL for device, driver-package, PE/DLL and configuration evidence. It is **not Oplag `.oplag`**. |
| **Ventu Audio Script `.vas`** | VentuSample | Bounded companion DSL for transactional offline DSP chains. It is **not the VENTU `.vnt` grammar**. |
| **Sonic Language** | VentuSample | Descriptive vocabulary/metadata only; no natural-language parser or implicit lowering to DSP commands. |
| **Iron Syntax** | Pytyliki | Bounded hardware-construct syntax surface owned by Pytyliki; not a separate general-purpose language or proof of hardware execution. |
| **PFL** | Pytyliki | Native typed dependency-graph API; its textual frontend is not shipped. |

These distinctions are normative. Similar names, adjacent repositories and shared file formats do not make two language surfaces interchangeable.

## 4. Deterministic routing precedence

Apply these rules in order:

1. **Exact artifact owner.** A known repository path, source artifact or public contract owner wins over a broad keyword.
2. **Explicit language.** An explicitly named language or language ID wins unless the requested operation violates its safety or ownership boundary.
3. **Specific domain.** Cloud resources route to Oplag; low-level CPU/memory/ISA mechanisms route to Pytyliki; Ventu syntax/audio-domain artifacts route to Ventu; read-only device/driver evidence routes to OPlague/OPL; decision history routes to Ynifed; Reaper grammar/compiler work routes to Reaper.
4. **Workstream.** Select the workstream from the semantic responsibility of the actual changed artifact.
5. **Generic fallback.** A broad «улучшить железо» request with no narrower qualifier defaults to Pytyliki for native implementation, with Reaper owning policy/contracts.
6. **Resolve only genuine ties.** If two owners remain equally plausible after source and contract inspection, ask one focused question. Do not modify several repositories speculatively.

An explicit name never bypasses a safety boundary. For example, mentioning Oplag does not authorize a cloud deployment that its static manifest compiler cannot perform; mentioning Pytyliki does not authorize MMIO or firmware writes.

## 5. Default route for «улучшить железо»

For the broad request **«улучшить железо»**, where no narrower subsystem or language is named:

- **Primary repository:** `Ivan-VHS/Pytyliki`
- **Primary language:** Pytyliki
- **Primary workstream:** Hardware & Native Engineering
- **Supporting repository:** Reaper for language contracts, policies and orchestration

Then refine from the concrete target:

| Actual target | Primary owner | Supporting boundary |
|---|---|---|
| CPU, ISA, SIMD, topology, memory, allocator, ABI, native benchmarks | Pytyliki | Reaper for policy/contracts |
| OS kernel, boot, device lifecycle or driver integration | DAK is the OS target; Pytyliki owns bounded native mechanisms | Reaper owns system/application policy and contracts |
| Device inventory, driver metadata, INF/UDRV/PE inspection, hardware-ID evidence and approved Windows lifecycle operations | OPlague / OPL or OPLAG by artifact | Pytyliki for bounded native parsers and native capability primitives; Reaper for admission policy and orchestration |
| Offline audio DSP, audio graph and render numerical behavior | VentuSample / VENTU by artifact | Pytyliki only for generic primitives after explicit ABI and parity evidence |
| Decision record, alternatives, rationale, temporal links and audit context | Ynifed | Reaper owns workflow semantics |

The phrase «улучшить железо» does **not** turn evidence collection into an implicit host mutation, audio rendering into a hardware driver, or a decision archive into a native implementation language. Approved device/driver lifecycle requests are routed to OPlague's managed operation boundary. A broad hardware request starts in Pytyliki and is refined from the concrete subsystem and repository evidence.

## 6. How repositories select the language stage to improve

When a task says **«улучшить язык»** without naming a specific feature, the repository must inspect the five-track catalog and the owning language's real implementation profile.

Use this ordered gap model:

`source contract → lexer → parser → AST/source map → semantics/types/effects → IR/lowering → backend/runtime → tooling → conformance`

For the requested capability:

1. Identify the canonical language track from the explicit name, source artifact and domain owner.
2. Read its normative specification, local language profile, feature matrix, implementation source and tests.
3. Find the earliest unimplemented stage that blocks the requested capability. Prefer a missing prerequisite over a downstream feature that cannot yet be verified.
4. If the request is general across all languages, compare verified blockers and dependency impact across the five tracks. Prioritize a blocker that unlocks required downstream work; do not choose by repository size, keyword frequency or personal preference.
5. Implement only the selected stage in its owning repository. Delegate only the explicit interface boundary to a supporting repository.
6. Add positive, negative, malformed-input, boundary and deterministic tests. Promote the maturity state only after those gates pass.
7. Report the chosen language, exact gap, why it is the next blocker, what was changed, what remains unimplemented and what checks actually passed.

Do not add syntax just to increase feature counts. Do not treat a grammar document, AST schema, parser, static manifest, fake backend or passing metadata validation as proof of executable behavior.

1. Read this registry, the target repository's `AGENTS.md`, `.vhs/language-profile.v1.json`, local `.vhs/workstream-map.v1.json`, feature matrix, source and tests. Validate the local map against its mirrored `.vhs/workstream-map.v1.schema.json`.
2. Identify the canonical artifact being changed. A filename extension or matching keyword is only a clue, never sufficient proof of ownership.
3. Select one primary workstream and one primary repository. Name supporting repositories only when a concrete interface requires them.
4. Check current maturity. A proposal, schema, catalog, parser, fake backend or contract is not automatically an executable language feature or physical hardware support.
5. Preserve language independence and single-owner-per-module rules. Reuse must pass through an explicit, versioned source/IR/ABI/data contract with ownership, effects, budgets and conformance evidence.
6. Keep discovery and evidence collection free of implicit side effects. Privileged host changes, physical writes, MMIO, DMA, firmware and driver mutation require separate capability design, authorization and recovery evidence.
7. Preserve existing domain-owned implementations until replacement behavior, numerical results, malformed-input cases, resource bounds and compatibility pass their gates.
8. If the selected artifact remains genuinely ambiguous after inspection, ask one focused question rather than modifying multiple repositories speculatively.
9. Report the chosen language/repository, primary and supporting workstreams, changed files and exact checks actually run.

| Repository | Language Engineering | Hardware & Native Engineering | Domain & Integration Engineering |
|---|---|---|---|
| Pytyliki | Pytyliki/Iron/PFL/System Array language surfaces | Primary: generic low-level mechanisms | Native workstation and native-facing services |
| OPlague | Oplag compiler and OPL inspection DSL | Read-only inventory and package evidence only | Primary: inspection workbench and evidence workflows |
| VentuSample | Ventu `.vnt` and separate VAS syntax | Audio-specific offline DSP; preserve C++20/C11 until parity | Primary: presets, graph behavior, generation and offline rendering |
| Reaper | Primary: Reaper grammar, semantics, compiler and runtime | Hardware-facing contracts and capability policy; delegate native mechanisms | Primary: general application policy and cross-domain orchestration |
| Ynifed | Proposed decision-context language specification; no standalone parser yet | Not an implementation target | Primary: snapshots, alternatives, temporal graph, archive and audit |

- Reaper coordinates; it does not absorb all domain implementations.
- Pytyliki owns generic native mechanisms; it does not silently absorb Ventu's audio-domain algorithms.
- OPlague is a managed device/driver workbench. OPL/OPLAG validation alone is not driver installation or compatibility certification; host changes require the executor's separate approval and recovery protocol.
- VentuSample remains an offline audio product. No DAW, VST/AU host, live device driver or background capture is implied.
- Ynifed remains a decision-context archive. Python is its documented host-I/O compatibility adapter; Reaper contracts are not evidence of a native Ynifed runtime.
- DAK remains the OS/kernel/boot/device integration target when a task actually changes OS behavior; this routing contract does not move DAK ownership into the language repositories.

## 8. Safety, maturity and preservation

- Hardware discovery and measurement are read-only by default.
- MMIO, DMA, firmware, privileged device access and physical writes require separate capability design, explicit authorization, target qualification and a recovery plan.
- OPlague remains read-only. OPL/OPLAG validation is not driver installation, payload execution or compatibility certification.
- Oplag v1 is static manifest generation, not cloud deployment or a live network service.
- VentuSample remains an offline audio product unless a separately designed and verified real-time subsystem exists.
- Ynifed's Python host adapter remains within the documented SQLite/filesystem/Git compatibility boundary.
- Existing domain-owned implementations stay in place until replacement behavior, numerical results, malformed inputs, resource limits and compatibility pass independent gates.
- A contract, schema, catalogue item or roadmap entry never changes a feature's maturity by itself.

## 9. Acceptance cases and CI

The machine-readable registry contains twelve canonical routing cases, including generic hardware, DAK OS integration, Oplag cloud work, Ventu syntax, Reaper compiler work, Ynifed language/archive work and the OPL inspection DSL. The Reaper test suite asserts that each case selects the expected language, repository and primary workstream.

Each repository also validates its local workstream map against the same mirrored JSON Schema. The central router and the five local maps must remain structurally compatible.

A routing contract is accepted when:
- the central registry validates against its JSON Schema;
- all five local maps validate against byte-identical copies of the local schema;
- all five AGENTS files point to the same router and local map;
- the five language identities and embedded-surface distinctions remain explicit;
- every canonical acceptance case has a unique and correct primary owner;
- no maturity or safety boundary is silently upgraded.

The router is consumed by repository instructions and CI. It does not itself run as a resident process, deploy code, access devices or automatically execute a language backend.
