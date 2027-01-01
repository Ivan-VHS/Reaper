# VHS Language Fabric v1

**System:** VHS Language Fabric (VLF)  
**Application:** VHS Foundry  
**Canonical control language:** Reaper  
**Native mechanism and host language:** Pytyliki  
**Status:** architecture and versioned contracts introduced; Pytyliki now provides a bounded parallel batch host slice. Full foreign-language coverage and persistent always-on service supervision are not implemented.

> **Migration direction (15 December 2026):** first-party product logic is converging on its owning internal language. Existing Python, C/C++, Rust, JavaScript/TypeScript and shell implementations are migration sources, not permanent default owners of product behavior. They remain temporarily where required for compiler bootstrap, platform ABI, third-party dependencies or parity testing. Retire a source only after the internal implementation is executable, integrated and passes differential and target-level verification. The repository-by-repository scope and baseline are governed by [Internal Language Migration v1](INTERNAL_LANGUAGE_MIGRATION_V1.md) and [.vhs/internal-language-migration.v1.json](../.vhs/internal-language-migration.v1.json). This does not merge Reaper, Pytyliki, VENTU or OPL/OPLAG grammars.

## 1. Purpose

VLF gives every Ivan-VHS repository one language identity, one module contract, one interchange representation, one capability model and one route to execution. VHS Foundry is the shared local-first application for discovering language packs, importing source, inspecting toolchains, checking adapter compatibility, building cross-language projects and launching only verified execution plans.

The objective is not to replace every grammar with Reaper syntax. It is to remove incompatible project boundaries: each module declares what language it is, what adapter understands it, which semantic contract applies, what it may do and what evidence makes execution admissible.

**One contract, two canonical ecosystem languages, an open adapter ecosystem.**

## 2. The unification rule

| Layer | Canonical owner | Meaning |
|---|---|---|
| Product behavior, policies, workflows, application semantics | Reaper | One canonical language for ecosystem-level behavior |
| Native mechanisms, bounded runtime services, process/resource boundary, target-specific operations | Pytyliki | One canonical language for native implementation |
| Cross-language representation | VHS-IR v1 | Typed interchange graph, not a replacement source language |
| Cross-module call boundary | VHS Module Call v1 | Versioned values, ownership, effects, errors and ABI mapping |
| Repository identity | `.vhs/language-profile.v1.json` | Declares each repository's ownership and preserved legacy surfaces |
| Foreign language execution | Verified VLF adapter | A language is executable only when its frontend, semantics, backend and conformance evidence are present |

A repository cannot silently select a third language for new general product logic. A domain-specific native implementation already established in a repository may remain as a declared, isolated exception until a verified migration exists. Existing C/C++/Python/JavaScript support tools are compatibility/bootstrap material where the repository's own agreement says so; a manifest does not make them production-ready.

## 2.1 Five canonical language tracks

The five product-level language identities are defined by the [VHS Language Work Router v1.1](LANGUAGE_WORK_ROUTER_V1.md). This catalog is deliberately separate from the four-project compiler/interchange federation below: a catalog entry identifies ownership and design intent; it does not claim that a parser, runtime or backend is shipped.

| Language | Canonical identity | Repository | Current implementation boundary |
|---|---|---|---|
| **Pytyliki** | Low-level systems language | Pytyliki | Native C11 core and bounded structural hardware syntax exist; complete language semantics, typed lowering and physical backend remain incomplete |
| **Oplag** | Cloud-oriented language | OPlague | OPLAG .oplag v1 compiles static platform declarations to JSON; no live cloud provider, network control plane or deployment backend |
| **Ventu** | Syntax-oriented language | VentuSample | VENTU .vnt is specified as a typed audio-graph language; its parser/runtime are not shipped |
| **Reaper** | General-purpose systems language | Reaper | Bounded reference parser and bytecode VM exist; native AOT and some semantic/tooling parity remain partial |
| **Ynifed** | Decision-context language | Ynifed | Archive/domain model and host CLI exist; no dedicated Ynifed grammar/parser/runtime is shipped |

### Separate companion and inspection surfaces

