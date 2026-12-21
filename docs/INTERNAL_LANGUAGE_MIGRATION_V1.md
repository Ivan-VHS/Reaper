# Internal Language Migration v1

**Status:** migration target and execution policy; repository conversion is staged and not yet complete  
**Effective date:** 15 December 2026  
**Coordinator:** Reaper  
**Machine-readable registry:** ../.vhs/internal-language-migration.v1.json  
**Related contracts:** VHS Language Fabric v1, Four-Language Federation v1, Language Work Router v1

## 1. Decision

The final-state direction for the Ivan-VHS ecosystem is **internal-language-first implementation**:

- New first-party product behavior MUST be authored in the internal language owned by that domain.
- Existing first-party product logic implemented in external languages MUST be migrated to its internal owner in reviewable, parity-gated slices.
- External-language implementations are transitional compatibility/bootstrap surfaces, not the long-term source of product behavior.
- A migration is complete only when the internal implementation is executable on its declared target, is used by the product/build path, and passes the same positive, negative, boundary, determinism and integration corpus as the implementation it replaces.
- Merely adding an internal-language specification, adapter declaration, example, parser, syntax checker or duplicate implementation does not count as migration.

This direction supersedes any interpretation of earlier language-fabric text that would make an external-language product implementation permanent by default. It does **not** merge the internal languages into one grammar: ownership remains domain-specific.

## 2. Internal language ownership

| Internal language | Canonical responsibility | Migration destination |
|---|---|---|
| **Reaper** | Product/application logic, domain policy, workflow orchestration, typed contracts, general algorithms | Python/Go/JavaScript/TypeScript/Ruby-style product logic and host-independent orchestration |
| **Pytyliki** | Native mechanisms, CPU/ISA/SIMD, memory, allocators, ABI, bounded host/device operations | C/C++/Rust implementations of native mechanisms, after the Pytyliki frontend/backend and runtime support the required semantics |
| **VENTU** | Audio-domain source, musical timebase, DSP graphs, sample processing and offline rendering | C/C++/Python implementations of audio-domain behavior, after VENTU execution and renderer parity |
| **OPL / OPLAG** | Declarative inspection, platform, device, driver-package and DLL metadata contracts | External declarative configuration and policy descriptions where OPL/OPLAG owns the domain; not arbitrary executable host logic |
| **Owner-specific record/formal formats** | Durable records, mathematical notation and domain evidence | Preserve as data or authoritative research source where they are not general-purpose executable code; route executable logic to Reaper/Pytyliki |

The four compiler projects remain independent. Reaper coordinates but MUST NOT absorb audio DSP, native hardware primitives or OPL/OPLAG declarative semantics into its grammar. Pytyliki owns reusable native mechanisms; each product repository retains ownership of its own product-specific implementation and ABI.

## 3. Repository migration map

