# NEXT-10 — Reaper package toolchain v1

**Task:** close the first offline-first source-package lifecycle  
**Branch:** \`feat/package-manager-v1-20261220\`  
**Base:** \`main\` at task start  
**Scope:** manifest, local dependencies, lock, deterministic bundle, cache installation and verification

## Known / Inferred / Unknown

- **Known:** the semantic migration roadmap marks the package manager as not started; a Reaper-authored package/lock validator exists but does not resolve, archive or install packages.
- **Known:** Reaper already has SHA-256 C17 primitives and a CMake/CTest native test suite.
- **Inferred:** local path dependencies are the safest first resolver because they require no ambient network or registry trust.
- **Unknown:** the future package registry, signature format, package source search-path integration and published artifact compatibility policy.

## Rolling horizon

| # | Deliverable | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Strict package manifest and explicit file allowlist | Defines package identity and input boundary | Positive, malformed, duplicate-key, traversal and SemVer tests | Keep v1 smaller than TOML/registry ambitions | High | In progress |
| 2 | Deterministic local dependency graph | Manifest and safe relative paths | Nested dependency, cycle, missing path and conflict tests | Reject ambiguity instead of silently choosing | High | In progress |
| 3 | Versioned lockfile with content identity | Stable dependency graph required before packaging | Repeated lock generation is byte-identical; stale source rejected | Canonicalize JSON and edge ordering | High | In progress |
| 4 | Shared package-tree hash contract | Needed for cross-host integrity | Python and C17 produce the same golden digest | Keep hashing independent of filesystem traversal | High | In progress |
| 5 | Reproducible .rpk bundle | Requires verified lock and tree hashes | Two packs have identical bytes; archive exact-set validation | Normalize ZIP timestamps, modes and order | High | Predicted |
| 6 | Safe atomic cache installation | Requires verified artifact | Zip-slip/tamper rejection, atomic promotion and idempotent reuse | Stage on same filesystem; reject invalid collisions | High | Predicted |
| 7 | CLI and Python package distribution entry | Expose useful user workflow | CLI smoke tests and entry point metadata | Preserve Python 3.10 compatibility | High | Predicted |
| 8 | CMake/CTest and CI registration | Make native and Python evidence repeatable | Focused C and Python CTest cases pass | Avoid increasing unrelated test scope | High | Predicted |
| 9 | Spec, schema, examples and migration ledger | Contracts must match behavior | Commands, format and explicit limits documented | Do not claim registry/signature support | High | Predicted |
| 10 | Final diff review and independent CI | Only evidence can promote maturity | PR checks pass; clean status and reviewable PR | Report unavailable checks as unverified | Medium | Predicted |

## Execution notes

Do not mark an item Verified until its exact acceptance gate has been run. The package tree C ABI accepts precomputed digests; the filesystem-owning package manager is responsible for file allowlists and source reads. The Python and C implementations must share the same golden vector before claiming parity.
