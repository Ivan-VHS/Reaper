# Contributing to Reaper

Reaper is a flow-first language with a Python compatibility reference runtime and a separately evolving native C17 track. Keep syntax, semantics, diagnostics, runtime limits and language-service contracts aligned.

## Source-of-truth map

- Language behavior: the Semantic Core, grammar profile and conformance corpus.
- Native targets and test registration: `CMakeLists.txt`; native shortcuts: `Makefile`.
- Python compatibility package metadata: `pyproject.toml`.
- Public interfaces: versioned schemas and headers under `include/`.
- Architecture decisions: [docs/adr/](docs/adr/README.md); mathematical references: [math/](math/README.md).

Use [engineering governance v1](docs/ENGINEERING_GOVERNANCE_V1.md) for the complete SSOT, file-hygiene, evidence and release policy. Update each owning source first, then synchronize README, contributor guidance, documentation and CI consumers in the same PR.

## Architecture decisions and mathematical traceability

Add or update an ADR when changing semantic authority, compiler-stage ownership, canonical IR, backend boundaries, public ABI or dependency direction. Use `@math-ref MATH-REAPER-<DOMAIN>-<NNN>` only for non-trivial algorithms and invariants. Each reference must resolve to assumptions, preconditions/postconditions, resource bounds, owning code and conformance fixtures. Tests are finite evidence, not universal proofs.

## Before opening a pull request

1. For behavior changes, link the issue or record the concrete problem, a minimal `.rpr` example and the exact command or editor action that reproduces it.
2. Treat source files as untrusted input. Preserve parser, instruction, collection, text, heap and open-resource limits.
3. Do not describe a reserved token, registry entry or roadmap item as executable until parsing, runtime behavior and relevant tests all exist.
4. Keep diagnostic codes stable. Add a new code instead of repurposing an old one, and update `docs/errors/DIAGNOSTICS.md`.
5. Keep FFI disabled unless a user explicitly opts in.
6. Apply [Ivan-VHS Code Style](docs/IVAN_VHS_CODE_STYLE.md), [Reaper Psychoporter 666](https://github.com/Ivan-VHS/DAK/blob/main/projects/reaper/docs/PSYCHOPORTER_666.md) and the shared [Psychoporter profile](https://github.com/Ivan-VHS/DAK/blob/main/docs/PSYCHOPORTER_CODE_STYLE.md). Preserve actual Reaper syntax, C/C++ idioms and the owning subsystem's formatter.
7. Cite only Constitution rules that materially apply. Keep CURRENT, TARGET and HOST requirements distinct.

## Documentation changes are part of implementation

Follow [the documentation compression and integrity standard](docs/DOCUMENTATION_COMPRESSION_STANDARD.md). Preserve language semantics, diagnostics, ABI/IR contracts, effects, resource limits and maturity evidence while removing repetition.

Update documentation in the same pull request whenever behavior, grammar, flags, configuration, schemas, public interfaces, build commands, diagnostics, platform support or operational procedures change.

For each affected document:

- State its purpose, intended reader, scope and applicable version or environment.
- Verify commands, paths, options, defaults, examples and output against source, tests, schemas or build manifests.
- Separate facts from recommendations, warnings, workarounds and planned work.
- Give task-oriented steps with prerequisites, expected results, verification and troubleshooting; include rollback or data-loss warnings for risky operations.
- Preserve the implementation maturity labels: specified, planned, partial, implemented and verified.
- Update the relevant documentation index/topic hub when adding, renaming or retiring a page.
- Update only the README locales affected by a user-visible change, while keeping their shared technical facts and section structure aligned.

When no documentation change is needed, explain why in the pull request. Never leave a known false instruction unmarked: correct it or point clearly to the current source.

## Local verification

~~~sh
python -m unittest discover -s tests -v
python -m reaper --check examples/flow.rpr
python tools/validate_markdown_inventory.py
python .github/scripts/check_readme_links.py
git diff --check
~~~

When native components change, also run `make build` and `make test`; use `make verify-all` for the staged repository-wide verification. If NOO TAH changes, run its Node.js compatibility workflow and tests. Report the commands actually run and their results; do not imply that an unrun check passed.

## Architecture decisions and mathematical traceability

Add or update an ADR when changing semantic authority, compiler-stage ownership, canonical IR, backend boundaries, public ABI or dependency direction. Use `@math-ref MATH-REAPER-<DOMAIN>-<NNN>` only for non-trivial algorithms and invariants; every reference must resolve to assumptions, pre/postconditions, resource bounds, owning code and tests. Tests are finite evidence, not universal proofs.

## Psychoporter 666 review gate

Use [Psychoporter 666](https://github.com/Ivan-VHS/DAK/blob/main/projects/reaper/docs/PSYCHOPORTER_666.md) as Reaper's normative code-style and engineering doctrine.

For each change:

1. Select only the rules that apply to the changed language layer, target and risk.
2. Check current grammar and feature maturity before using proposed syntax or claiming compiler support.
3. Review naming, data contracts, source spans, resource bounds, effects/capabilities, failure paths and tests.
4. Keep the pull request focused; record justified exceptions and compatibility impact.
5. Run `python tools/validate_psychoporter.py` to verify the constitution/profile structure.

The validator checks document integrity only. A passing result does not certify implementation quality or replace code review, unit/integration tests, native parity checks or hardware qualification. Do not force every rule onto every module.

When principles conflict, use this order: correctness and safety → public contract and compatibility → clarity → aesthetics.

## Pull request expectations

Explain grammar and compatibility impact, resource bounds, diagnostics, runtime behavior and test coverage. Include a short `.rpr` example for syntax changes. Do not promote partial native C17 behavior to full language support.

## Shared report format

To wrap an existing JSON result in the common report metadata contract, run `python tools/report_envelope.py --tool reaper --version VERSION < result.json`. Keep the tool-specific result unchanged. Tests live in `tests/test_report_envelope.py`.

## Independent approval

All non-trivial changes follow the [PNO independent approval protocol](docs/INDEPENDENT_APPROVAL_PROTOCOL.md). Automated CI success is not independent approval. Reviews count only when they attest the exact current head SHA, declare conflicts and identify concrete evidence. Reaper changes affecting language semantics, parser/lowering, canonical IR/Span, VM/bytecode, native backend, ABI/DABI, borrow/regions or MMIO/DMA/IRQ contracts use the high-assurance path in the PNO policy.

## Approval, budget and language policy

Follow [APPROVAL_BUDGET_LANGUAGE_POLICY_V1](docs/APPROVAL_BUDGET_LANGUAGE_POLICY_V1.md). C/C++/C# selection is module- and target-driven; keep current public ABI and ownership contracts. Non-zero spending remains disallowed until financial thresholds are explicitly configured. A green CI run is not independent approval.

## Shared Ivan-VHS style contract

Apply the shared [Ivan-VHS / Infernal Systems Manifesto](IVAN_VHS_STYLE_MANIFESTO.md) and repository [AI context](SYSTEM_CONTEXT.prompt). This shared layer supplements, and never weakens, this repository's local architecture, safety, security, licensing, API/ABI, source-of-truth and verification requirements. Reuse existing capabilities before introducing new subsystems; keep side effects, resource limits and maturity evidence explicit; update tests and documentation with affected contracts.

## Local shared-style check

Run the contract guard directly with `bash scripts/validate_ivan_vhs_style.sh`. For automatic local execution, install the development-only pre-commit tool and activate the repository hook:

```sh
python -m pip install pre-commit
pre-commit install
pre-commit run --all-files
```

The same repository-contract guard runs in GitHub Actions. Pre-commit is a development tool, not an application/runtime dependency.
