# Contributing to Reaper

Reaper is a flow-first programming language with a Python reference runtime and native tooling. Keep the grammar, interpreter, native implementation, LSP and DAP contracts aligned.

## Source of truth

- Language behavior: Semantic Core, grammar profile and conformance corpus.
- Native targets and test registration: CMakeLists.txt; shortcuts: Makefile.
- Python compatibility package metadata: pyproject.toml.
- Public interfaces: versioned schemas and headers under include/.
- Architecture decisions: docs/adr/; mathematical references: math/.

See [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md). Update the owning source first and synchronize README, docs and CI in the same PR.

## Architecture decisions and mathematical traceability

Use ADRs when changing semantic authority, compiler-stage ownership, Canonical IR, backend boundaries, public ABI or dependency direction. Use `@math-ref MATH-REAPER-<DOMAIN>-<NNN>` only for non-trivial algorithms/invariants, with assumptions, bounds, owning code and conformance fixtures. Tests are finite evidence, not universal proof.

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

## Pull request expectations

Explain grammar and compatibility impact, resource bounds, diagnostics and test coverage. Include a short source example when syntax changes. Do not use issue-closing keywords in PR descriptions; maintainers close issues after review.

## Shared report format

To wrap an existing JSON result in the common report metadata contract, run python tools/report_envelope.py --tool reaper --version VERSION < result.json. Keep the tool-specific result unchanged. Tests live in tests/test_report_envelope.py.

## Naming review

For a naming change, follow [the Infernal naming standard](docs/INFERNAL_NAMING_STANDARD.md). Include the current name, A/B/C alternatives, selected canonical name (or a reason to retain the existing name), semantic rationale, compatibility impact and exact verification evidence in the PR. Keep naming-only changes focused and do not silently break public, persisted or cross-repository contracts.