| Repository | Internal target | External source families in scope | Required ownership split |
|---|---|---|---|
| **Reaper** | Reaper + Pytyliki | Python application/runtime code and scripts; JavaScript/TypeScript utilities; C17 compiler/bootstrap mechanisms | Reaper source owns language, apps, policies and orchestration. Pytyliki owns bounded native mechanisms and ABI. Keep only the smallest verified bootstrap/backend boundary needed to build the languages. |
| **Pytyliki** | Pytyliki + Reaper | Python workbench/tools; C11 core and native adapters; Rust/JavaScript utilities | Reaper owns product and workflow policy. Pytyliki owns native CPU/memory/ABI/host mechanisms. C11 remains bootstrap only until Pytyliki can build and verify the replacement. |
| **DAK** | Reaper + Pytyliki | Python services/tools; C/C++ kernel, boot, desktop and native support; JavaScript/TypeScript and shell automation | Reaper owns system/application policy and orchestration. Pytyliki owns target-specific native mechanisms. DAK retains OS-specific contracts, boot protocol, drivers and ABI integration. |
| **VentuSample** | Reaper + VENTU + Pytyliki | Python orchestration/tools; C/C++ DSP, render and audio application logic | Reaper owns project/preset/workflow logic; VENTU owns audio-domain semantics and DSP; Pytyliki owns only reusable generic native primitives. |
| **OPlague** | Reaper + OPL/OPLAG + Pytyliki | Python and Rust application/policy/parser code; C and JavaScript utilities | Reaper owns inspection policy and evidence workflows; OPL/OPLAG own declarations; Pytyliki owns bounded native parsing and OS-facing mechanisms. Preserve read-only defaults and all approval gates. |
| **Kaskad** | Reaper + Pytyliki | Python/JavaScript/shell calculators, validators and support tools | Reaper owns research workflow and typed claim records; Pytyliki owns bounded exact computation. Mathematical definitions, proofs, citations and notation remain authoritative research material and are not rewritten as program code. |
| **Ynifed** | Reaper + Pytyliki | Python host/domain modules, C native helpers, shell automation | Reaper owns executable decision/workflow contracts; Pytyliki owns bounded native host and storage mechanisms. Ynifed remains a supporting decision-context repository, not a new general-purpose language/runtime. |
| **MEMENTO** | Reaper + Pytyliki | Python launcher, C/C++ native support and JavaScript utilities | Reaper owns RIFT domain/lifecycle/persistence policy; Pytyliki owns bounded native host mechanisms. Preserve serialized record compatibility and local-first semantics. |
| **SAM** | Reaper + Pytyliki | Python, Rust, C and JavaScript policy/graph/tooling code | Reaper owns merge eligibility, deterministic graph and orchestration logic; Pytyliki owns bounded native mechanisms. GitHub remains an external service boundary; never bypass its branch protection or required checks. |
| **Kungen** | Reaper + Pytyliki | Python/JavaScript build, validation and support tools | Reaper/Pytyliki replace executable support logic where useful; documentation, kata text, images and source citations remain content, not code. |

The table assigns migration ownership; it does not claim that the target language already supports every required runtime, UI, filesystem, network, audio or hardware operation.

## 4. What counts as an external implementation

Every executable source file must be classified into exactly one current role:

1. **Product logic** — user-visible behavior, application rules, algorithms, policy and workflows. Migrate to the internal domain language.
2. **Native mechanism** — target-specific CPU, memory, device, DSP-kernel or ABI work. Migrate to Pytyliki or VENTU according to ownership.
3. **Language bootstrap/toolchain** — lexer, parser, compiler, assembler, linker, VM or code generator that is required to build the internal language itself. Keep only as a temporary bootstrap where self-hosting or an internal backend is not yet proven; create a replacement milestone.
4. **Platform boundary** — OS entry points, calling-convention shims, interrupt/boot glue, foreign SDK calls and hardware-specific bindings. Shrink to a narrow adapter and give it a versioned internal-language contract.
5. **Test and verification harness** — retain during migration for differential testing; migrate canonical tests to internal test formats as those runners become reliable. Do not retire the old corpus before parity.
6. **Build/CI glue** — declarative workflow and build configuration may remain in their native formats; executable decision logic inside scripts is migration scope.
7. **Third-party/vendor/generated** — preserve upstream source, license, provenance and generator ownership. Do not translate, fork or edit these solely to satisfy language uniformity.

Files such as Markdown, LaTeX, BibTeX, JSON data, YAML workflow declarations, HTML/CSS assets, linker scripts, binary artifacts and generated assembly are not automatically product logic just because they are not written in an internal language.

## 5. Mandatory migration gates

A source module can move from external to internal only after all applicable gates pass:

- **Ownership:** one canonical internal-language owner and no duplicate product implementation.
- **Semantic inventory:** public API, data shapes, ordering, numeric width/overflow/rounding, errors, effects, concurrency, resource limits and side effects are recorded.
- **Contract:** versioned input/output, ABI, serialization, target and capability contracts exist.
- **Implementation:** the internal source runs through a supported compiler/runtime/backend on the real target path. Syntax acceptance alone is insufficient.
- **Differential evidence:** old and new implementations are run against identical golden vectors, property tests, malformed inputs, boundary cases and deterministic replay cases.
- **Integration:** the product/build path actually calls the internal implementation; the external copy is not still authoritative.
- **Operational proof:** required UI, filesystem, network, audio, device, boot or hardware paths are tested on their declared target. A fake backend is labelled as fake.
- **Retirement:** only after parity and integration pass may the external implementation be removed. Preserve provenance, migration notes and rollback path.

