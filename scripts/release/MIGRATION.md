# Reaper release migration policy

## From 0.x to 1.0

The 0.x line is pre-GA. Do not infer stable language, CLI, ABI/DABI64, exit-code or JSON-diagnostic compatibility from a successful build.

Before 1.0.0:
1. Freeze the supported language/stdlib/API surface in the RC documentation.
2. Publish migration notes for every incompatible source, CLI, ABI or diagnostic change.
3. Run both positive and negative conformance fixtures for the old and new behavior.
4. Validate a clean install of the source package and every published platform artifact.
5. Keep unsupported compiler/backend slices explicitly marked PARTIAL or UNVERIFIED.

## After 1.0.0

- MAJOR changes may break syntax/semantics, ABI/DABI64, CLI exit codes or the JSON diagnostic schema. Publish a migration guide and compatibility matrix.
- MINOR changes add backward-compatible modules, APIs or explicitly opt-in flags.
- PATCH changes are compatible fixes and must include a minimal regression test.
- Deprecated syntax/flags receive a warning in at least one later MINOR or MAJOR release before removal.
- LTS fixes are backported to supported branches; every backport carries a source .rpr regression case and CI evidence.

## Golden expectation changes

Do not rewrite an expected diagnostic merely to make CI green. A golden update must state why the previous expectation is invalid, identify the semantic/API change, include a minimal reproducer, and be recorded in CHANGELOG.md with review approval.
