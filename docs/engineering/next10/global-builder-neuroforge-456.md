# NEXT-10 — Global Native Builder NeuroForge 456

**Task:** `global-builder-neuroforge-456-v1`  
**Primary stream:** Language Engineering  
**Canonical source:** Reaper `.rpr`; C17 is the bounded native ranking / preview anchor.

## Known / Inferred / Unknown

- **Known:** Reaper is the canonical owner of language-level application logic; this repository uses C17; the reference runtime and native backend have separate maturity boundaries.
- **Inferred:** a reusable builder intelligence module should expose stable operation identities and preview-only envelopes before a native host executor is connected.
- **Unknown:** the eventual GUI host adapter, project permission model and whether a future trusted model adapter will be enabled. None is assumed by this implementation.

## Ten-stage forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect language, workstream, native and Studio contracts | Read `AGENTS.md`, routing map, C17 policy, application patterns and CMake test structure | Avoid incorrect ownership; follow current Reaper contracts | High | Verified |
| 2 | Define 24 families × 19 stable operations | Canonical JSON must contain 456 unique IDs/names and exactly 19 entries per family | Reject malformed or duplicate entries in generator | High | Verified |
| 3 | Generate Reaper callable surface and native registry | Generator `--check` must reproduce both tracked outputs byte-for-byte | Keep JSON catalog as single source of truth | High | Verified |
| 4 | Implement bounded C17 planner and action previews | Compile with strict C17 warnings; validate ranking, limits and no-effect preview boundary | No allocations or host-side effects in the leaf module | High | Verified |
| 5 | Implement Reaper wrappers and global-builder application façade | Reaper checks must validate count, families, stable IDs and preview envelopes | If the reference runtime cannot be run locally, rely on CI and state the boundary | Medium | Implemented; runtime check pending |
| 6 | Add positive, negative and boundary regression tests | C test covers catalog, ranking, lookup, payload limits and confirmation flags; Python test checks generator drift | Avoid test-only claims about host integration | High | Verified locally |
| 7 | Integrate the native target and application contract | CMake target and CTest entry exist; app contract records no ambient effects | Preserve core link semantics and no automatic main changes | High | Implemented; CI pending |
| 8 | Document all families, effect modes and adapter boundary | Docs match the canonical manifest and separate implemented from pending work | Do not label a deterministic heuristic as a trained neural model | High | Implemented |
| 9 | Run repository checks and review the diff | Run generator, strict C compile/test, targeted Reaper fixture and relevant full suite | Reaper CLI availability may limit local runtime verification | Medium | In progress |
| 10 | Publish reviewable branch / PR and report evidence | Branch contains focused commits; PR exposes changed paths and remaining integration work | Do not merge protected main or claim complete GUI wiring | High | Ready after checks |

## Execution note

The engine is deliberately deterministic and local. It ranks catalog operations and emits preview envelopes; it does not access files, launch processes, call a hosted model, mutate the workspace, package releases or merge branches. A later host adapter must validate capabilities, revisions, provenance and explicit approval before committing any preview.

## Evidence refresh

- Generated catalog: `modules/global_builder_neuro/catalog.v1.json`
- Reaper callable surface: `modules/global_builder_neuro/functions.v1.rpr`
- Native engine: `src/global_builder_neuro.c`
- Native regression: `tests/test_global_builder_neuro.c`
- Reaper conformance: `applications/global_native_builder_neuro/checks.rpr`
