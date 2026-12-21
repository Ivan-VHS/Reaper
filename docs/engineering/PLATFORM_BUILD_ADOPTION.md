# Platform build adoption: Reaper

Reaper language ecosystem with Python host/runtime verification, a C17 bootstrap path and Node validators. Existing ci.yml owns the detailed language/runtime contract; the shared gate adds an OS matrix to Python package and unit-test checks.

## Gate configuration

- Shared workflow: [SAM reusable cross-platform build gate](https://github.com/Ivan-VHS/SAM/blob/main/.github/workflows/reusable-cross-platform-build.yml)
- Canonical checklist: [100 application improvements + 100 release/build actions](https://github.com/Ivan-VHS/SAM/blob/main/docs/standards/ENGINEERING_AND_RELEASE_200.md)
- Trigger: pull requests to `main`, pushes to `main`, and manual dispatch.
- Native matrix: Ubuntu 24.04, Windows Server 2022 and macOS 14.
- Release publishing remains in this repository's existing release workflows; this gate never publishes a release.

## Acceptance and limitations

A platform is accepted only after its native runner completes configure/build/tests. A workflow definition alone is not evidence of support. The initial shared matrix does not claim ARM64, Android or iOS coverage. Signing, notarization and store publication require protected credentials supplied by the repository owner. No product-runtime implementation is changed by this gate; feature work is tracked against the canonical A001–A100 checklist.
