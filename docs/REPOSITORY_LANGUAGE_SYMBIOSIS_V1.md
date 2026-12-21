# Repository–Language Symbiosis Standard v1

**Status:** normative cross-repository engineering standard  
**Coordinator:** Reaper  
**Applies to:** all ten currently connected Ivan-VHS repositories  
**Machine-readable map:** [`.vhs/repository-language-symbiosis.v1.json`](../.vhs/repository-language-symbiosis.v1.json)  
**Related routing contract:** [VHS Language Work Router v1](LANGUAGE_WORK_ROUTER_V1.md)

## 1. Core rule

Every repository and its owned language surface must strengthen one another in both directions:

1. **Repository → language:** identify the repository's real domain capabilities, invariants, data models and workflows; promote stable, reusable parts into native language types, modules, standard-library functions, compiler intrinsics or typed host interfaces.
2. **Language → repository:** use the language's own types, functions, compiler, runtime, diagnostics, tests and tools to implement and improve the repository's real product behavior.
3. **Same-task language evolution:** when a task exposes a missing language feature that blocks a sound implementation, improve the language during that task, add conformance tests, then use the new feature to implement the repository change. Do not leave the language gap as an unrelated future phase.
4. **No ceremonial changes:** do not add arbitrary syntax or touch a compiler merely to claim that every task changed the language. If the repository's language already expresses the task safely and clearly, use it and record the verified evidence.

The goal is reciprocal capability, not one universal language and not a mechanical copy of every repository feature into every language.

## 2. What counts as a repository language

A repository may own one or more of:
- an executable programming language or DSL;
- a declarative manifest/query language;
- a typed schema or record contract;
- a formal mathematical notation;
- a stable domain vocabulary and structured catalog.

Do not invent a runtime language for a documentation/research repository merely to satisfy terminology. For a non-executable domain language, strengthen its canonical grammar, terminology, schemas, validation and authoring tools while preserving the domain's source of truth.

## 3. Reciprocal implementation protocol

For each non-trivial task:

1. Read the target repository's `AGENTS.md`, architecture, language specifications, capability/status matrices, source, examples and tests. Confirm the real implementation state before claiming support.
2. Name the repository-owned functions that are relevant to the task and the language-owned features already available.
3. Build a small capability mapping: repository function → language API/type/construct, and language feature → concrete repository behavior.
4. Select the canonical owner for each artifact. Reuse another repository's working design only after checking purpose, compatibility, safety, licensing, tests and ownership; distill and adapt it rather than copying it wholesale.
5. If the language lacks a required feature, implement the smallest complete vertical slice: specification, parser/type/semantic/IR/runtime or backend support as applicable, diagnostics, positive and negative conformance fixtures, and a real use in the repository.
6. Prefer the repository's own language for its implementation, tests, tooling and internal commands wherever the required feature is executable. Use C/C++ or another native bootstrap only for the minimum compiler/runtime substrate that cannot yet be expressed by the language; keep the bootstrap boundary explicit and reduce it when self-hosting evidence permits.
7. Wire the new capability into the repository's real entry points: CLI, build, tests, applications, APIs, data flow or documentation as appropriate. A standalone demo or syntax-only parser is not product integration.
8. Verify both directions: language tests prove the feature; repository tests prove the real workflow uses it and preserves existing behavior.
9. Record exact commands, outputs, maturity and remaining limits. Never report a planned API, parsed syntax, contract, mock backend or source-level declaration as executable runtime support.

## 4. Cross-repository transfer rules

- Preserve one canonical owner for each domain algorithm, data contract and public interface.
- Transfer stable interfaces through versioned source, IR, ABI, schema or data contracts with explicit ownership, effects, failure behavior, resource bounds and compatibility policy.
- Keep independent language grammars independent. Interoperability is through adapters and contracts, not by merging language syntax.
- Use adaptive distillation: inspect the donor's real implementation, retain only the useful principle or function, adapt names and structure to the receiving repository, and add receiver-side tests.
- Do not duplicate a library just because another repository has a related feature. Shared capabilities need an explicit owner and compatibility tests.
- Keep safety/effect boundaries intact. Read-only inspection is not a write capability; a type or declared effect does not itself grant host privileges.
- Preserve domain-specific numerical, archival, hardware, UI, serialization and authorial invariants.

## 5. Repository-by-repository reciprocal map

