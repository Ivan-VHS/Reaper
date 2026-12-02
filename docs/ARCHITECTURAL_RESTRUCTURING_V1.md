# Reaper native module boundaries and staged decomposition

**Status:** first native build decomposition staged; full compiler/runtime migration remains incomplete.  
**Scope:** source-level module ownership, dependency inversion, CMake isolation and test ownership.

## 1. Canonical ownership

Reaper owns language syntax, semantics, policy and application behavior. Pytyliki owns native mechanisms and target-specific execution through explicit versioned contracts. The Python reference runtime and C17 bootstrap remain compatibility implementations until replacements meet semantic and ABI parity.

This change addresses only the native C17 build graph. It does not change .rpr syntax, language semantics, diagnostics, serialized records or public ABI layouts.

## 2. Extracted C17 modules

The current CMake graph now builds the following subsystems independently:

| Target | Source | Direct test owner | Dependency |
|---|---|---|---|
| `reaper_division` | `modules/division/src/division.c` | `test_division.c` | Existing independent module; preserved from current main |
| `reaper_hardware` | `src/hardware.c` | `test_hardware.c` | Public descriptor/capability contract only |
| `reaper_locale_tag` | `src/locale_tag.c` | `test_locale_tag.c` | Public locale-tag contract only |
| `reaper_evolution` | `src/evolution.c` | `test_evolution.c` | Evidence/policy evaluation only |
| `reaper_token_catalog` | `src/token_catalog.c` | Catalog+lexer integration test remains on core | Catalog leaf; aggregate test also invokes lexer |
| `reaper_capability_suite` | `src/capability_suite.c` | `test_capability_suite.c` | Declares own UNIX `libm` dependency |
| `reaper_lineage` | `src/lineage.c` | `test_lineage.c` | Provenance graph contract only |
| `reaper_architecture` | `src/architecture.c` | `test_architecture.c` | Architecture registry and graph contract |
| `reaper_snapshot_audit` | `src/snapshot_audit.c` | `test_snapshot_audit.c` | Bounded read-only manifest/delta comparison |
| `reaper_system_features` | `src/system_features.c` | `test_system_features.c` | Resource, contract-graph and mutation-admission contracts |

`reaper_core` remains the compatibility aggregate. It links all extracted leaf libraries with explicit PUBLIC dependencies so existing clients can keep depending on the single core target. The focused tests for leaf modules now link directly to their owner. The token-catalog integration fixture deliberately remains aggregate-linked because it tests both catalog lookups and lexer tokenization.

All new static modules and the aggregate remain position-independent to preserve the optional shared FFI bridge. Compile warnings are applied uniformly to the extracted native targets. The capability suite declares its math library edge explicitly instead of relying on an incidental dependency of the aggregate.

## 3. What deliberately remains in reaper_core

The remaining core owns the lexer, IR, parser, AST JSON, optimizer, lowering, command palette, Godra, music-genre parser and linguistic-system integration. These pieces have more meaningful dependency edges: music-genre parsing consumes lexer tokens; token-catalog integration tests also exercise the lexer; frontend, semantic IR and optimizer boundaries need a shared source/token/typed-IR contract before further extraction.

The Reaper-owned Semantic Core, Typed AST, canonical cross-backend IR, verifier, self-hosting frontend and Pytyliki backend remain distinct migration workstreams. A CMake target split does not prove that these compiler stages are already unified.

## 4. Dependency rules

Allowed:
- leaf libraries depend on their own public header and declared standard/platform libraries;
- `reaper_core` may aggregate leaves through PUBLIC links;
- test binaries link directly to the subsystem they verify, except explicitly documented integration fixtures;
- FFI and applications consume stable public headers, not private implementation files.

Forbidden:
- a leaf module importing compiler/runtime internals merely to share a helper;
- a leaf linking back to `reaper_core`;
- a frontend or optimizer depending on private backend layout;
- hardware modules acquiring implicit host/device authority;
- changing public structs or language semantics as a side effect of moving a CMake source.

## 5. Acceptance gates

Every next extraction must establish the source/include/symbol graph before moving files; define one owner; preserve public layouts and error behavior; add positive, negative and boundary tests; link the focused test to the new target; keep an acyclic target graph; pass clean configure/build, CTest, ABI and conformance checks; and update manifests, docs and downstream consumers in the same reviewed slice.

**Completion boundary:** this is a verified direction plus an actual CMake extraction of nine native modules alongside the already existing division module. It does not claim that all of `reaper_core`, the Python compatibility runtime or compiler pipeline has been fully decomposed.
