# Reaper Repository Intelligence v1

**Status:** executable Reaper-source library with a conformance fixture.  
**Source:** `frameworks/ecosystem/repo_intelligence.rpr`  
**Fixture:** `tests/test_repo_intelligence.rpr`  
**Contract:** `reaper.repository-intelligence.v1`

## Purpose

This library adds a small, reusable project-analysis surface to Reaper without expanding the grammar or creating a second compiler. It consumes an explicit project inventory supplied by the caller and produces deterministic reports and advisory plans.

The module inventory row is:

`[id, domain, version, public_contract, dependencies, implementation_digest, owner]`

The project record supplies `project_id`, `modules`, `declared_paths` and `observed_paths`.

## Implemented operations

- `analyze_project(project)`: duplicate identifier scan, dependency-reference validation, dependency-first ordering, cycle/unresolved-edge reporting, declared-versus-observed path drift and exact implementation duplicate candidates.
- `build_refactor_plan(project)`: proposes reviewable consolidation work only when domain, public contract, implementation digest and owner match.
- `compare_target_profiles(targets)`: keeps verified, partial and unsupported/unverified targets separate.

All outputs use versioned schemas. Refactor plans preserve public identifiers and explicitly require tests and owner approval. No function writes files, runs build commands, installs dependencies, contacts a network, reads ambient host state or applies a refactor.

## Language evolution

This is a standard-library and contract-layer improvement, not a grammar change. It deliberately reuses established `craft`, `make`, `vary`, `change`, `when`, `each`, `loop while`, list/dictionary values and `::` semantics. No new keyword, operator, implicit effect or syntax alias is introduced.

The source is bounded by 256 module records and 8,192 declared/observed paths per analysis. The library is reference-runtime Reaper source; this addition does not claim native C17 compiler parity.

## Verification

Run from the Reaper checkout:

```sh
python -m reaper --check frameworks/ecosystem/repo_intelligence.rpr
python -m reaper tests/test_repo_intelligence.rpr
```

The fixture covers clean dependency ordering, cycles, duplicate implementation candidates, path drift, review-only refactoring and target maturity separation.
