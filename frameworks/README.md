# Reaper Framework Implementation Modules

**Public framework policy:** the only public top-level Jora framework families are Kapsul, ESTROMO, PZERO, Odin-Odin, HWGX and Zozo. This directory documents a retained set of lower-level Reaper implementation modules that are grouped beneath those six families; the names below are not additional selectable public frameworks.

The legacy Reaper-source modules remain in place for source compatibility and incremental migration. They continue to provide specialized contracts and helper operations, but public application discovery is governed by `frameworks/jora_final_six.rpr` and `frameworks/jora-final-six.v1.json`.


| Framework | Responsibility | Main capabilities |
|---|---|---|
| Lokaliza | Locale and language infrastructure | Locale negotiation, plural rules, catalog coverage/validation, regional fallback, message formatting and terminology |
| Sealise | Project blueprints and contracts | Project profiles, public contract compatibility, layering, migration planning and baseline validation |
| Blebby | Package and library infrastructure | Semantic versions, dependency closure, version selection, lock snapshots/diffs and provenance metadata |
| Centen | Fundamental resource primitives | Bounded ledgers, quotas, staged multi-resource transactions, usage policies and lexical regions |
| Kaso | Template and construction engine | Typed contexts, nested lookup, safe interpolation, conditionals, schema checks and bounded rendering |
| Shinnn | Architecture and structural graphs | DAG validation, dependency-first ordering, reachability, graph metrics, component boundaries and impact analysis |
| Porteo | Component integration and orchestration | Lifecycle transitions, dependency readiness, health reports, capability checks, event journals and restart policies |
| Portable Bortable | Target and ABI portability | Target profiles, ABI validation, capability matrices and memory-region layout validation |
| SWO | Engineering and release tooling | Workflow validation, quality gates, retry schedules, evidence tracking, waivers and release manifests |
| ScoHOPE | Application foundation | App profiles, typed configuration scopes, environment compatibility, service readiness and extension contracts |
| Silko | Inherited semantic context | Traceable memory fragments, evidence-aware context projection, deterministic resonance and ideal/reality separation |

## Original family entry points

- `frameworks/family.rpr`: exposes only the six final Jora family descriptors.
- `frameworks/legacy_family.v1.rpr`: retained ten-module import facade for migration-only compatibility.
- `stdlib/frameworks.rpr`: public six-family descriptor facade; it does not return executable module handles.
- `frameworks/smoke.rpr`: checks the six-family public facade and the retained lower-level module behavior; CI invokes it with the current reference runtime.
- `language/framework-adoption.v1.json`: traceability for all 666 API contracts in the existing registry and the current 22 language feature records.

## Next10 — second independent family

The second family is separately importable and leaves the original ten-framework API intact.

| Framework | Responsibility | Main capabilities |
|---|---|---|
| Flow123 | Workflow planning | Ordered stages, dependency validation and ready-stage selection |
| RepRep | Replication plans | Bounded repeats, unique keys and stable de-duplication |
| Beppo Grillo | Event routing | Ordered event streams, subscriptions and bounded delivery plans |
| Silican | Typed data contracts | Schema/record checks, type enforcement and field projection |
| So Sweetie | Result composition | Explicit success/failure values, fallback and error accumulation |
| Pacific Planet | Distributed policy | Topology checks, region-diverse replica selection and quorum decisions |
| JUI-fennemen | UI state | State-machine contracts and event-driven state reduction |
| HlopCHINSO | Bulk-data flow control | Contiguous chunk manifests and backpressure decisions |
| BARRE | API boundaries | Route validation, deterministic route lookup and quota admission |
| Treath | Cooperative concurrency policy | Task DAG checks and resource/isolation-bounded ready batches |

- `frameworks/family_next10.rpr`: exports all ten Next10 modules.
- `stdlib/next10.rpr`: application-facing facade for Next10.
- `frameworks/next10/manifest.v1.json`: machine-readable module and API inventory.
- `examples/next10_frameworks_smoke.rpr`: positive and negative Reaper-source contract checks.

Both families are policy/source modules. They do not introduce another runtime. Effects, process supervision, persistent stores, network transports, live UI rendering and thread creation remain explicit host-adapter or runtime responsibilities.

The 666-entry function registry is a catalogue of contracts, not a claim that every entry is implemented. The adoption map records the intended Reaper layer for each contract and preserves its current status. Compiler syntax, typed IR, ownership/effects, memory model, concurrency and native code generation require work in the language/compiler. Filesystem, process, network, clock, device and privileged operations require explicit host adapters and capabilities.

