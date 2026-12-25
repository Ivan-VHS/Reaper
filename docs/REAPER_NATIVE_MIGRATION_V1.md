# Native runtime cutover v1: Python exit contract

**Status:** migration contract and gates defined; full cutover is not yet complete.  
**Target:** Reaper language + native C17 runtime/toolchain.  
**Rule:** migrate behavior, not Python syntax. Do not mechanically translate Python tokens into .rpr.

## Goal

Remove the Python interpreter, Python package manager, Python-only build steps and Python-authored production tooling from the Reaper delivery path. Reaper becomes its own implementation language and host toolchain. Native C17 is the bootstrap and systems boundary; .rpr modules express the portable application logic. The final developer and release workflows must build, test, package, lint and run without Python installed.

This is an implementation target, not a claim that the present native backend already supports the complete Reaper language. The current C17 executable supports a deliberately small expression slice. Python removal is blocked until the native implementation covers every shipped language and tool contract.

## Target architecture

    .rpr / .ka source
           |
           v
    native lexer -> parser -> canonical typed AST -> checked IR
           |                                      |
           |                                      v
           |                               native bytecode VM
           |                                      |
           +------------------------------> native AOT backend
                                                  |
                                      static executable / shared ABI
                                                  |
                   +------------------------------+-------------------+
                   |              |               |                   |
              CLI / REPL       LSP / DAP      Studio host         tool APIs
                   |              |               |                   |
                   +--------------+---------------+-------------------+
                                          |
                              bounded host capability ABI
                     (FS, process, JSON, SQLite, time, concurrency,
                                  network, crypto)

The native host ABI must keep privileged operations explicit. A Reaper program receives only the capabilities granted by its caller; native execution is not automatically a sandbox.

## Required parity gates

1. **Language semantics:** grammar, lexical aliases, type rules, evaluation order, integer overflow, collections, functions, modules, imports, exceptions, ownership/effects, async and deterministic error codes.
2. **Runtime:** values, strings/Unicode, collections, iterators, maps, JSON, bounded memory, allocator, file I/O, process execution, time, concurrency, cancellation and deterministic resource limits.
3. **Toolchain:** compiler, linker integration, package/manifest resolver, formatter, linter, test runner, code generation and reproducible packaging.
4. **Developer surfaces:** CLI, REPL, Studio host, LSP, DAP, debugger, diagnostics, plugin ABI and migration of every Python-backed command.
5. **Conformance:** every existing fixture and public example runs against the native runtime. Differential tests compare the current runtime and native implementation until the old runtime is deleted. Native-only release is allowed only after zero unexplained mismatches.
6. **Bootstrap:** a clean machine with C17 compiler + CMake + Git builds the compiler and its test tools without Python, pip, setuptools, wheel, PyInstaller or Python-based generators.

## Migration sequence

| Stage | Work | Exit condition |
|---|---|---|
| N0 Inventory | enumerate .py, imports, entry points, dependencies, CI actions, packaging, docs and generated artifacts | machine-readable inventory is complete |
| N1 Native foundation | canonical typed IR, value model, VM, diagnostics, allocator and host capability ABI | native runner covers the declared core subset |
| N2 Runtime parity | modules, strings, collections, maps, errors, I/O, JSON, process and concurrency | conformance fixtures pass; unsupported cases are explicit |
| N3 Toolchain | Reaper-authored test runner, formatter, linter, generators, package builder and compiler driver | clean native-only CI run succeeds |
| N4 Product migration | move each Python module by behavior into .rpr + native adapters; port Studio/LSP/DAP | no production command starts Python |
| N5 Cutover | remove Python package metadata, workflows, scripts and runtime bundle | release/test matrix runs with Python absent |
| N6 Deletion | remove legacy Python implementation and temporary differential harness | repository has no required Python source/runtime |

## Repository-wide rules

- No new production .py modules, Python package dependencies, setup.py, pyproject.toml build backends, requirements files, pip install, python -m, actions/setup-python or PyInstaller dependencies may be added.
- During migration, existing Python files are legacy compatibility inputs only. They remain until their Reaper/native replacement has passing behavior tests.
- Preserve public CLI flags, output schemas, exit codes, diagnostics, file formats, safety limits and deterministic ordering.
- Prefer one canonical .rpr implementation with a native C17 adapter where OS or hardware APIs require it. Do not duplicate business logic across C, Rust and Reaper.
- Keep generated files generated from canonical Reaper sources or versioned data. Generated C is not a second semantic source.
- Never delete old implementation before replacement tests and release packaging pass.
- Reports must distinguish implemented, partial, planned and unsupported.

## Current baseline and known blockers

- The repository already has a C17 lexer/parser/IR path, a typed-IR verifier/emitter and the reaper-c executable.
- `reaper-c --check-program` exposes the C17 complete-program frontend through parser, checked HIR, verified MIR and verified LIR. `--emit-asm --target dak-dabi64-v1` emits code for a narrower scalar/control-flow subset. Neither command is a complete general-purpose runtime or proof of whole-language parity.
- The current pyproject.toml defines the primary CLI, LSP, DAP, Studio and multiple host tools as Python entry points.
- scripts/verify-all.sh currently requires Python 3.10–3.12 and uses Python for tests, validators, examples and wheel packaging.
- The plugin contract currently permits trusted in-process Python extensions. Native plugin ABI and capability enforcement must exist before those extensions can be removed.
- The conformance documentation itself states that the Python harness is a migration tool; the long-term suite must be runnable from Reaper-authored tooling.

## Implemented migration tooling

The migration branch now includes a standalone native C17 inventory utility:

- `reaper-python-exit-audit` reads NUL-delimited tracked paths from `git ls-files -z`.
- It reports Python source files, package metadata, CI workflow commands, build-script references and bundled-runtime markers.
- It bounds path and file sizes, rejects absolute paths and parent-directory traversal, and never executes inspected files or invokes Python.
- `--strict` is the future cutover gate; the current repositories are expected to report blockers while migration is in progress.
- CMake builds the utility and registers native unit/self-tests with CTest.
- `.github/workflows/native-python-absent.yml` configures CMake with Python discovery disabled in a Debian container that verifies neither `python` nor `python3` exists.

Run locally after building:

```sh
git ls-files -z | build/reaper-python-exit-audit --root .
build/reaper-python-exit-audit --self-test
```

This is a real N0 inventory gate, not a language-runtime replacement. It does not yet remove existing Python services or establish full native runtime parity.

## Stage-0 regression gates

The bootstrap migration must not proceed on top of a broken reference-host baseline. The stage-0 regression suite therefore pins three prerequisites:

- the CLI parser can be constructed and the operator listing modes remain mutually exclusive;
- the shared host parser accepts function, loop and nested brace-delimited blocks through one `_block` entry point;
- `selfhost/compiler_pipeline.rpr` executes to completion and emits both compiler-pipeline golden markers.

The tests are compatibility gates for the current reference host. They still run through the Python reference runtime and are **not** evidence of a Python-free bootstrap. The separate native C17 and Python-absent workflows remain the only evidence for their explicitly bounded native targets.

## Definition of done

A fresh environment with no Python executable can clone the repository, configure/build Reaper, run all tests and examples, build Studio/CLI artifacts, generate release packages, and verify checksums. CI must prove this in a dedicated Python-absent job. A separate repository scan must report zero required Python runtime/build surfaces. A successful CMake build alone is not sufficient evidence.
