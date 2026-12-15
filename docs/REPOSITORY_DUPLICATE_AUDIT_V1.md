# Repository Duplicate Audit — 2026-12-15

## Scope

Audited all 10 repositories visible to the connected GitHub account, on `main`, using complete recursive Git Trees responses. This inventory covers tracked file blobs. It does not infer semantic equivalence for different names or code that differs but performs the same job.

## Results

- **9,420 tracked files**
- **931 exact-content groups** (same Git blob SHA)
- **2,493 file instances** in those groups
- **610 repeated path families** across repositories
- Of those same-path families, **87 are byte-identical** and **523 differ** and require contract-aware comparison.

The machine-readable inventory contains every exact-SHA group and every repeated path family, with full repository/path locations and blob identifiers.

## Repository coverage

| Repository | Tracked blobs | Exact-duplicate instances |
|---|---:|---:|
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | 1,210 | 358 |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | 2,552 | 413 |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | 725 | 296 |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | 700 | 297 |
| [DAK](https://github.com/Ivan-VHS/DAK) | 2,896 | 962 |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | 602 | 54 |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | 207 | 42 |
| [MEMENTO](https://github.com/Ivan-VHS/MEMENTO) | 128 | 44 |
| [SAM](https://github.com/Ivan-VHS/SAM) | 183 | 18 |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | 217 | 9 |

## Consolidation decisions

### Safe internal candidates

1. **Pytyliki:** the two byte-identical radioactive-decay examples are semantically the same. Keep `examples/processor-domain/05_physical_decay.syntax`; remove the misplaced duplicate under `examples/hardware-constructs/`.
2. **VentuSample:** keep the three canonical implementations under `integrations/cockos-reaper/kora/`. Preserve the old flat paths as tiny launch shims so existing ReaScript entry points do not break.
3. **DAK:** root `src/pe_image.cpp`, `src/prefix_manager.cpp`, `src/runner.cpp`, the two root compatibility test files, the security-foundation test and three public compatibility headers duplicated files under `native/compat/` or `native/tests/`. Keep `native/compat/` as the source of truth; the PR replaces legacy paths with forwarding shims so old include/source entry points remain usable.

### Preserve rather than blindly delete

- DAK's `projects/` copies are integrated project snapshots. Their identical files preserve each project's independent build and contract boundaries.
- Reaper's HARVEST chunks appear both in source checkout form and `reaper.harvest_bundle/` package-data form. `pyproject.toml` packages the latter and `scripts/verify-all.sh` checks the wheel payload.
- License files, third-party notices, package data, schemas consumed at distinct layer boundaries and empty package markers stay until their consumers and provenance are proven redundant.

### Divergent shared implementations

- **Verified auto-merge engine:** preserve Reaper's branch-protection gates, Pytyliki's exact-head Copilot approval, Kaskad/SAM's independent non-author approval, and SAM's explicit opt-in/blocking-label rules as policy-driven capabilities. Never relax a repository's current policy while unifying the engine.
- **Merge Conveyor workflows:** share the mechanics but keep each repository's event triggers and required workflow names local.
- **Control Center:** unify UI/schema infrastructure, not the repository-specific catalogs themselves.

## Changes prepared for review

- [DAK PR #613](https://github.com/Ivan-VHS/DAK/pull/613) — compatibility source-of-truth consolidation.
- [VentuSample PR #431](https://github.com/Ivan-VHS/VentuSample/pull/431) — Kora single-source entry points.
- [Pytyliki PR #598](https://github.com/Ivan-VHS/Pytyliki/pull/598) — remove misplaced duplicate model example.
- [Reaper PR #883](https://github.com/Ivan-VHS/Reaper/pull/883) — full inventory.

## Method

A matching SHA proves exact content equality, not safe deletion. Before consolidation, check source ownership, public entry points, packaging, generated/vendored status, build references, tests and independent repository boundaries. The proposed changes are kept in focused branches and pull requests; `main` is not modified directly.

## Limitations

The Git tree inventory cannot identify two different files that are semantically equivalent, nor infer whether an unreferenced path is consumed by external scripts. Such cases need repository search, build evidence or an explicit compatibility shim. Full machine-readable evidence is in `.vhs/audits/repository-duplicate-inventory.v1.json`.
