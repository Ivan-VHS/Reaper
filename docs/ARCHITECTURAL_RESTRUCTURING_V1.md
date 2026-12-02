# Reaper architectural restructuring v1

**Status:** target architecture and staged migration contract.  
**Scope:** compiler/runtime decomposition, semantic authority, native boundary isolation, module autonomy and removal of accidental implementation coupling.

## 1. Architectural decision

Reaper is the canonical language and semantic authority. Its grammar, evaluation rules, effects, diagnostics, Typed AST and canonical IR must not be defined by whichever bootstrap runtime happens to execute them. Pytyliki owns native mechanisms and target-specific execution through an explicit, versioned ABI.

The current repository deliberately contains several generations of implementation:

- normative semantic artifacts in `docs/`, `language/`, `schemas/` and `conformance/`;
- Reaper-authored source modules in `selfhost/`, `stdlib/`, `frameworks/` and examples;
- a broad Python compatibility/reference implementation under `reaper/`;
- a C17 native bootstrap/compiler subset in `src/` and `include/reaper/`;
- already separated native libraries for system ABI, intrinsics, desktop ABI and FFI in `CMakeLists.txt`.

These layers must become independent without pretending that the current Typed AST/IR or self-hosted compiler is already complete. This increment adds the module-boundary contract; it does not move source files or change language semantics.

## 2. Canonical module boundaries

| Layer | Current roots | Canonical authority | Boundary |
|---|---|---|---|
| Language specification | `docs/REAPER_SEMANTIC_CORE_V1.md`, `language/semantic_core.v1.json`, grammar and versioned schemas | Reaper language contract | Normative semantics and versioned data formats. No implementation may silently redefine these rules. |
| Conformance and evidence | `conformance/`, semantic fixtures and relevant tests | Reaper | Golden behavior, invalid cases, deterministic replay and backend parity declarations. |
| Reaper-authored language modules | `selfhost/`, `stdlib/`, `frameworks/`, `examples/`, selected `.rpr` sources | Reaper | Compiler, runtime, standard-library, policy and tooling behavior expressed in the target language. |
| Bootstrap reference implementation | `reaper/*.py` | Compatibility oracle only | Retain while needed for differential evidence. Do not treat Python behavior as semantic authority or expand it as the final runtime. |
| Native bootstrap/compiler subset | `src/`, `include/reaper/`, current CMake targets | Temporary C17 implementation | Preserve as migration/bootstrap evidence. Do not make this a second permanent product language or a production job-generation route. |
| Native ABI and platform adapters | `src/ffi.c`, `src/system.c`, `src/intrinsics.c`, `src/dabi64_desktop.c` and their public headers | Versioned Reaper/Pytyliki contracts; native mechanism owned by Pytyliki | Narrow, opt-in, size/version checked requests. No ambient host or hardware authority. |
| Editors and applications | `editors/`, `applications/`, desktop and tooling modules | Reaper | UI, CLI, LSP/DAP and application behavior depend on stable compiler/runtime interfaces, not private implementation symbols. |
| Build and verification | `CMakeLists.txt`, `Makefile`, `.github/workflows/`, `tests/`, `tools/` | Repository governance | Build graph and test harnesses verify declared feature coverage; they do not become language semantics. |

The machine-readable version is [`.architecture/module-boundaries.v1.json`](../.architecture/module-boundaries.v1.json).

## 3. Required compiler dependency graph

The target language pipeline is linear at its semantic core:

```text
UTF-8 source + source identity
          |
          v
lexer + source map
          |
          v
parser + canonical AST
          |
          v
name resolution + type/effect analysis
          |
          v
Typed AST (stable bindings, spans, types, effects)
          |
          v
canonical Reaper IR
          |
          v
IR verifier
          |
          v
optimization passes with verified pre/postconditions
          |
          v
backend adapter
          |
          v
Pytyliki native execution through versioned ABI
```

The Python tree-walk/reference path and C17 native subset remain independent compatibility implementations until the relevant conformance slices prove parity. The Python stack IR, Reaper-native basic-block IR and C17 AST-to-AOT path must not be conflated or marketed as one shared IR.

