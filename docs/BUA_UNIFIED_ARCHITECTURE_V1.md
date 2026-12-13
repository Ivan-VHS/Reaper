# BUA — Base Unified Architecture v1

**Status:** foundational inventory and canonical entry point  
**Contract:** `reaper.bua/v1`  
**Owner:** Reaper language and runtime  
**Implementation slice:** C17 catalogue, Reaper standard-library entry point and migration map

## 1. Purpose

BUA is the single base architecture for Reaper. It consolidates the public contracts for language primitives and runtime foundations that have accumulated across small framework families, registries and utility layers.

BUA is not another framework family and is not a meta-framework that starts a second runtime. It defines one canonical owner for each primitive. Specialized products may extend BUA, but they must not reimplement its type system, memory policy, module graph, scheduler, error model or capability boundary.

The first increment deliberately does not delete existing modules. It introduces a stable catalogue and a verified routing map so that later implementation can move behind BUA without silently changing language behavior.

## 2. Canonical domains

The v1 base consists of twelve domains:

| Domain | Canonical responsibility |
|---|---|
| `language` | Syntax, resolution, types, effects, AST, IR, optimizer and code generation |
| `runtime` | Values, calls, closures, execution state, errors and lifecycle |
| `memory` | Ownership, allocation regions, quotas and resource budgets |
| `data` | Collections, schemas, serialization and transactions |
| `modules` | Imports, namespaces, packages, dependency resolution and provenance |
| `concurrency` | Structured tasks, cancellation, synchronization, channels and streams |
| `io` | Filesystem, network, process, clock and device access through host adapters |
| `security` | Capabilities, least-authority policies, trust boundaries and secret references |
| `interop` | C ABI, DABI64, FFI, marshalling and target layouts |
| `diagnostics` | Source maps, spans, diagnostics, tracing and telemetry |
| `text` | Text primitives, locales and message formatting |
| `delivery` | Toolchains, test evidence, quality gates and reproducible releases |

These domains are ownership boundaries, not twelve separate packages that each bring their own runtime. A domain may be compiled as a leaf library for build hygiene while still having one BUA owner and one public contract.

## 3. Framework consolidation map

The existing framework federation contains twenty named framework contracts. The existing source framework family contains ten more. All thirty are routed to the twelve BUA domains in `language/bua.v1.json`, `include/reaper/bua.h` and `stdlib/bua.rpr`.

| Previous registry | Previous modules | BUA destination |
|---|---|---|
| Framework Federation | CodexNo, ALLLLL | language |
| Framework Federation | Joint Baby, ASJIOP | interop |
| Framework Federation | Correpse, Kloz | modules |
| Framework Federation | Allocate Purpose | memory |
| Framework Federation | Collillioi | data |
| Framework Federation | Aspdoi, CheeNow, RippleCripple | concurrency |
| Framework Federation | Zabor, Secator | security |
| Framework Federation | Vjinz, PollATIA | diagnostics |
| Framework Federation | SupremeBoy | delivery |
| Framework Federation | HumbleBumble, Hub2, CO, CrippleBO | runtime |
| Framework Family | Lokaliza | text |
| Framework Family | Sealise, Blebby | modules |
| Framework Family | Centen | memory |
| Framework Family | Kaso | data |
| Framework Family | Shinnn | language |
| Framework Family | Porteo, ScoHOPE | runtime |
| Framework Family | Portable Bortable | interop |
| Framework Family | SWO | delivery |

The C registry returns `inventory-only` for every legacy binding. This is intentional: a route is not proof that its behavior has already been migrated. Existing C and Reaper APIs remain in place until their BUA implementation and conformance evidence exist.

The 66 engineering/governance framework profiles are not runtime primitives. They remain workflow profiles, not language modules. Audio, game, robotics, processor and product-domain engines also remain specialized extensions.

## 4. What becomes part of the language

The language core must have one canonical definition for:

