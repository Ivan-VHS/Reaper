# Reaper Framework Implementation Modules

**Public framework policy:** the only public top-level Jora framework families are Kapsul, ESTROMO, PZERO, Odin-Odin, HWGX and Zozo. This directory documents a retained set of lower-level Reaper implementation modules that are grouped beneath those six families; the names below are not additional selectable public frameworks.

The legacy Reaper-source modules remain in place for source compatibility and incremental migration. They continue to provide specialized contracts and helper operations, but public application discovery is governed by `frameworks/jora_final_six.rpr` and `frameworks/jora-final-six.v1.json`.

Eleven independent Reaper-source frameworks with a single family entry point and an application-facing standard-library facade.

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

- `frameworks/family.rpr`: exports all eleven framework namespaces.
- `stdlib/frameworks.rpr`: Reaper-source facade for applications that want to discover and import a framework by name.
- `frameworks/smoke.rpr`: positive and negative source-level integration checks; CI invokes it with the current reference runtime.
- `frameworks/environment_modifier_plus.rpr`: task-driven execution-environment planning; exposed through `stdlib/frameworks.rpr` and kept separate from the ten-framework family catalog.
- `language/framework-adoption.v1.json`: traceability for all 666 API contracts in the existing registry and the current 22 language feature records.

## Next10 — second independent family

Each framework has a target of exactly **666,666 Unicode code points** of implementation source. Current measured counts in this branch total **112,643 characters** across the eleven `src/` directories. The exact count and remaining balance for each framework are recorded in `frameworks/manifest.json`.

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


## Portable graphics minimums

`frameworks/graphics_minimums.rpr` is an independent Reaper-source module for reusable visual atoms and renderer-neutral scene packets. It is deliberately separate from the domain framework family: applications import it only when they need UI composition. See [Graphics Minimums v1](../docs/GRAPHICS_MINIMUMS_V1.md).

## System graphics minimums

`frameworks/system_graphics_minimums.rpr` builds system-level windows, title bars, window controls, rows, text/input lines, buttons, switches, menus, toolbars, status bars, dialogs, notifications and navigation surfaces from the portable graphics atoms. Import it when building an OS shell or application interface. See [System Graphics Minimums v1](../docs/SYSTEM_GRAPHICS_MINIMUMS_V1.md).

## Banka domain frameworks

Fifteen Reaper-native domain profiles are specified in [Banka Domain Frameworks v1](../docs/BANKA_DOMAIN_FRAMEWORKS_V1.md) and implemented under [frameworks/banka](banka/README.md). They are exposed by the source registry under `banka-domains`.


## Silko

Silko is the Hōrai-inspired inherited-context framework. It is a Reaper-source module with explicit source-linked fragments, evidence classes, a bounded atmosphere and read-only contextual projections. See Silko (Silko/README.md) and the v1 specification (docs/SILKO_FRAMEWORK_V1.md). Native C17 parity is not claimed.
