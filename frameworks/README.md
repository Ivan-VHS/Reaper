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

- `frameworks/family.rpr`: exports all ten original framework namespaces.
- `stdlib/frameworks.rpr`: Reaper-source facade for the original suite.
- `frameworks/smoke.rpr`: source-level integration checks for the original family.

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

See [Next10 implementation notes](next10/README.md) for API boundaries and verification commands.
