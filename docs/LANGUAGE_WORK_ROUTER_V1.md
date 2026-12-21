# VHS Language Work Router v1

**Status:** normative cross-repository task-routing contract  
**Coordinator:** Reaper  
**Core language-federation scope:** Pytyliki, OPlague/OPL, VentuSample/VENTU, Reaper and Ynifed  
**Global repository scope:** all ten repositories mapped by [Repository–Language Symbiosis Standard v1](REPOSITORY_LANGUAGE_SYMBIOSIS_V1.md)  
**Machine-readable source:** [`.vhs/language-work-router.v1.json`](../.vhs/language-work-router.v1.json)  
**Schema:** [`vhs.language-work-router.v1.schema.json`](../schemas/vhs.language-work-router.v1.schema.json)

## 1. Purpose

This router makes engineering work discoverable and consistently assignable without merging independent language grammars or moving code into a single repository. Every request is classified into three workstreams, then assigned to the repository that owns the canonical artifact being changed. For reciprocal repository/language enrichment across all ten connected repositories, apply the [Repository–Language Symbiosis Standard v1](REPOSITORY_LANGUAGE_SYMBIOSIS_V1.md); this router continues to define the narrower four-language federation and its existing ownership boundaries.

The four-language federation remains four independent language projects: Reaper, VENTU, Pytyliki and OPLAG. OPlague is the device/driver management and evidence workbench around OPL/OPLAG; its inspection languages remain declarative and cannot invoke arbitrary host writes. Ynifed is a supporting decision-context archive, not a fifth executable language.

## 2. The three workstreams

| Workstream | What belongs here | Typical artifacts |
|---|---|---|
| **Language Engineering** | The language itself: grammar, lexer, parser, semantics, type/effect rules, AST/IR, compiler, runtime, toolchain, IDE and conformance | language specs, parsers, compiler passes, VM/runtime, syntax tests |
| **Hardware & Native Engineering** | Processor, ISA/SIMD, memory, ABI, native host mechanisms, target-specific execution and performance evidence | native primitives, hardware IR, ABI contracts, bounded benchmarks, host services |
| **Domain & Integration Engineering** | Product behavior and specialist workflows: audio, device evidence, decision archives, application policy, adapters and orchestration | OPL inspection rules, Ventu DSP/rendering, Reaper app logic, Ynifed snapshots |

A task has exactly one **primary** workstream. Secondary workstreams are recorded only when a real contract or artifact crosses that boundary. This keeps ownership clear without blocking legitimate collaboration.

## 3. Canonical repository and language ownership

| Repository | Language surface | Primary responsibility | Hard boundary |
|---|---|---|---|
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Pytyliki, Iron Syntax, PFL, System Array | Native systems mechanisms, CPU/SIMD, memory, ABI, bounded hardware/host operations | The C11 core and partial language surfaces do not prove a complete Pytyliki compiler or physical hardware backend |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | OPL `.opl`; separate OPLAG `.oplag` track | Windows device inventory, driver/package evidence, guarded PnP lifecycle and Driver Store transactions | Keep OPL/OPLAG declarative and distinct; all writes pass through the dedicated transaction service, exact target, explicit approval, backup, verification and audit |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | VENTU `.vnt`; Ventu Audio Script `.vas` | Audio-domain semantics, DSP and deterministic offline rendering | Keep the existing C++20/C11 DSP implementation until a Pytyliki replacement passes parity; no real-time device-driver claims |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Reaper `.rpr` | Canonical general-purpose language, compiler semantics, product policy and cross-domain orchestration | Native hardware mechanisms are delegated to Pytyliki through versioned contracts; compiler maturity is evidence-gated |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | Reaper source-level contracts plus a Python host-I/O compatibility adapter | Decision snapshots, alternatives, lifecycle, temporal graph, audit and durable archive | Not a separate language/runtime and not a hardware implementation target |

Path anchors in the JSON registry are navigation hints, not exclusive directory ownership. Classify each file by its actual semantic responsibility; shared roots such as `src/` or `docs/` may contain more than one workstream. Do not move or mass-rename files just to mirror the three labels.

## 4. Automatic routing

### Generic request: «улучшить железо»

When the request is exactly or broadly “improve hardware” and no narrower domain is specified, select:

- **Primary repository:** `Ivan-VHS/Pytyliki`
- **Primary language/target:** Pytyliki
- **Primary workstream:** Hardware & Native Engineering
- **Contract/orchestration support:** Reaper

Then narrow by the actual target:

| Actual task | Primary owner | Supporting boundary |
|---|---|---|
| CPU, ISA, SIMD, topology, memory, allocator, ABI, native benchmarks | Pytyliki | Reaper for policy/contracts |
| OS kernel, boot, firmware, kernel-driver development or low-level device integration | DAK is the OS target; Pytyliki owns bounded native mechanisms | Reaper owns system/application policy; Windows user-mode PnP and Driver Store management routes to OPlague |
| Device inventory, driver metadata, INF/UDRV/PE inspection and hardware-ID evidence | OPlague / OPL or OPLAG by artifact | Pytyliki for bounded generic native parsers; Reaper for cross-project policy |
| Windows user-mode device enable/disable/restart and guarded Driver Store staging/install/update/removal | OPlague | Reaper for shared policy; Pytyliki for bounded native mechanisms where required |
| Offline audio DSP, audio graph and render numerical behavior | VentuSample / VENTU by artifact | Pytyliki only for generic primitives after explicit ABI and parity evidence |
| Decision record, alternatives, rationale, temporal links and audit context | Ynifed | Reaper owns workflow semantics |