## 4. Dependency inversion rules

Allowed dependencies:

- parser depends on lexer/token/source-map contracts, not on the runtime;
- semantic analysis depends on the canonical AST and language contract;
- Typed AST and IR producers depend on versioned schemas and stable source identity;
- verifiers validate IR without invoking a backend;
- each optimization declares and checks its own preconditions and invariants;
- backend adapters consume verified IR and explicit target capabilities;
- editor, CLI and debugger layers consume public diagnostics and protocol interfaces;
- Pytyliki receives bounded native requests and does not parse `.rpr` or redefine language semantics.

Forbidden dependencies:

- language semantics depending on Python implementation quirks or C struct layout;
- parser or type analysis importing VM execution internals;
- an optimizer accepting unverified IR or changing observable evaluation order;
- backends silently adding filesystem, network, process, clock or hardware effects;
- application/editor code reaching into private compiler implementation globals;
- FFI exposing unversioned host pointers, implicit ownership or ambient library loading;
- Python compatibility modules becoming permanent production dependencies;
- native C17 AOT output being treated as the final production route.

## 5. Native target decomposition

The present `reaper_core` static library combines lexer, parser, IR, lowering, optimizer, hardware, capability, lineage, architecture, language-system and tooling sources. Other system/ABI/FFI targets are already separate. This is the main build-graph coupling hotspot.

Decompose it incrementally, using the actual include and symbol graph rather than guessed directory names:

1. Extract leaf modules with no cross-layer dependencies into independently buildable targets.
2. Separate frontend, semantic/IR, system-contract and optional adapter concerns.
3. Make public headers reflect stable module boundaries; keep private headers private.
4. Link executable tools only against the smallest required targets.
5. Attach native tests to the smallest owning library and preserve aggregate CI entry points.
6. Reject circular target dependencies; solve them by moving shared contract types downward, not by creating a larger umbrella target.
7. Centralize compiler flags and remove duplicated build configuration during the target-splitting change.

No target split is accepted until a clean CMake configure/build, native CTest, ABI tests and the relevant conformance checks pass on the supported platforms.

## 6. Migration sequence

### Stage A — freeze semantic authority

Keep Semantic Core v1, grammar, schema and conformance corpus authoritative. Record each module's current owner, target owner, public surface, direct dependencies and compatibility status.

### Stage B — isolate the compiler stages

Introduce explicit source identity and byte spans, canonical AST production, binding resolution, Typed AST production, IR serialization and a shared verifier. Each stage must be independently testable and must preserve provenance.

### Stage C — split build and runtime components

Decompose the native C17 bootstrap build graph and Python compatibility package by stable interfaces. Do not delete or rename compatibility code before all users, generated registries and tests have migrated.

### Stage D — qualify Pytyliki backend ownership

Move native mechanisms and target-specific execution to Pytyliki behind the versioned ABI. Reaper owns source semantics, typed flow and policy; Pytyliki owns native execution, memory, CPU/DSP and platform mechanisms.

### Stage E — retire bootstrap implementations

Retire Python and standalone C17 paths only after Reaper-authored frontend/runtime coverage, cross-backend golden parity, deterministic resource/error behavior, CLI/editor parity and clean Reaper/Pytyliki-only CI are demonstrated.

## 7. Acceptance gates for every extraction

A module is autonomous only when it has:

- one canonical owner and a narrow, versioned public contract;
- explicit inputs, outputs, effects, errors, resource limits and ownership;
- no hidden reverse dependency or shared mutable global state;
- positive, negative, malformed-input, boundary and deterministic replay tests;
- stable source spans and diagnostics where compiler stages are involved;
- independent build/test entry points and a clean aggregate build;
- migration notes and updated downstream consumers;
- evidence against the old implementation for every behavior being replaced.

**Completion statement:** this document defines the target and the migration gates. It does not claim a complete self-hosted compiler, a unified cross-backend IR, native backend parity or the retirement of bootstrap implementations.