- OPlague's **OPL (.opl)** is a read-only inspection DSL. It is not **Oplag (.oplag)**, the cloud-oriented language track.
- VentuSample's **Ventu Audio Script (.vas)** is a bounded offline-DSP companion DSL. It is not the VENTU **.vnt** grammar. Sonic Language is descriptive metadata, not an executable parser.
- Iron Syntax and PFL are Pytyliki-owned syntax/API surfaces, not extra general-purpose language tracks.
- Reaper .rpr source contracts stored in Ynifed remain Reaper artifacts. Their static checks do not establish execution by a Reaper parser/runtime or by Ynifed.

The four-project federation below continues to describe the current compiler/interchange edges and their evidence maturity. It is not a count of every language identity in the broader work catalog.
## 3. Repository ownership map

| Repository | Reaper owns | Pytyliki owns | Preservation boundary |
|---|---|---|---|
| DAK | Application behavior, service policy, contracts, session and system orchestration | Boot, kernel, memory, processor, devices, drivers and native mechanisms | Keep legacy/bootstrap code until parity and retirement gates pass |
| Reaper | Language semantics, compiler policy, IR, applications and tool orchestration | Native primitives, ABI and bounded host mechanisms | Do not claim full native runtime or self-hosting before evidence |
| Pytyliki | Shared language semantics and requests made to native services | Native host, hardware inspection, bounded compute and verified adapters | C11 is bootstrap/compatibility until the Pytyliki toolchain replaces it |
| OPlague | Inspection policy, package rules, evidence workflows and user-facing orchestration | Bounded native parsing and OS-facing read-only mechanisms | Do not turn inspection into driver installation or device mutation |
| VentuSample | Project, preset, genre and offline-render orchestration | Native DSP and bounded numerical kernels | Existing C++20 DSP remains an explicit domain-owned surface until parity-gated migration |
| Kaskad | Mathematical and symbolic semantics, research workflow and record contracts | Exact bounded computation and independent verification substrate | Mathematical notation, proofs and research claims remain authoritative source material |

The four-language compiler federation remains independent: Reaper, VENTU, Pytyliki and OPLAG keep their own grammars and maturity gates. **Ynifed is a supporting decision-context repository, not a fifth executable language**; Reaper owns its source-level workflow contracts while Ynifed owns durable snapshots and the documented host-I/O adapter.

Cross-repository task selection is governed by the [VHS Language Work Router v1](LANGUAGE_WORK_ROUTER_V1.md) and its machine-readable registry (`.vhs/language-work-router.v1.json`). It divides work into Language Engineering, Hardware & Native Engineering, and Domain & Integration Engineering without relocating or merging language implementations. A broad request to “улучшить железо” defaults to Pytyliki for native implementation; DAK remains the OS target where kernel/boot/device integration is required, and OPlague remains an inspection-only evidence workbench.

Kaskad's notation is not rewritten as code. VentuSample's current C++20 DSP is not deleted or disguised as Pytyliki. DAK hardware operations remain behind Pytyliki and OS capability boundaries. OPlague stays read-only by default.

## 4. What VHS Foundry does

Foundry is organized as six cooperating subsystems:

1. **Language Intake** — imports a language-pack descriptor, grammar references, source mappings, toolchain requirements, license/provenance and conformance fixtures. Intake never executes imported code.
2. **Language Registry** — records language identity, aliases, extensions, versions, ABI families, adapter state and exact maturity level. Extension matches are hints, not proof of language identity.
3. **Adapter Studio** — installs or develops adapters implementing frontend, semantic bridge, lowering, runtime binding, diagnostics, source maps and tests. Untrusted native plugins are never loaded.
4. **Polyglot Workspace** — discovers project modules, infers no semantics from file names, resolves declared dependencies and builds a deterministic module graph.
5. **VHS-IR Bridge** — lowers supported source constructs into a typed, source-mapped, effect-aware interchange graph. Unsupported constructs remain explicit opaque boundaries or fail compilation; they are never approximated silently.
6. **Execution Supervisor** — resolves an installed backend, checks signatures and versions, validates capabilities and budgets, prepares an isolated execution plan, obtains user consent and records evidence.

### Intake states

