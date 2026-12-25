# Python dependency inventory v1

**Snapshot:** `main` at tree `d8f4616c38e3dceda03e5371896d97173bda9e79`, captured 2026-12-25.  
**Tracked Python files:** 772.  
**Inside `reaper/`:** 265.  
**Outside `reaper/`:** 507.

The complete path/blob inventory is recorded in `migration/reaper-python-dependency-inventory.v1.json`. Its Git tree SHA pins the exact file set used for these counts.

## Inventory boundaries

The manifest records each tracked `.py` path, Git blob SHA, byte count, whether it is inside the `reaper/` package, and a provisional role inferred from its path. Role counts are:

- `application`: 22
- `example-or-benchmark`: 2
- `library-or-service`: 27
- `reaper-package-runtime-or-compiler`: 243
- `test-or-conformance`: 402
- `tooling-or-ci`: 76

These classifications are navigational metadata, not proof of runtime reachability. A full dependency audit still needs import/AST resolution, dynamic import discovery, executable entrypoint tracing, command registration, subprocess calls, CMake references, workflow references, package metadata and generated/vendored ownership analysis.

## Current Python execution surfaces observed in the repository

- `pyproject.toml` requires Python 3.10+ and setuptools 68+, exports the public `reaper` CLI through `reaper.cli:main`, and exports Studio, LSP, DAP, compatibility, package, neural and application entrypoints.
- `reaper/__main__.py` imports the Python `reaper.cli.main` function.
- CMake has Python-dependent web package/WASM generation options and many Python-driven CTest registrations when an interpreter is found.
- The focused bootstrap workflow still installs the Python reference host to run Reaper-authored test files.
- The current native Python-absent workflow builds the C17 `reaper-c` frontend and its test suite. It does not yet build or execute `selfhost/compiler.rpr` from a Reaper seed.
- The CMake-only reproducibility preflight added with this inventory removes one Python-only CTest driver from the no-Python path; the original `scripts/bootstrap_check.py` remains for compatibility until all callers are migrated.

## Reconciliation with older counts

The repository's older `.architecture/source-inventory.v1.json` reports 732 Python files, while `.migration/reaper-only-source-inventory.v1.json` records 455 Python files in its broader, earlier migration snapshot. They have different capture trees and scope. For this inventory, the authoritative count is the 772 tracked `.py` blobs at the tree SHA above.

## Runtime and CI entrypoints

The companion file `migration/python-runtime-surfaces.v1.json` records the current packaging/runtime entrypoints, build backend, optional dependencies, CMake's Python-gated build/test surfaces and the workflow paths found by searching for `actions/setup-python`.

The packaging contract declares Python `>=3.10`, `setuptools.build_meta` with `setuptools>=68`, 20 console entrypoints and 1 GUI entrypoint. The `rvoid` optional extra declares `numpy>=1.24` and `torch>=2.2`.

An exact GitHub Code Search for `actions/setup-python` returned 92 tracked-file matches, including 88 workflow paths and 4 non-workflow paths. The search snapshot is recorded in the runtime-surface manifest; it is a discovery result, not a complete proof of every shell invocation of Python or pip.

## Migration policy

Do not delete or rename any Python file based on this inventory alone. Migrate one execution surface at a time, retain differential fixtures, update the manifest after each change, then remove a Python dependency only when the corresponding native implementation and Python-absent CI proof both exist.
