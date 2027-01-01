# Architecture

## Native build decomposition

The C17 build now separates nine focused static libraries (division, locale tags, capability suite, hardware descriptors, system features, evolution, lineage, architecture registry and snapshot audit). The remaining compiler stages are built as four OBJECT groups: frontend, IR, language services and command-palette architecture services. Focused native tests link to the owning static target or object group; CLI and FFI consumers retain the `reaper_core` aggregate. See [Native source decomposition v2](SOURCE_DECOMPOSITION_V1.md) for the exact ownership map and migration gates.

Eight extracted native leaf libraries are grouped in `_reaper_static_leaf_targets`: hardware descriptors, locale tags, capability suite, system features, evolution, lineage, architecture registry and snapshot audit. `reaper_division` is an additional independent leaf under `modules/division/`. Other independently owned targets cover token catalog, execution trace, VOLT//15, intrinsics, typed IR, strict types, system ABI and FFI. The optional `reaper_ffi_shared` target exposes the opt-in shared ABI bridge. These target families do not imply that every language feature has native parity.

Focused native tests link to the owning static target or object group; CLI and FFI consumers retain the `reaper_core` aggregate. See [Native source decomposition v1](SOURCE_DECOMPOSITION_V1.md) for the exact ownership map and migration gates.

## Component ownership and semantic authority

| Concern | Owning implementation | Normative contract and boundary |
|---|---|---|
| Reaper DSL syntax and language meaning | `reaper/lexer.py`, `reaper/parser.py`, `language/` | [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md), grammar profile and [conformance corpus](../conformance/README.md) define behavior; implementation code does not override them. |
| Python tree-walk reference runtime | `reaper/runtime.py` | Temporary executable compatibility implementation and differential oracle; not the language authority or a permanent runtime dependency. |
| Host capability tokens | `reaper/security/capabilities.py`, re-exported from `reaper.security` | Process-local HMAC capability tokens, revocation and context-local scopes; distinct from the repository-scanning Beelzebul policy engine and from the separate refined object-capability API in `reaper.capabilities`. |
| Stack instruction IR and bytecode VM | `reaper/ir.py`, `reaper/vm.py` | [Reaper IR v1](REAPER_IR_V1.md) and its versioned schema; this execution representation is distinct from the semantic graph representation. |
| Semantic graph IR | `reaper/semantic_ir.py` | Versioned semantic graph for expressions and flow pipelines; it is deliberately separate from stack instructions consumed by the VM. |
| Native Typed IR and C17 emission | `include/reaper/typed_ir.h`, `src/typed_ir.c`, `src/typed_ir_backend.c` | CMake target `reaper_typed_ir_backend`; bounded native subset with separate conformance and maturity gates. |
| Native build and ABI surface | `CMakeLists.txt`, `include/reaper/`, `src/`, `modules/division/` | Five OBJECT groups, individually owned native libraries and the `reaper_core` compatibility aggregate; public headers and ABI remain compatibility-sensitive. |
| Foreign-function boundary | `include/reaper/ffi.h`, `src/ffi.c`, `reaper/ffi.py` | Explicitly selected native ABI and capability-gated host loading; not unrestricted C/C++ parsing or automatic pointer ownership. |
| Processor Fabric evidence import | `tools/import_processor_fabric.mjs`, versioned schemas | Pytyliki evidence is imported as bounded, validated evidence; Reaper retains semantic/type/effect ownership and does not infer native backend qualification. |
| First-party application suite | `reaper/apps/manifest.json`, `reaper/apps/__init__.py`, `reaper/apps/application_input.py` | Manifest IDs and executable handler registry must match; application inputs are checked against bounded payload contracts. |
| Python distribution | `pyproject.toml`, `scripts/verify-all.sh` | Package inclusion, package resources and console/GUI entry points are checked in the wheel gate. |

This map records ownership and evidence boundaries, not a claim that all listed components have equivalent maturity or complete cross-backend behavior.

| Layer | Responsibility |
|---|---|
| CLI / Studio | source input, run/check/debug, reports |
| Reaper self-hosting frontend | Reaper-written tokenization, expression parsing, semantic checks and expression IR/bytecode lowering | partial bootstrap; reference-hosted |
| Lexer | deterministic tokens and source spans |
| Python parser/runtime | reference semantics, scopes, values, quotas |
| Native C17 | token stream, expression AST, checked IR, limited lowering, read-only aggregate snapshot audit |
| Seadlow | portable bit-parallel transforms, exact-range popcount and abstract grayscale raster bitplane encoding |
| Polyflow | typed branch/merge/crossing/feedback relationships, stable dependency ordering and topology-preserving graph compaction |
| Reaper Processor Kernel v1 | lifecycle/state control, bounded deterministic task scheduling, event replay, pulse counters, target contracts, DAG and table snapshots |
| MOST | exact keyword canonicalization before the same parser |
| QCS | independent hardware-domain syntax validation |
| MAZA live foundations | explicit local .rpr namespaces, bounded fingerprint refresh, last-known-good retention and foreground supervision | Python reference runtime and VM; native C17 AOT unsupported |
| Adapters | versioned JSON and explicitly selected native ABI |
| Workframe planner | frameworks/workframe_autoscaling.rpr | 60 versioned kinds, deterministic in-memory creation and bounded autoscale plans in the reference runtime |
| Native architecture registry | 66 stable concepts, nine layers, bounded dependency-graph validation and deterministic ordering |
| Tests | syntax, semantics, bounds, negative cases and integrations |

