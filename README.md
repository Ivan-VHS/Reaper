# Reaper

> **Product system:** [PRODUCT_SYSTEM.md](PRODUCT_SYSTEM.md)

**Главный центр приложения:** [Control Center](control-center/) · [Карта системы](CONTROL_CENTER.md).


[Build and verify](#build-and-verify) · [Product Portfolio Backend](docs/PRODUCT_PORTFOLIO_BACKEND_V1.md) · [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) · [Language features](docs/FEATURES.md) · [Conformance corpus](conformance/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Studio / IDE](docs/REAPER_IDE.md) · [Documentation index](docs/README.md)

**Visual atlas:** [Identity Profile](docs/visual-atlas/IDENTITY.md) · [Repository Atlas (SVG)](docs/visual-atlas/atlas.svg) · [Tooling Map (SVG)](docs/visual-atlas/TOOLING.svg). · [Studio Tactile Instrument System](docs/REAPER_STUDIO_TACTILE_HYBRID_V1.md)


**A flow-first language, semantic core and multi-surface compiler toolchain.**

Reaper is a programming language for expressing ordered data transformations, typed contracts and explicit effect boundaries. Source files use the .rpr extension. The Ukrainian KA source profile uses .ka files while sharing canonical language semantics.

[Project quality contract](docs/PROJECT_QUALITY_V1.md) · [Language features](docs/FEATURES.md) · [Полная спецификация языка](docs/REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md) · [Stream Processing profile](docs/REAPER_STREAM_PROCESSING_V1.md) (specified proposal) · [Intent Acquisition Framework v1](docs/INTENT_ACQUISITION_FRAMEWORK_V1.md) · [Architecture](docs/ARCHITECTURE.md) · [Studio and IDE](docs/REAPER_IDE.md)

## Reaper Studio — visual preview

![Reaper Studio IDE preview](assets/screenshots/reaper-studio.png)

## Desktop application

[**Download Reaper Studio — Windows x64**](https://github.com/Ivan-VHS/Reaper/releases)

The release ZIP contains the standalone Reaper Studio desktop IDE. Version tags (v*) trigger the Windows build and attach Reaper-Studio-windows-x64.zip to the GitHub Release. Reaper Studio runs the existing language runtime and keeps execution, debugging and editor interactions on their documented host paths.


## Language model

- **Flow composition:** the :: operator composes transformations in an explicit order.
- **Contracts:** supported constructs express preconditions, postconditions and state invariants.
- **Effects:** I/O, state changes and privileged operations have explicit boundaries.
- **Diagnostics:** stable diagnostic codes and source locations serve CLI and editor workflows.
- **Execution:** the Python reference runtime is the behavioral reference for the supported language slice.
- **KA profile:** Ukrainian keywords and Unicode identifiers map to the same canonical semantics.

Example:

~~~rpr
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4, 5]
make doubled := values :: map(double)
emit doubled
~~~

A construct not implemented by a particular backend must not be assumed to work merely because it parses in another tool.

## Implementation status

| Surface | Current role | Qualification boundary |
|---|---|---|
| Lexer, parser and semantic checks | Frontend for the supported language slice | Defined by semantic tests and conformance cases |
| Python runtime | Reference execution semantics | Primary behavioral reference |
| CLI and REPL | Check, run, inspect and report | Python package entry points |
| Reaper Studio | Tk desktop IDE for .rpr and .ka | IDE availability does not imply backend parity |
| LSP and DAP | Editor protocol services | Capabilities are tracked separately |
| Native C17 compiler | Checked IR and limited lowering path | Partial; not full language, ABI or runtime parity |
| VOLT//15 backend | Intrinsic-gated native subset | Not a general-purpose native backend |

A successful native build proves only the targets and cases exercised by that build. It does not establish full .rpr compatibility or parity with the Python reference runtime.

## Requirements and installation

- Python 3.10 or newer for the package and reference runtime.
- CMake 3.16 or newer and a C17-capable compiler for native targets.
- Git.

Install from the repository root:

~~~sh
python -m pip install -e .
~~~

Check a source file without executing it:

~~~sh
python -m reaper --check examples/flow.rpr
~~~

Run a reference-runtime program:

~~~sh
python -m reaper examples/flow.rpr
~~~

Open Reaper Studio:

~~~sh
reaper-studio
~~~

Or launch the desktop entry point from the checkout:

~~~sh
python reaper_desktop.py
~~~

## Verify the repository

~~~sh
make verify-all
~~~

The repository verification entry point is [scripts/verify-all.sh](scripts/verify-all.sh). Its output and the CI workflow identify the checks exercised on the current commit.

The Makefile also exposes the standard CMake flow:

~~~sh
make build
make test
~~~

## CLI reference

| Command or option | Purpose |
|---|---|
| python -m reaper FILE.rpr | Execute through the reference runtime |
| --check / --lint | Parse and analyze without executing source |
| --syntax-only | Limit checking to lexer and parser validation |
| --engine treewalk / --engine vm | Select a reference execution engine |
| --json | Emit structured results and diagnostics |
| --profile | Report elapsed time and interpreter steps |
| --steps N, --items N, --text-length N | Set reference-runtime resource limits |
| --emit-c PATH | Emit the supported native C17 subset |
| --native PATH | Compile the supported native subset to a host executable |
| --capsule-root PATH | Opt in to local Capsule snapshots |

Use python -m reaper --help for the complete option list. Native FFI loading is opt-in through --allow-native-ffi; load only trusted libraries.

## Compiler data flow

~~~text
.rpr / .ka source
        |
        v
 lexer -> parser -> AST -> semantic checks
                              |
                 +------------+------------+
                 v                         v
        Python reference runtime    native C17 subset
                 |                         |
                 +------ diagnostics ------+
~~~

## Documentation and contribution

- [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md)
- [Feature matrix](docs/FEATURES.md)
- [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Conformance corpus](conformance/README.md)
- [KA source profile](docs/KA_UKRAINIAN_CODING_PROFILE_V1.md)
- [Studio guide](docs/REAPER_IDE.md)
- [Documentation index](docs/README.md)
- [Unified documentation standard](docs/UNIFIED_DOCUMENTATION_STANDARD.md)
- [Documentation control](docs/DOCUMENTATION_CONTROL.md)
- [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md)

Preserve syntax, semantic, IR, runtime and backend contracts when changing the language. Reaper is distributed under [Apache-2.0](LICENSE).

The [Intent Acquisition Framework v1](docs/INTENT_ACQUISITION_FRAMEWORK_V1.md) documents bounded retrieval, independent stem/steam/stream channels, Cartesian expansion, completeness and effect-free function contracts, with a matching C17 API.

## FAQ

This repository follows the [IVHS Triad 22 color system](design-system/IVHS_COLOR_SYSTEM_V1.md). Validate the canonical 22-color token contract with `python design-system/validate_palette.py`.


## New contributor resources

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.
