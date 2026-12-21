# Reaper engineering governance v1

## Authority and SSOT

| Topic | Source of truth |
|---|---|
| Product and language scope | root `README.md` and `project-contract.json` |
| Normative source-language behavior | Semantic Core v1, grammar profile and conformance corpus |
| Architecture and component boundaries | `docs/ARCHITECTURE.md`, architecture registries and [ADRs](adr/README.md) |
| Mathematical/algorithmic references | [math index](../math/README.md) and the linked normative specifications |
| Native build targets | root `CMakeLists.txt` |
| Python packaging/runtime metadata | root `pyproject.toml` |
| Native build shortcuts | root `Makefile` |
| CI checks | `.github/workflows/` |

Do not duplicate dependency versions or commands in independent documentation fragments. Change the owning file first, then update README/CONTRIBUTING and the workflow in the same PR. Do not infer support from a package version or CI matrix alone.

## Reproducible local verification

- `make build` — configure and build the native C17 targets.
- `make test` — build and run native CTest targets.
- `make verify-all` — run the staged repository-wide verification pipeline in `scripts/verify-all.sh`; the report is written to `build/verify-all/REPORT.md` by default.
- `python -m unittest discover -s tests -v` — retained reference-runtime suite.
- `python -m reaper --check examples/flow.rpr` — source validation for the documented reference slice.

These are repository entry points, not claims that Python, VM and native backend have complete semantic parity. Use the CI workflow for the full matrix and exact feature-specific fixtures.

## Architecture and naming

Use the accepted [ADRs](adr/README.md) for semantic authority, IR/backends and stage dependency direction. Public syntax, diagnostics, spans/SourceMap, serialized formats and DABI64/FFI contracts require explicit compatibility treatment. Naming changes follow [Ivan-VHS Naming Standard v1](IVAN_VHS_NAMING_STANDARD_V1.md) and include alternatives, semantic rationale and compatibility impact.

## Mathematical traceability

Use selective `@math-ref MATH-REAPER-<DOMAIN>-<NNN>` references for compiler algorithms, graph properties, resource accounting and numeric transformations. Each record states assumptions, pre/postconditions, complexity/bounds, owner and fixtures. The Semantic Core and versioned IR remain normative; comments or MathJax pages cannot change language meaning. Generated/property-style tests should use bounded deterministic fixtures and verify both positive and rejection behavior.

A property test can falsify an invariant for a finite case; it does not establish a universal theorem. In Kaskad-related work, keep formal proofs, finite exhaustive checks, numerical observations and implementation status as distinct evidence classes.

## Documentation and file hygiene

- UTF-8/LF/final newline are enforced by `.editorconfig` and `.gitattributes`.
- No generated binary, benchmark output, local secret, build tree or temporary file is committed as source.
- Markdown, YAML, JSON, XML, shell, Python and C/C++ checks run incrementally for changed files. Existing CI owns compiler conformance, native builds and schema/fixture validation.
- Code examples in documentation must use the canonical grammar and be executable through the documented command before being described as validated.
- Update affected documentation in the same PR as changes to behavior, grammar, public contracts, schemas, flags, configuration or build commands. When no doc update is needed, record the reason.
- Verify commands and links against the current source; passing prose/link checks does not prove factual accuracy or backend parity.

## Security, dependencies and releases

Secret scanning examines full history. Dependabot owns automated GitHub Actions and Python dependency update proposals. Review each update against the lock/build and semantic-conformance requirements; do not accept dependency churn blindly. CHANGELOG entries record released behavior and link to the relevant issue/contract/claim ID. Use Conventional Commits and SemVer for tagged releases.

## Merge policy

Existing verified auto-merge and ruleset policies remain authoritative. Auto-merge may be requested only after all required current-head checks and review requirements succeed. This standard does not remove human approval, bypass branch protection or claim that a checked-in ruleset JSON file directly changes GitHub's remote settings.
