# Original Function Source Audit

## Purpose

`original_audit.c` is a C11 source and manifest scanner with no third-party runtime dependencies. It inventories source/configuration files and emits JSON Lines containing file records and line-level references that may cross process, network, storage, framework, native-library, build-system or platform boundaries.

Findings are **review candidates**, not proof that a line is an active third-party runtime dependency. Comments, examples, test code and unreachable code can match. The `scope` field separates paths that look like tests/fixtures from production/shared paths.

## Build and run

```sh
cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror \
  tools/original-audit/original_audit.c -o original-audit

./original-audit --root . --repo Reaper --output audit.jsonl
```

No Python, package manager, database, framework or third-party C library is needed by the scanner. It uses POSIX directory traversal and standard C facilities; the fleet workflow runs on Ubuntu Linux.

## Coverage

The scanner traverses regular files below the repository root while excluding source-control data, package caches, generated build trees and vendored trees. It skips files larger than 64 MiB and drops individual lines that exceed the fixed 64 KiB scan buffer, avoiding unbounded line-buffer growth. It records C/C++, Rust, Python, JavaScript/TypeScript, Go, C#, Java, Kotlin, Swift, PHP, SQL, shell, Lua, Zig, Haskell, Erlang, Reaper and assembly source. It also inspects selected build manifests and JSON/TOML/YAML/CMake/UI configuration files.

Detected candidate classes include language imports and C/C++ headers; dynamic native-library loading (`ctypes`, `dlopen`, `LoadLibrary`); process spawning and shell execution; HTTP/socket clients; SQLite/PostgreSQL; Tk, Qt, Slint, GTK and egui; Z3/SMT; CMake package/source/link declarations; package declarations and remote sources; first-party Reaper bridges; Pytyliki DSP compatibility reuse; and selected OS, kernel and firmware APIs.

## Limitations

This is not a compiler, linker, call-graph engine, SBOM generator or vulnerability scanner. It does not fully parse languages, expand macros, resolve symbols, follow dynamic dispatch, resolve lockfiles, inspect binaries, review licenses or recursively resolve transitive packages. It can miss aliases, generated code, indirect calls, plugin discovery, build scripts or calls hidden in macros. It can over-report comments and examples.

Every candidate must be reviewed at its exact source location and in its real build/release path. Runtime, build-time, development/test, platform-contract, interoperability and first-party shared dependencies must remain separate classes. External standards and OS APIs are not ordinary drop-in packages: internal implementations still have to satisfy their published contracts.

No dependency may be removed until all production call sites and release paths are migrated and the replacement passes applicable differential, boundary, malformed-input, resource-exhaustion, fuzz/property, sanitizer, cross-platform and performance tests.

## Fleet workflow

`.github/workflows/original-functions-audit.yml` clones the nine repositories available in the initial audit, builds this scanner, and writes one JSONL inventory per repository plus a summary into `audit-reports/latest/` on the current Reaper audit branch. The Reaper checkout uses the triggering audit ref; peer repositories are read from `main`. The resulting snapshot is a lexical source-level inventory, not proof of a completed semantic audit.

## Acceptance checks

`test_original_audit.sh` creates a bounded fixture with known imports and API boundaries, compiles the scanner with warnings as errors, checks the expected classifications, confirms that vendored content is excluded, and verifies that oversized files and overlong lines are handled within the scanner's configured bounds. The fleet workflow must finish with zero traversal/I/O errors for every repository.