- lexical rules, syntax and operator meaning;
- binding, scope, mutability and evaluation order;
- types, type inference, effects and ownership;
- canonical AST, source identity and source spans;
- typed IR, verification, optimization and lowering;
- values, errors, collections and resource lifetimes;
- imports, modules, packages and dependency resolution;
- structured concurrency and cancellation;
- host I/O and FFI capability boundaries;
- diagnostics, source maps and debugger/profiler metadata.

The source syntax remains governed by Semantic Core v1. BUA does not invent alternative spellings or parallel execution semantics. The existing core forms (`craft`, `make`, `vary`, `change`, `yield`, `emit`, `when`, `otherwise`, `each`, `loop while` and `::`) remain canonical for the implemented language slice. Experimental syntax and localized aliases must be explicit parser profiles; they do not create a second grammar.

## 5. Runtime ownership rules

1. **One value model.** Tree-walk, VM and native engines consume the same versioned value and error contracts.
2. **One type/effect authority.** The compiler owns static meaning; runtime checks enforce documented dynamic boundaries.
3. **One memory/resource contract.** Allocators may have target-specific implementations, but budgets, ownership and release semantics are defined once.
4. **One module/package graph.** Import resolution, version constraints and provenance cannot be reimplemented by individual packages.
5. **One scheduler contract.** Domain modules use structured task scopes and cancellation rather than shipping private schedulers.
6. **One capability gate.** Filesystem, network, process, clock, device and privileged calls require explicit host grants. Importing BUA never grants authority.
7. **One interop boundary.** Foreign code requires a versioned ABI adapter and explicit ownership/marshalling rules.

## 6. Public entry points

C17 consumers include:

```c
#include "reaper/bua.h"

const ReaperBUADomain *language = reaper_bua_domain_find("language");
const ReaperBUALegacyBinding *old_api =
    reaper_bua_legacy_binding_find("Lokaliza");
```

Reaper source consumers import the single standard-library module `stdlib/bua.rpr`. It exports the domain catalogue, lookup helpers and legacy routing helpers. The catalogue is metadata only; it does not bypass host capability checks.

## 7. Migration plan

### B0 — Foundation (this increment)

- publish the twelve-domain contract;
- expose C17 and Reaper-source catalogues;
- route all thirty known framework-family/federation names;
- validate stable names and complete domain references in native tests;
- leave current implementations untouched.

### B1 — Primitive consolidation

- inventory every import and call site for the thirty legacy entries;
- pick one source-of-truth implementation per primitive;
- move shared behavior behind BUA domain APIs;
- add direct positive, negative, malformed-input and boundary tests;
- keep legacy names as thin compatibility facades.

### B2 — Language integration

- connect the existing type, effect, ownership, module, runtime and diagnostic passes to the BUA contracts;
- make tree-walk, VM and native code generation consume the same verified IR and source-map model;
- add cross-engine conformance vectors for each migrated feature.

### B3 — Public-surface reduction

- switch standard-library and application imports to BUA;
- mark old entry points deprecated with exact replacement paths;
- remove duplicate implementations only after import searches and behavior parity pass;
- preserve compatibility aliases for the documented deprecation window.

### B4 — Retirement

A legacy module may be removed only when it has no supported direct consumers, its BUA replacement passes positive/negative/boundary tests, backend parity is demonstrated, release notes explain the change, and clean-checkout CI passes. No bulk deletion or name-only migration is allowed.

## 8. Acceptance for v1

- `reaper_bua_abi_version()` returns ABI version 1.
- The C catalogue exposes exactly twelve unique canonical domains.
- The routing map exposes twenty federation entries and ten framework-family entries.
- Every legacy binding points to an existing BUA domain.
- Lookups accept identifiers and display names case-insensitively.
- Invalid and out-of-range lookups fail closed.
- Existing Semantic Core, ABI and runtime contracts remain unchanged.

## 9. Current maturity boundary

This v1 increment is a foundation, not a claim that all thirty old modules have already been replaced or that the language is fully self-hosted. It gives Reaper one stable BUA identity and a migration contract. Each later consolidation step must include executable implementation and fresh verification evidence.