The phrase «улучшить железо» does **not** route device/driver inspection to a mutating tool, audio rendering to a hardware driver, or a decision archive to a native implementation language. A broad hardware request starts in Pytyliki; a specifically named Windows user-mode PnP/Driver Store management task is routed to OPlague.

### Language-specific requests

- Reaper grammar/compiler/IR/runtime → Reaper.
- Pytyliki, Iron, PFL or System Array frontend/native mechanism → Pytyliki.
- OPL `.opl` or OPLAG `.oplag` syntax/manifest → OPlague; keep the two source surfaces separate.
- VENTU `.vnt` or Ventu Audio Script `.vas` → VentuSample; keep the two source surfaces and their maturity levels distinct.
- Ynifed snapshots, lifecycle, temporal relations or archive behavior → Ynifed; Reaper remains the contract/workflow language.

## 5. C + GitHub Languages bridge

Every pull request that changes executable source follows the [C + GitHub Language Bridge v1](C_GITHUB_LANGUAGE_BRIDGE_V1.md):

- Include a meaningful, tested C implementation anchor in a changed `.c` file. Preserve the C standard declared by the target repository.
- Select one primary language from the artifact owner's language profile and canonical workstream. For Reaper general product logic this remains Reaper; for generic native mechanisms this remains Pytyliki; specialist repositories retain their declared language/domain owners.
- Add only supporting languages required by the actual implementation, test, adapter or build boundary.
- Query GitHub's repository Languages API for the current Linguist inventory. Use byte counts as a stack inventory only; never use them to override source ownership or infer compiler/runtime support.
- Record the task kind, repository, primary workstream, primary language and complete selected-language set in exactly one `.vhs/tasks/<task-id>.json` manifest per code PR.
- Documentation, schema, configuration and static-data-only work does not receive a dummy C file and is exempt from the code manifest requirement.

C is a mandatory implementation anchor, not a replacement for Reaper semantics, Pytyliki native-language ownership or any specialist domain's canonical source language.

## 6. Selection and execution protocol

1. Read this registry, the [Repository–Language Symbiosis Standard v1](REPOSITORY_LANGUAGE_SYMBIOSIS_V1.md), the target repository's `AGENTS.md`, `.vhs/language-profile.v1.json`, local `.vhs/workstream-map.v1.json`, feature matrix, source and tests. Validate the local map against its mirrored `.vhs/workstream-map.v1.schema.json`.
2. Identify the canonical artifact being changed. A filename extension or matching keyword is only a clue, never sufficient proof of ownership.
3. Select one primary workstream and one primary repository. Name supporting repositories only when a concrete interface requires them.
4. Check current maturity. A proposal, schema, catalog, parser, fake backend or contract is not automatically an executable language feature or physical hardware support.
5. Preserve language independence and single-owner-per-module rules. Reuse must pass through an explicit, versioned source/IR/ABI/data contract with ownership, effects, budgets and conformance evidence.
6. Keep hardware discovery and package inspection non-mutating by default. OPlague may orchestrate only its documented Windows user-mode PnP/Driver Store transactions through exact-target plans, expiring typed approval, an already elevated session, native request validation, backups, post-state verification and audit. Kernel/firmware writes, MMIO, DMA and other privileged mechanisms require separate capability design and recovery evidence.
7. Preserve existing domain-owned implementations until replacement behavior, numerical results, malformed-input cases, resource bounds and compatibility pass their gates.
8. If the selected artifact remains genuinely ambiguous after inspection, ask one focused question rather than modifying multiple repositories speculatively.
9. Report the chosen language/repository, primary and supporting workstreams, changed files and exact checks actually run.

## 7. Non-negotiable boundaries

- Reaper coordinates; it does not absorb all domain implementations.
- Pytyliki owns generic native mechanisms; it does not silently absorb Ventu's audio-domain algorithms.
- OPlague owns Windows user-mode device/Driver Store management as well as evidence inspection. OPL/OPLAG validation remains declarative and cannot itself install, load or mutate drivers/devices; a metadata match is not compatibility certification.
- VentuSample remains an offline audio product. No DAW, VST/AU host, live device driver or background capture is implied.
- Ynifed remains a decision-context archive. Python is its documented host-I/O compatibility adapter; Reaper contracts are not evidence of a native Ynifed runtime.
- DAK remains the OS/kernel/boot/device integration target when a task actually changes OS behavior; this routing contract does not move DAK ownership into the language repositories.

## 8. Acceptance

A routing change is complete only when the central router and all five local workstream maps validate against their schemas, all five repository `AGENTS.md` files reference the same authority and local map, the four-language federation remains intact, and each selected implementation is verified with the owning repository's tests. This initial change installs the routing contract and repository instructions; it does not claim that missing compilers, adapters or hardware backends have been implemented.