| Repository | Repository capabilities that should enrich its language or domain model | Language capabilities that should strengthen the repository | Ownership boundary |
|---|---|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Cross-project policies, typed contracts, orchestration workflows, diagnostics and compiler/toolchain requirements become reusable Reaper libraries and language constructs. | Reaper should implement its own CLI, project automation, policy evaluation, adapters, test orchestration and internal developer tools wherever supported; missing compiler/runtime features are developed alongside their first real use. | Canonical general-purpose language and coordination owner; do not absorb another repository's domain algorithms or generic native mechanisms. |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | CPU/ISA/SIMD, topology, memory, allocator, ABI, native diagnostics and bounded host mechanisms inform Pytyliki, Iron, PFL and System Array types and intrinsics. | Use the native systems-language surfaces for hardware tools, ABI probes, diagnostics, conformance runners and bounded native services; build real typed frontends and execution paths instead of catalog-only features. | Generic native/hardware owner. Privileged, MMIO, DMA and firmware effects remain separately capability-gated; partial language surfaces must stay labelled partial. |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Device inventory, hardware IDs, INF/PE/SYS/package metadata and evidence provenance enrich OPL `.opl` read-only queries and OPLAG `.oplag` manifests. | Use OPL/OPLAG to express inspection filters, comparisons, evidence cases and validated manifests; wire execution to the bounded read-only workbench, not arbitrary host commands. | Keep OPL and OPLAG distinct. Language declarations do not install, unload, execute or mutate drivers/devices. |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Sample packs, slicing, source metadata, audio graphs, DSP chains, modulation, automation and deterministic offline rendering enrich VENTU `.vnt` and `.vas`. | Use the audio language surfaces for generator recipes, sample processing, graph construction, presets, offline rendering and pack validation; connect language programs to the actual DSP/render pipeline. | VentuSample owns audio-domain algorithms and remains the audio repository. Preserve parity gates before replacing existing C++/C DSP; no implied live driver or DAW host. |
| [DAK](https://github.com/Ivan-VHS/DAK) | Boot stages, memory maps, kernel contracts, syscall/driver boundaries, package and service lifecycle, MORA shell behavior and target profiles enrich Reaper system contracts and typed test programs. | Use Reaper for system policy, service/package manifests, command tools and test orchestration when the pinned runtime supports them; use native C/assembly for the kernel, ABI and early boot substrate. | DAK owns the Duck OS, kernel, boot and OS integration target. Host UI or policy contracts are not proof of kernel enforcement. Do not add new Python product logic; migrate existing compatibility tools only with parity evidence. |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | K3 positional notation, exact finite arithmetic, canonical forms, reference vectors, claim records and proof obligations enrich typed Reaper/Pytyliki calculators and validators. | Use Reaper for reproducible research workflows, indexing, record validation and report assembly; use Pytyliki for bounded exact/native numeric kernels. Keep K3 as the mathematical domain language. | Mathematics and proofs remain authoritative. A computed result or finite experiment is not a proof; never change a theorem or claim as a side effect of tooling work. |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | Peer topology, typed contracts, temporal relations, evidence maturity, reachability and bounded database invariants enrich YNI `.yni`, YNQ `.ynq` and Reaper-side NQL workflows. | Use YNI/YNQ for local manifest, graph and query validation; use Reaper for catalogue, contract and decision workflows when runtime evidence exists; bind archive operations to explicit tested adapters. | YNI/YNQ remain bounded declarative/domain languages, not general-purpose code or unrestricted host I/O. Peer repositories retain their own implementation ownership. |
| [MEMENTO](https://github.com/Ivan-VHS/MEMENTO) | RIFT sticker schemas, lifecycle transitions, deterministic projections, Capsule persistence, snapshots, undo and outbox contracts enrich typed Reaper contracts and native C11 APIs. | Use the language/tooling to validate schemas, generate or check transition fixtures, assemble deterministic projections and exercise persistence/recovery contracts; use the native API for the actual bounded storage behavior. | Preserve local-first behavior, explicit `now_ms`, versioned records and complete undo snapshots. Do not claim a full Reaper runtime or remote delivery where only source contracts/local models exist. |
| [SAM](https://github.com/Ivan-VHS/SAM) | Merge eligibility, CI/review gates, speculative queue planning, dependency graphs, idempotency and audit invariants enrich the canonical Reaper policy and adapter contracts. | Reaper owns the readable policy; the existing language adapters implement it with parity tests. Use Go/Rust/TypeScript for their owned planning primitives and SQL for persistence constraints; retain only the documented GitHub side-effect adapter. | One policy, many tested adapters—not competing controllers. Malbolge remains archival/educational. Never bypass human approval, repository rules or GitHub's auto-merge gate. |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Canonical terminology, technique records, kata/bunkai relationships, combination structures, progression and safety/admission criteria enrich a typed, versioned teaching catalogue and validation schemas. | Use Reaper/Pytyliki tools for terminology checks, catalogue integrity, sequence consistency, cross-reference validation and reproducible publishing; let structured source data drive the textbook and teaching materials. | Kungen's domain language is a method vocabulary and structured curriculum, not a new general-purpose programming language. Preserve the school's authored methodology and distinguish documented tradition, authorial synthesis and experiment. |

## 6. Completion gates

A task using this standard is complete only when the applicable gates pass:

- **Domain fidelity:** the repository's canonical behavior, terminology and ownership are preserved.
- **Language fidelity:** the feature is specified and implemented at the claimed layer; parser acceptance alone is not execution.
- **Reciprocity:** the repository's actual workflow consumes the language feature, and the language exposes a stable, tested representation of the relevant domain capability.
- **Compatibility:** public formats, IDs, ABI, serialized data and existing behavior remain compatible or have an explicit versioned migration.
- **Conformance:** positive, negative, malformed-input, boundary and deterministic replay tests exist as relevant.
- **Evidence:** owning-repository checks are run and reported exactly; unexecuted checks are not claimed.
- **No scope inflation:** a task does not create unrelated syntax, duplicate domain engines or widen privileges to satisfy a symmetry slogan.

The standard is an implementation rule, not evidence that every mapped integration already exists. Each capability becomes implemented only after its owning repository's code and tests demonstrate it.
