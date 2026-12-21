# Reaper offline package resolver v1

**Contract:** `reaper.package-resolution/offline-v1`  
**Implementation:** `selfhost/package_resolver.rpr`  
**Conformance:** `selfhost/package_resolver_tests.rpr`  
**Status:** implemented offline resolution slice; full package manager remains partial.

## Purpose

Resolve a fully locked package closure without network access. Reaper validates the root manifest and lock, reconciles a canonical package catalog against every locked identity, checks content digests against the local cache inventory, rejects dependencies outside the root closure and returns a deterministic dependency-first build order.

The resolver does not download packages, extract archives, write cache entries, execute package hooks, verify registry signatures or grant capabilities. Those are separate privileged or persistent operations and remain outside this slice.

## Catalog contract

Each catalog row is:

`[name, semver, sha256, source, dependency_names]`

The lock contains the complete resolved closure, including transitive packages, in canonical order. The catalog must have exactly one row per lock entry and the four identity fields must match at the same index. This makes the lock—not registry ordering or host filesystem enumeration—the ordering authority.

## Resolution pipeline

1. Validate `REAPER_PACKAGE_V1` and `REAPER_LOCK_V1` using the existing package contract.
2. Derive the root dependency names from the manifest and require the resolver's root list to match them exactly.
3. Validate every catalog row, package name, semantic version, SHA-256 shape, source and dependency name.
4. Reject duplicate package names, duplicate/self dependencies, missing transitive catalog entries and lock/catalog identity drift.
5. Require every locked digest to be present in the supplied local cache digest set.
6. Walk the root dependency closure and reject unreachable entries in the lock.
7. Build a graph with the root package and every locked package; use the Reaper module graph's deterministic topological resolver. Cycles and unknown dependencies fail closed.
8. Return `REAPER_PACKAGE_RESOLUTION_V1` with dependency-first order and the unchanged lock entries.

## Diagnostics

| Code | Meaning |
|---|---|
| `RPR-PKG-RES-0001` | Root manifest or lock invalid |
| `RPR-PKG-RES-0002`–`0008` | Catalog, identity or dependency-record invalid |
| `RPR-PKG-RES-0009`–`0010` | Root closure malformed or exceeds the bound |
| `RPR-PKG-RES-0011` | Root package appears as its own dependency |
| `RPR-PKG-RES-0012` | Offline digest is missing |
| `RPR-PKG-RES-0013` | Lock includes an unreachable package |
| `RPR-PKG-RES-0014` | Dependency graph is invalid, including cycles |
| `RPR-PKG-RES-0015` | Cache digest inventory is malformed, duplicated or over its bound |
| `RPR-PKG-RES-0016` | Resolver root dependencies do not match the package manifest |

## Acceptance

`selfhost/package_resolver_tests.rpr` covers a transitive closure, deterministic order, digest omission, lock/catalog tampering, duplicate roots, cycles and unreachable locked packages. CI executes the same Reaper program through both the tree-walk reference and bytecode VM.

## Explicitly not complete

This increment is not the complete package manager. Remaining work includes manifest/lock file I/O through explicit filesystem effects, content-addressed cache materialization, safe archive extraction, registry protocol, signature and provenance verification, version-range solving, conflict diagnostics, build-script sandboxing, package publishing and reproducible package builds. No network or filesystem authority is implicitly granted by the resolver.