Package provenance metadata is not signature verification. Target/ABI validation does not perform cross-compilation. Resource ledgers are policy models, not a physical memory allocator. These boundaries remain explicit.

ДОМ remains the shared runtime owner. The framework family does not introduce a competing scheduler, resource manager or application lifecycle runtime.


## Banka domain frameworks

Fifteen Reaper-native Banka domain profiles remain available as internal subprofiles under [frameworks/banka](banka/README.md). Their legacy IDs are preserved for migration and every profile is assigned to one of the six final families by `framework_registry_legacy_ownership()`; they are not fifteen additional public frameworks.

## Final-family ownership mapping

| Final family | Retained implementation modules |
|---|---|
| Kapsul | Sealise, Blebby, Centen, Kaso |
| ESTROMO | Shinnn, Porteo |
| PZERO | SWO |
| Odin-Odin | `stdlib/neural_systems.rpr`, `stdlib/neural_contract.rpr`, Content Foundry neural routing and Kontexa provider integration |
| HWGX | Portable Bortable |
| Zozo | Lokaliza, ScoHOPE |

The existing ten-module facade remains a legacy compatibility surface. New application manifests must name only the six canonical IDs, and all new framework dependencies must resolve through the six-family catalogue.

The machine-readable framework manifest is version 2. Its `public_frameworks` list is the sole canonical public family list. The previous ten source trees are preserved for compatibility and implementation reuse; they are explicitly classified as internal modules and are no longer returned by the public family facade.

## Complete implementation ownership

The 60-entry `frameworks/portfolio.v1.json` is an implementation-module portfolio, not a public framework list. Every portfolio item now carries an `owner_framework_id`. This preserves the original language/runtime, DOM, framework and C17 operation-module identities while putting them under the six stable family IDs.

| Final family | Internal modules and ownership examples |
|---|---|
| **Kapsul** | Sealise, Blebby, Centen, Kaso; GalHero, Stacked Options, PerenosiMOST, MOST, Lejjy, Cellene; Uu, poooVERTY, Establish; CodexNo, Allocate Purpose, Collillioi, ALLLLL, Kloz, CO; Reaper language front-end, packaging, module/build and bootstrap subsystems |
| **ESTROMO** | Shinnn, Porteo; Call-and-Back, Shashio, Showel Fleppery CODE, LejjyFish; JLOM, JennyFlash, Jenny Flashing Boy; Aspdoi, CheeNow, Hub2, RippleCripple; workflow, VM lifecycle, state/event and scheduling subsystems |
| **PZERO** | SWO; Jellymeat, Holmosaptimu, Sentan, Somo; Correpse, Zabor, SupremeBoy, CrippleBO, Secator, PollATIA; Nonconcrete; governance, policy, provenance, validation and release-evidence profiles |
| **Odin-Odin** | `stdlib/neural_systems.rpr`, `stdlib/neural_contract.rpr`, Content Foundry neural modality routing, Kontexa provider integration and Banka NeuroC |
| **HWGX** | Portable Bortable, Oplos; Joint Baby, ASJIOP; hardware/ABI, native compiler backend and embedded-runtime subsystems; Krios-ASM, Volt-C and Structura |
| **Zozo** | Lokaliza, ScoHOPE; Blau, Vorke, Kolir; Vjinz, HumbleBumble; Civis, CivicText, NutriScript, ReWrite and Lingua; Studio, interface, accessibility and diagnostics surfaces |

The 39-record legacy foundation/governance/Banka source catalogue is also explicitly mapped: foundations are assigned to Kapsul/HWGX, governance records to PZERO/ESTROMO/Zozo/Kapsul by role, and Banka profiles to the owning hardware, orchestration, privacy, neural, language or application-experience family. The mapping is executable registry metadata, not an informal documentation-only convention.

RForge's former 20 experimental profiles are retained in `frameworks/rforge/legacy_all.v1.rpr` with a 20-entry ownership table. The current `frameworks/rforge/all.rpr` imports the final six-family catalog and exposes only six IDs. The 20 former C17 namespace names similarly resolve to their owner through compatibility aliases, while the C17 registry enumerates only six canonical descriptors.

Across all surfaces, old modules remain reusable implementation units; no legacy module/profile increases the public framework count.
