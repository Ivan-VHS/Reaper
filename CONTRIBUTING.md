# Contributing to Reaper

Reaper is a flow-first programming language with a Python reference runtime and native tooling. Keep the grammar, interpreter, native implementation, LSP and DAP contracts aligned.

## Source of truth

- Language behavior: the Semantic Core, grammar profile and conformance corpus.
- Native targets: `CMakeLists.txt`; native shortcuts: `Makefile`.
- Python compatibility package metadata: `pyproject.toml`.
- Versioned interfaces: schemas and public headers in `include/`.
- Architecture decisions: [docs/adr/](docs/adr/README.md); mathematical references: [math/](math/README.md).

Use [engineering governance v1](docs/ENGINEERING_GOVERNANCE_V1.md) for the complete SSOT, file-hygiene, evidence and release policy. Update the owning source first and synchronize its README/CONTRIBUTING/CI consumers in the same PR.

## Before opening a pull request

1. File a focused issue with a minimal `.rpr` example and the exact command or editor action.
2. Treat source files as untrusted input. Preserve parser, instruction, collection, text, heap and open-resource limits.
3. Do not describe a reserved token or roadmap entry as executable until parsing, runtime behaviour and tests all exist.
4. Keep diagnostic codes stable. Add a new code instead of repurposing an old one, and update `docs/errors/DIAGNOSTICS.md`.
5. Keep FFI disabled unless a user explicitly opts in.

## Local verification

```sh
python -m unittest discover -s tests -v
python -m reaper --explain RPR-E0013
```

If native components change, also configure and run the repository's CMake test targets.

## Architecture decisions and mathematical traceability

Add or update an ADR when changing semantic authority, compiler-stage ownership, canonical IR, backend boundaries, public ABI or dependency direction. Use `@math-ref MATH-REAPER-<DOMAIN>-<NNN>` only for non-trivial algorithms and invariants; every reference must resolve to assumptions, pre/postconditions, resource bounds, owning code and tests. Tests are finite evidence, not universal proofs.

## Pull request expectations

Explain grammar and compatibility impact, resource bounds, diagnostics and test coverage. Include a short source example when syntax changes. Do not use issue-closing keywords in PR descriptions; maintainers close issues after review.

## Shared report format

To wrap an existing JSON result in the common report metadata contract, run python tools/report_envelope.py --tool reaper --version VERSION < result.json. Keep the tool-specific result unchanged. Tests live in tests/test_report_envelope.py.

## Naming review

For a naming change, follow [the Infernal naming standard](docs/INFERNAL_NAMING_STANDARD.md). Include the current name, A/B/C alternatives, selected canonical name (or a reason to retain the existing name), semantic rationale, compatibility impact and exact verification evidence in the PR. Keep naming-only changes focused and do not silently break public, persisted or cross-repository contracts.
