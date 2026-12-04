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

## Reaper entry points

- `frameworks/family.rpr`: exposes only the six final Jora family descriptors.
- `frameworks/legacy_family.v1.rpr`: retained ten-module import facade for migration-only compatibility.
- `stdlib/frameworks.rpr`: public six-family descriptor facade; it does not return executable module handles.
- `frameworks/smoke.rpr`: checks the six-family public facade and the retained lower-level module behavior; CI invokes it with the current reference runtime.
- `language/framework-adoption.v1.json`: traceability for all 666 API contracts in the existing registry and the current 22 language feature records.

## Source budget

Each framework has a target of exactly **666,666 Unicode code points** of implementation source. Current measured counts in this branch total **101,528 characters** across the ten `src/` directories. The exact count and remaining balance for each framework are recorded in `frameworks/manifest.json`.

Only tracked `.rpr` files under each framework's `src/` directory count toward the target. Whitespace and comments count; docs, tests, manifests and generated files do not.

## Compatibility and safety

These modules are Reaper source programs that use the existing language surface and reference runtime. The current native AOT compiler still lacks complete support for list-heavy module programs; native-AOT parity is not claimed.

The 666-entry function registry is a catalogue of contracts, not a claim that every entry is implemented. The adoption map records the intended Reaper layer for each contract and preserves its current status. Compiler syntax, typed IR, ownership/effects, memory model, concurrency and native code generation require work in the language/compiler. Filesystem, process, network, clock, device and privileged operations require explicit host adapters and capabilities.

Package provenance metadata is not signature verification. Target/ABI validation does not perform cross-compilation. Resource ledgers are policy models, not a physical memory allocator. These boundaries remain explicit.

ДОМ remains the shared runtime owner. The framework family does not introduce a competing scheduler, resource manager or application lifecycle runtime.


## Banka domain frameworks

Fifteen Reaper-native domain profiles are specified in [Banka Domain Frameworks v1](../docs/BANKA_DOMAIN_FRAMEWORKS_V1.md) and implemented under [frameworks/banka](banka/README.md). They are exposed by the source registry under `banka-domains`.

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
