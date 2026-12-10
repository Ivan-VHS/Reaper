# Reaper-native Python exit: repository index

The machine-readable source of truth is ../migration/python-exit.v1.json. All nine accessible repositories now have native Python-absent build/test gates for at least part of their native stack; CI results are still pending. This index records implementation progress, not a completed Python cutover.

| Repository | Initial migration target | State |
|---|---|---|
| Reaper | Native C17 VM/AOT, native CLI/LSP/DAP/Studio, Reaper-authored tooling | C17 inventory audit + Python-absent CI added; full parity blocked |
| OPlague | Reaper inspection policy + Rust Windows adapters + native desktop | Rust-core Python-absent CI added; not migrated |
| Kaskad | Reaper K3 semantics + C11 exact arithmetic + native Workbench | C11 Python-absent CI added; not migrated |
| Ynifed | Reaper contracts + C11 archive API + solver adapter | C11 Python-absent CI added; not migrated |
| DAK | Reaper host policy + C/C++/Rust platform adapters | C11 Python-absent CI added; not migrated |
| Pytyliki | Keep C11 engine; replace Python desktop packaging with native build | C11 Python-absent CI added; not migrated |
| VentuSample | Keep C11/C++20 audio engine; audit non-engine scripts | C11/C++20 Python-absent CI added; not migrated |
| MEMENTO | Keep native C11 RIFT API and Qt desktop; audit tooling | Root CTest + C11 Python-absent CI added; not migrated |
| SAM | Keep Reaper canonical policy and existing adapters; audit CI/tests | Contract added; native CI gate pending |

## Cutover policy

1. Do not perform blind search-and-replace of the word Python.
2. Convert each Python-owned behavior into a Reaper module or a bounded native adapter.
3. Maintain versioned golden fixtures and compare outputs during transition.
4. Keep kernel, driver, hardware and real-time audio paths native.
5. Remove Python package metadata, build actions and runtime payloads only after each repository passes a Python-absent CI job.
6. Keep the migration status honest: contract/specification work is not implementation parity.

## Global completion gate

All nine repositories must pass clean build, test and release workflows on runners with Python unavailable. Their packaged artifacts must contain no Python interpreter, standard library, site-packages, Python DLL or PyInstaller bootloader. The inventory must show no required .py application source, Python package metadata, setup-python workflow or pip invocation.

## Implemented native gates

- Reaper contains the C17 `reaper-python-exit-audit` tool, unit/self-tests and a Python-absent native build workflow.
- OPlague tests the Rust inspection crates in a Rust toolchain container without Python.
- Pytyliki, Kaskad, Ynifed, DAK and VentuSample each have CMake native build/test workflows with Python discovery disabled.
- MEMENTO now includes CTest at the root and has a native C11 Python-absent workflow.
- SAM has Python-absent jobs for its C11 neuro core, shell adapter tests, Go adapter and Rust adapter; the Reaper policy check remains a future native-runtime gate.

These workflows are present on migration branches. Their pass/fail state must be taken from GitHub Actions results; a workflow file being committed does not constitute a passing build.