Reaper source → tokens → AST → bounded reference runtime → explicit output. The scalar-medium/stack-synthesis slice is executable Reaper reference-runtime code; the partial C17 AOT backend does not yet compile its list/loop module surface. Stack planning emits a contract-checked DAG order, not a monolithic source rewrite. The C17 track is separate until full language conformance. Studio is Windows-only.

## Integrated product layer

Reaper exposes eighteen in-process product services through `reaper.products` and the Studio product registry. The canonical workflow product name is **Doopraul** (replacing the earlier planning name Patakee). Product services share the Python reference host and do not claim C17 parity. See [INTERNAL_PRODUCTS.md](INTERNAL_PRODUCTS.md) for responsibilities, operations and safety boundaries.


## Architecture foundation registry

The native C17 core exposes a stable 66-concept architecture catalog and nine semantic layers through include/reaper/architecture.h. It provides exact key/Russian-name lookup, bounded dependency graph validation, cycle detection and deterministic dependency-first ordering. The registry is metadata and graph validation only: it does not instantiate runtimes, containers, host services or hardware access. See [REAPER_ARCHITECTURE_FOUNDATION_66.md](REAPER_ARCHITECTURE_FOUNDATION_66.md).


## Repository OS semantic and policy layer

The Repository OS integration is a Reaper-owned semantic layer over versioned repository, contract, architecture, artifact, snapshot and evidence records. It extends the existing Semantic Core, Typed AST, Reaper IR and dependency graph work; it does not create a second language runtime or a privileged repository service.

- **Ontology and identity:** stable entity IDs, schema versions, ownership and lifecycle states.
- **KnowledgeIR:** typed nodes/relations with evidence-backed constraints and deterministic projections.
- **PlanIR:** ordered declarative operations with explicit targets, dependencies, preconditions, postconditions, evidence and effects.
- **Verification:** deterministic architecture ordering, contract/evidence validation, artifact provenance references, snapshot ancestry, lifecycle transitions and automatic approval policy gates.
- **Ownership:** Pytyliki supplies bounded local repository inventory and evidence collection; DAK owns package storage, channels, publication, installation, updates and recovery execution.

## Studio Adaptive Experience v1

The Reaper-native policy module `frameworks/studio_adaptive_experience.rpr` defines 25 bounded interaction contracts and is consumed by `applications/studio_experience`. It covers transient/contextual surfaces, intent previews, visual/semantic projection, interaction telemetry policies, privacy-flow descriptors, whole-workspace restore previews, eco budgets and durable-WAL rollback preflight. The module is reference-runtime policy code: native rendering, physical sensors, haptics, device handoff, persistent snapshot/WAL storage and privileged inverse operations remain explicit host-adapter responsibilities. See [Studio Adaptive Experience v1](STUDIO_ADAPTIVE_EXPERIENCE_V1.md).

## Backend foundations v1

The executable Reaper module `backend/foundations.rpr` owns the canonical registry for thirteen backend foundations: `memory.arena`, `memory.lifetime`, `target.simd`, `hardware.interrupt`, `hardware.dma`, `hardware.mmio`, `abi.dabi64`, `execution.replay`, `format.write_into`, `target.dispatch`, `runtime.panic`, `security.capability` and `interop.toolchain_adapter`. It validates stable IDs, contract/mechanism ownership, maturity states, effects, dependency references and deterministic dependency order.

Reaper owns the language-facing contracts and validation. Pytyliki owns target-specific native mechanisms for SIMD, interrupts and DMA; privileged device access and authority issuance remain with trusted platform adapters. Existing arena, MMIO, DABI64 and host-capability implementations are reused rather than duplicated. Registry entries do not imply completed compiler bindings, physical hardware access or backend parity. See [Backend Foundations v1](REAPER_BACKEND_FOUNDATIONS_V1.md).



## Native division bootstrap module

The checked Euclidean-division and balanced-partition helpers are isolated in
`modules/division/` and built as `reaper_division` (C17). The module has no
compiler, runtime, parser or host-adapter dependency. The native bootstrap
aggregate `reaper_core` retains a public transitive link for compatibility,
while `tests/test_division.c` links directly to the module. This extraction
changes build ownership only; it does not define language semantics or claim
feature parity for the canonical `.rpr` implementation.


## AXIOM computational reasoning v1

The Reaper-native bounded record and decision functions live in `stdlib/axiom_reasoning.rpr`. They provide covariance-aware moment propagation, typed interval evidence, finite constraint evaluation, Pareto filtering, drift-candidate screening and precision-tier decisions. They do not claim Monte-Carlo, a general nonlinear solver, live telemetry or GUI parity; see [AXIOM Computational Runtime v1](AXIOM_COMPUTATIONAL_RUNTIME_V1.md).


## Infernal OS domain architecture v1

The Infernal OS proposal is recorded as a Reaper-owned domain architecture over the DuckOS provider boundary. Domain policy and application orchestration belong to Reaper; privileged system services remain owned by DuckOS; target-specific native mechanisms remain behind Pytyliki or explicitly trusted platform adapters. The current sample is a non-conforming source proposal, not an executable `.rpr` program or a freestanding kernel. The machine-readable boundary and lifecycle contract is `.architecture/infernal-os-domain.v1.json`; see [Infernal OS Domain Architecture v1](INFERNAL_OS_DOMAIN_ARCHITECTURE_V1.md).
