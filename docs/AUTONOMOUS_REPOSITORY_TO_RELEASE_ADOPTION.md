# Zero-Touch Repository-to-Release Adoption — Reaper

**Canonical policy:** [Ivan‑VHS Autonomous Repository-to-Release Standard](https://github.com/Ivan-VHS/DAK/blob/main/docs/AUTONOMOUS_REPOSITORY_TO_RELEASE_V1.md)

## Product lane

Reaper is a flow-first programming language with a Python reference runtime and a developing native C17 core. The repository owns language semantics, parser/runtime behavior, native implementation, developer tooling, public contracts and the reciprocal PytyRe integration boundary with Pytyliki.

## Existing automation to reuse

- `.github/workflows/ci.yml` — language conformance, reference-runtime/VM checks and native build/test paths.
- `.github/workflows/backend-engineering.yml` — backend/core evidence profile.
- `.github/workflows/project-contract.yml` — capabilities and interfaces.
- `.github/workflows/project-ladder.yml` — cumulative maturity gates.
- `.github/workflows/automation-roadmap.yml` — accepted automation and recovery policy.
- Existing native, language and integration workflows remain authoritative for their declared target.

## Release evidence

A release candidate must distinguish specification and reference semantics from native C17 behavior. It must bind parser diagnostics, execution tests, language conformance, native-core tests, ABI/FFI compatibility and relevant platform builds to the exact source commit. Cross-engine equivalence is claimed only for programs that are actually executed and compared under the same defined semantics.

## Backend boundary

The backend is the compiler/runtime execution path and native core, not the presence of syntax highlighting or an editor surface. Parsing is not execution; reference-runtime success is not native-core parity; an integration declaration is not a verified cross-repository ABI.

## Zero-touch blocker policy

The coordinator may plan and run safe language/build verification automatically. Public language or ABI changes, semantic ambiguity, incompatible peer-contract changes and unsupported platform claims require explicit review. Agent-driven source edits require an authorized provider, isolated workspace and independent CI evidence.