`unclassified → catalogued → profiled → parsed → semantically_checked → lowered → compiled → sandboxed → conformance_verified`

These states are separate. A language being catalogued does not mean its parser exists. Parsing does not mean type/effect checking exists. Lowering does not mean a backend exists. A backend being installed does not mean an adapter is verified.

## 5. VHS-IR v1

VHS-IR is the shared interchange model between language frontends and verified backends. It is not a promise that every language can be reduced to one smaller language without changing its meaning.

The v1 model contains:

- **Module** — stable module identity, source language and language version.
- **SourceMap** — original source identity, byte spans, generated-origin links and diagnostic locations.
- **Type** — primitive, aggregate, reference, function, result/option, opaque foreign and target-specific types.
- **Value** — typed SSA-like value with stable identity and definition location.
- **Block** — ordered instructions and one explicit terminator.
- **Instruction** — constant, arithmetic, cast, call, branch, memory operation, aggregate access, exception/result operation and opaque foreign operation.
- **EffectSet** — declared filesystem, process, network, clock, environment, device, memory-mutation and unsafe effects.
- **Ownership** — borrowed, owned, shared-read, transferred or target-defined ownership.
- **TargetProfile** — architecture, ABI, feature set, calling convention and alignment requirements.
- **Budget** — maximum source bytes, memory, steps, recursion, child processes and wall time.

Each instruction has an explicit type, source provenance and effect set. Every block has a single terminator. The verifier rejects inconsistent types, missing definitions, invalid control-flow edges, undeclared effects, unsafe ownership transitions, ABI mismatches and over-budget plans.

Language-specific semantics that do not fit VHS-IR v1 must use a versioned opaque operation with a declared adapter and runtime. They cannot be silently lowered to a similar-looking opcode. Integer width/overflow, floating-point mode, exception behavior, evaluation order, concurrency and memory model must survive translation or the translation must be rejected.

## 6. VHS Module Call v1

The neutral call envelope is:

`[contract_id, abi_version, function_id, argument_types, arguments, result_type, ownership, effects, capability_token, budget]`

The contract defines:
- exact type tags and byte layouts;
- caller/callee ownership and lifetime;
- error/result mapping and exception translation;
- calling convention and alignment;
- effect and capability requirements;
- cancellation, timeout and bounded resource accounting;
- version negotiation and compatibility rules.

For native x86-64 calls the mapping may use the existing DABI64 contract. Other targets require a separately versioned ABI mapping. No adapter may reinterpret a pointer, object layout or exception across an ABI boundary without an explicit conversion.

## 7. Language-pack and adapter contract

A language pack must provide a stable language ID, version, source extensions, source encoding, grammar or parser identity, semantic model, evaluation/error rules, effects, toolchain detection, conformance fixtures and provenance.

An adapter must provide:
- a bounded frontend or external compiler/interpreter binding;
- explicit supported and unsupported language features;
- source-map and diagnostic translation;
- semantic bridge and VHS-IR lowering, or an explicit data-only/opaque mode;
- runtime/backend discovery and version policy;
- sandbox requirements and capabilities;
- resource limits and deterministic conformance results;
- source, license, checksum and signature/provenance.

An adapter is `verified` only after positive, negative, malformed-input, boundary, differential, ABI and sandbox tests pass. A manifest alone is not an adapter.

## 8. Execution model and security

The default is **inspect**. No imported source, project manifest, package or adapter runs during scanning or ingestion.

The fabric distinguishes two execution paths:

1. **External-process run:** an operator explicitly selects a locally installed toolchain/runtime and a source or test target. The host resolves the executable identity and version, obtains explicit consent, and launches a structured argument vector through a qualified isolated supervisor with bounded filesystem access, environment, time, memory and output. This path does not require a VLF adapter because the selected native toolchain owns interpretation/compilation.
2. **Integrated foreign-language execution:** semantic import, lowering to VHS-IR, cross-language calls or in-process adapter execution require a verified adapter, compatible runtime/ABI, conformance evidence, explicit consent, granted capabilities and valid budgets.

`external_run = selected(toolchain) ∧ resolved(executable_identity) ∧ qualified(supervisor) ∧ explicit(consent) ∧ valid(budgets)`

