# Reaper native source decomposition v2

**Status:** eight independently linkable C17 static libraries extracted; the public `reaper_core` aggregate remains. Four source groups are retained as OBJECT targets for staged compiler/frontend decomposition.  
**Scope:** native C17 boundaries and direct test ownership. Language semantics and the Reaper/Pytyliki migration target are unchanged.

## 1. Static native libraries

| Library | Source | Focused test |
|---|---|---|
| `reaper_division` | `modules/division/src/division.c` | `test_division.c` |
| `reaper_locale_tag` | `src/locale_tag.c` | `test_locale_tag.c` |
| `reaper_capability_suite` | `src/capability_suite.c` | `test_capability_suite.c` |
| `reaper_hardware` | `src/hardware.c` | `test_hardware.c` |
| `reaper_system_features` | `src/system_features.c` | `test_system_features.c` |
| `reaper_evolution` | `src/evolution.c` | `test_evolution.c` |
| `reaper_lineage` | `src/lineage.c` | `test_lineage.c` |
| `reaper_architecture` | `src/architecture.c` | `test_architecture.c` |
| `reaper_snapshot_audit` | `src/snapshot_audit.c` | `test_snapshot_audit.c` |

Each static leaf exposes the repository's public include directory. The capability-suite target declares its UNIX math-library edge itself. Their focused tests now link directly to their owning library rather than bringing in the full `reaper_core` aggregate.

## 2. Remaining source compilation groups

| OBJECT target | Current responsibility | Test ownership |
|---|---|---|
| `reaper_frontend_objects` | lexer, parser, token catalogue, AST JSON | lexer/parser/token-catalog tests link directly to this group |
| `reaper_ir_objects` | IR, optimizer and lowering | IR/optimizer/lowering tests link directly to this group |
| `reaper_language_services_objects` | Godra, music-genre frontend and linguistic system | focused language-service tests link directly; music-genre integration links frontend + language services |
| `reaper_architecture_services_objects` | command palette | command-palette test links directly |

The empty system-contract object group has been removed after its three source units were extracted as static libraries. Object-group include directories are PUBLIC so a focused test can build against the owning group without inheriting the aggregate's unrelated implementation.

## 3. Aggregate compatibility

`reaper_core` remains the stable public aggregate for CLI/Studio/FFI consumers. It composes the remaining OBJECT groups and links the static leaves through explicit PUBLIC edges. The existing `reaper_system`, `reaper_intrinsics`, `reaper_dabi64_desktop`, `reaper_ffi` and `reaper_ffi_shared` targets remain separately owned.

The token catalogue intentionally remains in the frontend group because the existing integration test verifies it together with lexer tokenization. No public ABI, .rpr syntax, Semantic Core rule, diagnostic, serialized record or IR schema was changed by this build decomposition.

## 4. Remaining boundaries

The frontend and IR groups remain grouped until the source/token/AST/Typed-AST and verifier contracts provide a stable stage boundary. Godra/music-genre integrations must retain their lexer and semantic dependencies. The Python compatibility runtime and incomplete Typed AST/canonical cross-backend IR migration remain separate from this CMake extraction.

## 5. Acceptance

A later extraction must retain direct leaf tests, an acyclic target graph, explicit system-library edges, clean configure/build/CTest, FFI ABI checks and semantic conformance. A target split is not proof of cross-backend semantic parity.
