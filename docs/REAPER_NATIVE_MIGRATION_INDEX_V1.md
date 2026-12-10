# Reaper-native Python exit: repository index

The machine-readable source of truth is ../migration/python-exit.v1.json. This index records the first-pass scope; it is not a claim that the Python cutover has already happened.

| Repository | Initial migration target | State |
|---|---|---|
| Reaper | Native C17 VM/AOT, native CLI/LSP/DAP/Studio, Reaper-authored tooling | Blocked by language/runtime parity |
| OPlague | Reaper inspection policy + Rust Windows adapters + native desktop | Contract added; not migrated |
| Kaskad | Reaper K3 semantics + C11 exact arithmetic + native Workbench | Contract added; not migrated |
| Ynifed | Reaper contracts + C11 archive API + solver adapter | Contract added; not migrated |
| DAK | Reaper host policy + C/C++/Rust platform adapters | Contract added; not migrated |
| Pytyliki | Keep C11 engine; replace Python desktop packaging with native build | Contract added; not migrated |
| VentuSample | Keep C11/C++20 audio engine; audit non-engine scripts | Inventory required |
| MEMENTO | Keep native C11 RIFT API and Qt desktop; audit tooling | Inventory required |
| SAM | Keep Reaper canonical policy and existing adapters; audit CI/tests | Inventory required |

## Cutover policy

1. Do not perform blind search-and-replace of the word Python.
2. Convert each Python-owned behavior into a Reaper module or a bounded native adapter.
3. Maintain versioned golden fixtures and compare outputs during transition.
4. Keep kernel, driver, hardware and real-time audio paths native.
5. Remove Python package metadata, build actions and runtime payloads only after each repository passes a Python-absent CI job.
6. Keep the migration status honest: contract/specification work is not implementation parity.

## Global completion gate

All nine repositories must pass clean build, test and release workflows on runners with Python unavailable. Their packaged artifacts must contain no Python interpreter, standard library, site-packages, Python DLL or PyInstaller bootloader. The inventory must show no required .py application source, Python package metadata, setup-python workflow or pip invocation.
