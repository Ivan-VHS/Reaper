# Reaper — flow-first programming language and compiler toolchain

Reaper is a flow-first programming language with its own `.rpr` syntax, typed program semantics, contract checks, source-aware diagnostics and a Python reference runtime. It makes data movement, state changes and effect boundaries explicit; its native C17 compiler path is a separately qualified, partial implementation.

[![Reaper CI](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml)
[![Desktop Build](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml)
[![CodeQL](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml)

## Language overview

Reaper is intended for developers who need inspectable control and data flow, explicit contracts, bounded execution and compiler behavior that can be checked against a conformance corpus.

### Core language features

- **Flow composition:** the `::` operator expresses ordered data transformations.
- **Typed contracts:** supported constructs include preconditions, postconditions and state invariants.
- **Explicit effects:** I/O, state and privileged operations have declared contracts and ownership.
- **Diagnostics:** stable diagnostic codes and source locations support CLI, editor and automation workflows.
- **Execution surfaces:** reference interpreter, tree-walk and VM engine options, with native C17 support limited to its verified subset.
- **Ukrainian source profile:** KA uses `.ka` files, Ukrainian keywords and Unicode identifiers on the same canonical language semantics.

### Minimal `.rpr` example

```rpr
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4, 5]
make doubled := values :: map(double)
emit doubled
```

### Ukrainian KA example

```ka
нехай число := 21
функція подвоїти(значення) {
    повернути значення * 2
}
вивести подвоїти(число)
```

See [KA source profile](docs/KA_UKRAINIAN_CODING_PROFILE_V1.md) and [runnable KA example](examples/ka_basics.ka).

## Toolchain and implementation status

| Component | Current scope | Maturity boundary |
|---|---|---|
| Lexer, parser and semantic checks | Supported language slice and static diagnostics | Defined by the Semantic Core and conformance cases |
| Python reference runtime | Reference execution semantics and bounded runtime controls | Primary behavioral reference |
| CLI and REPL | Run, check, inspect and report | Commands are exposed by the Python package |
| Reaper Studio | Windows developer workspace | UI availability does not imply backend feature parity |
| LSP and DAP | Editor protocol endpoints | Feature support is tracked independently |
| Native C17 compiler | Lexer, expression AST, checked typed IR and limited lowering | Partial; not full language, object, ABI or runtime parity |
| VOLT//15 native backend | Intrinsic-gated native backend subset | Does not imply general-purpose native code generation |

A successful check or test establishes only the cases exercised by that implementation and target. A C17 build is not evidence of complete `.rpr` compatibility or operating-system execution.

## Requirements

- Python 3.10 or newer for the package and reference runtime.
- CMake 3.16 or newer for the native C17 build.
- A C17-capable compiler for native targets.
- Git.

## Install and run

Install the editable package from the repository root:

```sh
python -m pip install -e .
```

Check the starter source file without executing it:

```sh
python -m reaper --check examples/flow.rpr
```

Open the Windows developer environment:

```sh
reaper-studio
```

To launch the desktop entry point directly from the repository checkout:

```sh
python reaper_desktop.py
```

Run the repository verification target:

```sh
make verify-all
```

The verification script is maintained in [scripts/verify-all.sh](scripts/verify-all.sh). It is the repository-level verification entry point; check its output and the CI workflow for the exact targets exercised on the current commit.

## CLI reference

| Command or option | Purpose |
|---|---|
| `python -m reaper <file.rpr>` | Execute a source file in the reference runtime |
| `--check` / `--lint` | Parse and run static type analysis without executing source |
| `--syntax-only` | Limit checking to lexer/parser validation |
| `--engine treewalk` / `--engine vm` | Select the reference execution engine |
| `--json` | Emit structured result and diagnostic output |
| `--profile` | Report elapsed time and interpreter steps |
| `--steps N`, `--items N`, `--text-length N` | Set reference-runtime resource limits |
| `--emit-c PATH` | Emit the checked native C17 subset |
| `--native PATH` | Compile the checked native subset to a host executable |
| `--target host` / `--target windows-x64` | Select the supported native target profile |
| `--capsule-root PATH` | Opt in to local Capsule snapshot storage |

Use `python -m reaper --help` for the full option list. Native compilation accepts only the implemented subset. Native FFI loading is opt-in through `--allow-native-ffi` and should be used only with trusted libraries.

## Architecture

```text
.rpr / .ka source
       │
       ▼
lexer → parser → AST → semantic checks
                           │
              ┌────────────┴────────────┐
              ▼                         ▼
      Python reference runtime    native C17 subset
              │                         │
              └──── diagnostics / execution evidence
```

The Python reference runtime defines current behavioral semantics. The native C17 path is developed against explicit conformance gates and must not be assumed equivalent outside its implemented subset. Hardware and DAK integrations are contracts/adapters with their own maturity and permission boundaries.

## Documentation and conformance

- [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md)
- [Feature matrix](docs/FEATURES.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Conformance corpus](conformance/README.md)
- [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md)
- [Studio guide](docs/REAPER_IDE.md)
- [Documentation index](docs/README.md)

## Contributing and license

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing syntax, semantics, IR, runtime or backend contracts. Report security issues through [SECURITY.md](SECURITY.md). Reaper is distributed under [Apache-2.0](LICENSE).