`integrated_execution = verified(adapter) ∧ compatible(runtime) ∧ explicit(consent) ∧ granted(capabilities) ∧ valid(budgets)`

Default policy:
- network: denied;
- filesystem: workspace-only;
- environment: allowlisted;
- child processes: denied by default; a separate external-process run is admitted only for an explicitly selected executable through a qualified supervisor, while adapters receive only their declared process capabilities;
- native library loading: signed or explicitly trusted adapter only;
- device and privileged operations: separate user confirmation and host capability;
- package installation and automatic toolchain download: disabled by default;
- unknown language or feature: keep unclassified for semantic import/lowering and integrated execution; allow only a separately selected external-process run when an exact installed toolchain and qualified supervisor are available.

The supervisor must never concatenate an untrusted command string and pass it to a shell. It must use a verified executable identity and structured argument vector, record the working directory and inherited environment, apply resource limits and preserve exit status, stdout, stderr and cancellation.

## 9. Initial language catalogue

The registry starts with Reaper and Pytyliki as canonical profiles and includes language identities for C, C++20, Rust, Python, JavaScript, TypeScript, Go, Java, C#, Swift, Kotlin, Zig, Lua, Ruby, PHP, Fortran, Julia, Haskell, OCaml, Erlang, Elixir, Dart, Scala, Bash, PowerShell, SQL and WebAssembly.

This is a **catalogue**, not a claim that each parser, compiler or runtime adapter is present. Every foreign language remains `adapter_required` for semantic import, VHS-IR lowering, cross-language calls and in-process adapter execution until its adapter passes verification. That requirement does not block a separate run through an explicitly selected, installed native toolchain. The registry is open: a new language can be added by a versioned pack without changing the core ABI.

## 10. Current implementation boundary

This change introduces the VLF registry, JSON Schemas, six repository profiles and a Reaper-authored VHS Foundry application foundation. It does **not** add a universal parser, compiler, WASM runtime, sandbox, process supervisor or native GUI. Reaper's documented native compile pipeline currently covers a limited straight-line source subset; Pytyliki's language frontend and execution semantics remain incomplete. The Foundry application is therefore a specified application foundation, not a production polyglot runner.

No foreign language is automatically launched or treated as integrated by default. The current Foundry contract still does not implement a production process supervisor or universal polyglot runner. The next implementation slice is the Pytyliki host supervisor and Reaper adapter vertical slice, then one external language adapter with complete conformance evidence. The project must not advertise "runs every language" until the corresponding runners, adapters and backends have actually passed their gates.

## 11. Acceptance gates

A release may claim a language is executable only when:
1. its language pack validates against the published schema;
2. the adapter is signed/trusted and its supported subset is explicit;
3. parser, type/effect checks and source maps pass conformance;
4. lowering preserves semantics or rejects unsupported constructs;
5. backend/runtime and ABI versions are resolved exactly;
6. negative, malformed and boundary tests pass;
7. sandbox escape, capability and budget tests pass;
8. reproducible execution evidence is attached to the exact source and adapter hashes.

A release may claim ecosystem integration only when each repository profile validates, cross-repository contracts agree on the same VLF version, and the actual application backend is built and tested.

## 12. Versioned source of truth

- Registry: `language-fabric/v1/ecosystem.v1.json` + `language-fabric/v1/ecosystem.schema.json`
- Repository profile schema: `language-fabric/v1/repository-profile.schema.json`
- Language pack schema: `language-fabric/v1/language-pack.schema.json`
- Adapter schema: `language-fabric/v1/adapter.schema.json`
- Toolchain catalogue/schema: `language-fabric/v1/toolchains.v1.json` + `language-fabric/v1/toolchains.schema.json`
- Polyglot project schema: `language-fabric/v1/project.schema.json`
- Typed interchange schema: `language-fabric/v1/ir.schema.json`
- Cross-module call schema: `language-fabric/v1/module-call.schema.json`
- Native host contract: `language-fabric/v1/host-contract.v1.json` + `language-fabric/v1/host-contract.schema.json`
- Foundry application: `applications/vhs_foundry/`

All consuming repositories reference this canonical source. They must not copy and independently redefine the registry.