No migration may weaken security policy, remove a validation layer, widen a privilege grant, change an ABI silently, reduce integer/address/counter capacity, or replace exact arithmetic with lossy numeric behavior.

## 6. Execution waves

**Wave 0 — complete inventory and ownership.** Enumerate executable files in all accessible repositories, record their language, role, owner, call sites, tests, build targets and target internal language. An extension inventory is only a discovery aid; every candidate needs semantic classification.

**Wave 1 — product logic and policy.** Port host-independent algorithms, decision logic, domain policies, validators and orchestration into Reaper, VENTU or OPL/OPLAG. Keep the external implementation as a differential oracle until parity.

**Wave 2 — native mechanisms.** Port generic native code to Pytyliki and audio-specific kernels to VENTU. Establish fixed-width types, ownership, effects, address spaces, SIMD/ISA lowering, resource bounds and ABI evidence before moving target code.

**Wave 3 — runtime and host boundaries.** Replace Python/JS host services with internal-language runtime calls and narrow Pytyliki adapters. Implement filesystem/process/thread/UI/audio/device capabilities explicitly; no ambient I/O or implicit host privileges.

**Wave 4 — compiler and bootstrap reduction.** Move compiler, test and development tooling into the languages they serve as self-hosted paths become real. Keep only the minimal trusted bootstrap needed to build from a clean checkout.

**Wave 5 — retirement and convergence.** Remove external product implementations and unnecessary dependencies only after production call sites, release builds and CI use the internal replacement. Verify clean builds from source and publish a repository-by-repository retirement receipt.

Within each wave, execute repository-owned modules in small PRs. Do not perform blind mass-renames or source-text substitutions.

## 7. Current baseline and known limitations

The 15 December 2026 recursive tree inventory covered the 10 repositories accessible to the connected GitHub account. Selected extension counts are:

| Source family | Files |
|---|---:|
| Python | 1,473 |
| C and headers | 1,117 |
| C++ and headers | 221 |
| Rust | 24 |
| JavaScript/TypeScript family | 149 |
| Shell/PowerShell/batch family | 61 |

These are **extension-level discovery counts**, not production-code counts. They include tests, CI helpers, bootstrap code, samples and compatibility modules. Other source families also exist and must be classified in Wave 0.

Important known maturity boundaries:

- Reaper has a working VM and a bounded native scalar compiler path, but its C17 AOT backend is not a complete replacement for every runtime construct or host capability.
- Pytyliki has an implemented C11 native core and partial language surfaces; this does not yet establish a complete self-hosted native compiler.
- VENTU has an existing C++20/C11 renderer/DSP implementation; its .vnt frontend and full execution path are not yet complete.
- OPL/OPLAG are declarative inspection/configuration languages; they are not general-purpose replacements for arbitrary Python/Rust UI or service code.
- DAK's existing .rpr kernel/service policies are useful source-of-truth candidates, not proof that every native kernel operation is implemented in Reaper.
- Ynifed's .rpr contracts do not make it a fifth executable language. Kaskad's proofs and mathematics remain research source, not migration candidates.

These limitations define the order of work; they do not weaken the final internal-language-first target.

## 8. Completion rule

The ecosystem migration is complete only when every in-scope first-party executable source file is either:

- implemented in its repository's declared internal language; or
- recorded as a narrowly scoped bootstrap/platform/third-party/generated exception with an owner, reason, dependency, removal gate and review date.

A list of planned migrations, extension changes, duplicated .rpr files or passing syntax checks is not completion evidence. Each repository must publish a machine-readable migration receipt with the source commit, migrated modules, retired modules, target toolchain versions and exact verification results.
