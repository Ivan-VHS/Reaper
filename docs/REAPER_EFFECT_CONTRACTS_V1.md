# Reaper Effect Contracts v1

**Module:** `reaper.effects`  
**Vocabulary owner:** Reaper Semantic Core  
**Compatibility:** aligned with `selfhost/type_system.rpr` coarse effect vocabulary.

## Purpose

The effect registry extends the existing task-local runtime effect context with a source-level effect vocabulary and a builtin requirement table. Function signatures expose host-facing requirements; a declaration is never a runtime grant.

## Supported effects

- `console` — interactive input/output.
- `filesystem` — file and local source access.
- `network` — network operations; no generic network builtin is assigned this effect yet.
- `clock` — clock reads; no generic clock builtin is assigned this effect yet.
- `native` — native FFI and Pytyliki bridge operations.
- `process` — process launch.
- `device` — device-facing operations; no generic device builtin is assigned this effect yet.
- `unsafe` — explicitly unsafe boundaries; not inferred from arbitrary unknown host functions.
- `allocate` — managed region/heap and resource-handle acquisition operations.
- `synchronize` — changes to consent/module synchronization state.

The vocabulary is deliberately coarse and matches `selfhost/type_system.rpr`. Dotted subeffects such as `filesystem.read` and `database.transaction` are not accepted in this v1 registry.

## Builtin requirements

| Builtin(s) | Required effects |
|---|---|
| `say`, `ask` | `console` |
| `file_open`, `with_file` | `filesystem, allocate` |
| `file_read`, `file_write`, `file_close`, `read_json`, `write_json` | `filesystem` |
| `app_run` | `process` |
| `ffi_open`, `ffi_bind`, `ffi_close`, `pytyliki_open` | `native` |
| `region_begin`, `region_end`, `heap_collect` | `allocate` |
| `consent_revoke`, `maza_detach` | `synchronize` |
| `maza_refresh` | `filesystem, synchronize` |

Other registered builtins are not assigned an external effect by this table. This is not a claim that arbitrary dynamic/host calls are pure.

## Static inference

The typechecker records:
1. direct effects from the known builtin table;
2. calls to known user-defined functions;
3. known callback calls through selected collection builtins.

It computes a monotone fixed point over the finite function call graph. Recursive call groups converge without executing user code.

Typecheck JSON includes each function's:

- `declared_effects`: explicit `effects(...)`, or `null` if absent;
- `inferred_effects`: transitive requirements from known builtins and user functions.

A declared function contract must cover every direct effect in its body. A caller with an explicit contract must cover the declared effects of every known callee. Calling a known function without an effect declaration produces `RPR-EFF0003`; the caller does not assume it is pure.

## Diagnostics and editor fixes

- `RPR-EFF0001`: unknown effect name.
- `RPR-EFF0002`: the declared set omits a required effect.
- `RPR-EFF0003`: a known callee has no effect contract.

The LSP exposes quick-fixes for EFF0002 and EFF0003. Edits are limited to a matching function header and add missing/inferred `effects(...)` annotations. Review the result: this changes a source contract, not host capabilities.

## Integrated source analysis and explicit non-claims

The public `reaper.semantic_pipeline.analyze_source_semantics` entry point now composes the source type checker, this coarse effect-row checker and the existing source ownership checker into one report. The source ownership checker is limited to the known `File`, `Library`, `Bridge` and `Region` resource operations; it is not a general affine capability system or a complete CFG borrow proof.

This remains a static analysis of the current known builtin table and known user-function call graph. It does not yet analyze unresolved imports, arbitrary dynamic dispatch or fine-grained resource subeffects. The target-level effect/ownership/budget verifier runs only when an explicit `SemanticObligationContract` is supplied. Runtime capability authorization and backend enforcement remain separate gates. See [Reaper Unified Semantic Layer v1](REAPER_UNIFIED_SEMANTIC_LAYER_V1.md).
