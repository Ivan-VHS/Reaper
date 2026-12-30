# Reaper Repository Fabric v1

**Module:** `reaper/stdlib/repository_fabric.rpr`  
**Contract:** `reaper.repository-fabric.v1`  
**Status:** implemented source module; conformance evidence is supplied by `tests/repository_fabric_v1.rpr`.

## Purpose

Repository Fabric is a pure Reaper standard-library layer for turning a bounded, host-supplied repository inventory into deterministic reports and reviewable plans. It consolidates the repeated requirements for registry normalization, subsystem bundling, dependency analysis, code-health signals, signatures, platform constraints, driver ABI planning and documentation coverage.

The canonical data owner remains the repository that owns the artifact. Repository Fabric is a coordinator and analyzer; it is not a replacement for the owning build system, language frontend, native runtime or domain algorithm.

## Component record

Each component is a map with these required fields:

| Field | Meaning |
|---|---|
| `id`, `path` | Stable component identity and normalized project-relative source path |
| `domain`, `owner` | Canonical domain taxonomy and authoritative repository/team |
| `language`, `kind`, `state` | Source surface, artifact kind and lifecycle state |
| `entrypoint`, `protected` | Explicit reachability root and change-protection flag |
| `size_bytes`, `signature` | Host-reported file size and SHA-256 digest (empty digest means unsigned) |
| `depends_on`, `effects`, `targets` | Declared dependency IDs, effects and supported target profiles |
| `description` | Short human-authored purpose; may be empty to surface documentation gaps |

Optional `docs_ref`, `inputs` and `outputs` add documentation and interface declarations. A 64-character digest is treated as a supplied signature, not recalculated by the Reaper module. The caller is responsible for hashing the actual file bytes and authenticating the inventory source.

Canonical domains are: `general`, `hardware`, `device-evidence`, `audio`, `os`, `merge-policy`, `mathematics`, `knowledge`, `game`, `animation`, `research`, `content`, `delivery` and `security`.

## API

All operations return either `["ok", value]` or `["err", error]`, where the nested error is created by the packaged canonical `reaper.error.v1` module (`stdlib/error_envelope.rpr`). The existing six-field error envelope is reused, not redefined.

- `component_validate(component)` validates one descriptor, including taxonomy, paths, effect names and bounded fields.
- `registry_validate(components)` validates unique IDs/paths, dependency references, aggregate size, and acyclicity. It returns entrypoint, protected-component and size totals.
- `registry_summary(components)` counts components by canonical domain.
- `component_concretize(component)` emits the declared input/output/effect/dependency/target contract without inventing an ABI.
- `node_profile(components)` calculates fan-in, fan-out and declared source size. These are graph metrics, not runtime measurements.
- `dead_code_candidates(components)` follows declared dependencies from declared entrypoints and identifies unreachable active source records. It does not delete anything.
- `adaptive_constraints(request, host_report)` derives bounded module/byte limits from explicit host-reported memory and a declared per-module estimate. It does not probe the host.
- `bundle_plan(components)` groups by domain into deterministic component-bundle plans.
- `monolith_plan(components, maximum_bytes)` proposes bounded multi-component monolith candidates; it does not link or merge binaries.
- `file_optimizer(components, maximum_file_bytes)` reports oversized, unsigned and duplicate-signature records. It never rewrites source files.
- `signature_radar(baseline, current)` compares caller-supplied snapshots for additions, content changes, metadata drift (owner/path/dependencies/effects/targets), removals, unchanged records and unsigned components.
- `snitch_scan(baseline, current)` exposes that comparison as an explicit change-integrity scan; it is not a background watcher or network monitor.
- `watchdog_report(baseline, current)` highlights changed/removed protected records, protection downgrades and metadata drift, and requires review.
- `cross_compile_plan(components, target)` admits only components that explicitly declare a matching target. It does not invoke a compiler.
- `driver_adaptation_plan(components, target_os, target_abi)` emits review-only ABI plans for driver-contract records. It never installs, loads or modifies a driver.
- `documentation_draft(component)` emits a deterministic Markdown draft from declared component fields and marks unavailable purpose/interface information explicitly.
- `documentation_plan(components)` detects missing descriptions/document references and returns drafts plus suggested sections. It does not write files.

## Safety and ownership

The library is deliberately analysis-only. It does not:
- execute imported files, shell commands, build tools or third-party scripts;
- delete, rewrite, rename, compress or merge user files;
- discover files outside an inventory supplied by the host;
- hash actual files or authenticate source provenance;
- install, load, update or sign drivers;
- grant filesystem, process, network, device or unsafe effects;
- claim a target is buildable merely because a target string is declared.

The host must collect and hash files through a bounded, permissioned adapter, then pass the records to Reaper. Native mechanisms and hardware measurements belong in Pytyliki; OS/boot/driver integration belongs in Duck OS; device/package evidence belongs in OPlague; audio algorithms and offline rendering belong in VentuSample; merge policy remains fail-closed in SAM. Repository Fabric may coordinate their declarations but does not take over those implementations.

## Run

```sh
python -m reaper --check tests/repository_fabric_v1.rpr
python -m reaper tests/repository_fabric_v1.rpr
python -m reaper --engine vm tests/repository_fabric_v1.rpr
python -m unittest tests.test_repository_fabric -v
```

The test fixture covers valid and invalid descriptors, duplicate IDs, path traversal, dependency graph metrics, dead-code candidates, resource adaptation, bundle/monolith plans, file optimization, signature changes, protected-source alerts, target admission, driver ABI planning and documentation gaps.
