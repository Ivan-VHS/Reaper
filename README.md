# Reaper

> Portfolio map: [Ivan-VHS project portfolio](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

> **Shared experience system:** [IVHS Modern Editorial 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_MODERN_EDITORIAL_2027.md).

> **Product system:** [PRODUCT_SYSTEM.md](PRODUCT_SYSTEM.md)

**Главный центр приложения:** [Control Center](control-center/) · [Карта системы](CONTROL_CENTER.md).


![Reaper — Flow Foundry](docs/uiux/hero.svg)

**Visual atlas:** [Identity Profile](docs/visual-atlas/IDENTITY.md) · [Repository Atlas (SVG)](docs/visual-atlas/atlas.svg) · [Tooling Map (SVG)](docs/visual-atlas/TOOLING.svg).


**A flow-first language, semantic core and multi-surface compiler toolchain.**

Reaper is a programming language for expressing ordered data transformations, typed contracts and explicit effect boundaries. Source files use the .rpr extension. The Ukrainian KA source profile uses .ka files while sharing canonical language semantics.

[![CI](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml)
[![Desktop build](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml)
[![CodeQL](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml)

- **Language:** [reaper/](reaper/) · [src/](src/) · [include/](include/) · [stdlib/](stdlib/) · [language/](language/) · [language-fabric/](language-fabric/) · [selfhost/](selfhost/)
- **Products:** [applications/](applications/) · [studio/](studio/) · [editors/](editors/) · [backend/](backend/) · [frameworks/](frameworks/) · [games/](games/)
- **Domains + contracts:** [domains/](domains/) · [hyr/](hyr/) · [plague/](plague/) · [schemas/](schemas/) · [contracts/](contracts/) · [data/](data/) · [spec/](spec/)
- **QA:** [tests/](tests/) · [examples/](examples/) · [conformance/](conformance/) · [Unified Golden Runner](docs/GOLDEN_RUNNER_V1.md)
- **Docs + UI:** [docs/](docs/) · [assets/](assets/) · [design-system/](design-system/) · [site/](site/) · [mora/](mora/)
- **Tooling + policy:** [.github/](.github/) · [tools/](tools/) · [scripts/](scripts/) · [cmake/](cmake/) · [.architecture/](.architecture/) · [.vhs/](.vhs/)
## Desktop application

[**Download Reaper Studio — Windows x64**](https://github.com/Ivan-VHS/Reaper/releases)

Version tags (v*) publish both the standalone Reaper Studio desktop ZIP and a universal Python runtime wheel (reaper_lang-<version>-py3-none-any.whl). The wheel installs the reference CLI/runtime separately from Studio; Reaper Studio continues to use the same documented runtime and host paths.


## IVHS-Installer

**IVHS-Installer** is the shared package installer for Ivan-VHS desktop applications. It detects the current host OS and architecture, resolves compatible assets from the application repositories, verifies publisher SHA-256 digests when available, and installs portable packages into a per-user directory.

Install the source package with `python -m pip install -e .`, then use:

```sh
ivhs-installer platform
ivhs-installer catalog
ivhs-installer list
ivhs-installer install reaper-studio
ivhs-installer install-all
```

The first catalog covers Reaper Studio, Pytyliki Workbench, OPlague Workbench, VentuSample, DAK Native Desktop, Kaskad Workbench, Ynifed Workbench and MEMENTO Desktop. Actual availability is determined from each repository's published release assets: a Windows-only package is never offered to Linux or macOS. The installer binary is built for Windows, Linux and macOS; other Python-supported hosts can use the source package when a matching application archive is published. See [IVHS-Installer v1](docs/IVHS_INSTALLER_V1.md) for the contract and current platform boundaries.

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
| Neural learning v1 | Offline CPU reference engine with eight trainable/self-organizing model families | Partial; no GPU, native backend or `.rpr`/Studio integration |
| CLI and REPL | Check, run, inspect and report | Python package entry points |
| Reaper Studio | Tk desktop IDE for .rpr and .ka | IDE availability does not imply backend parity |
| LSP and DAP | Editor protocol services | Capabilities are tracked separately |
| Native C17 compiler | Checked IR and limited lowering path | Partial; not full language, ABI or runtime parity |
| VOLT//15 backend | Intrinsic-gated native subset | Not a general-purpose native backend |

A successful native build proves only the targets and cases exercised by that build. It does not establish full .rpr compatibility or parity with the Python reference runtime.

## Requirements and installation

For the isolated Windows/Linux/macOS bootstrap, backend boundaries and release acceptance gates, see [Runtime installation](docs/RUNTIME_INSTALLATION.md).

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

## IVHS-Installer

The first-party application installer discovers versioned releases, verifies SHA-256 metadata, then hands installation to the DAK host broker for publisher-attestation verification, native admission, explicit approval and transactional per-user installation.

- [IVHS-Installer architecture, trust model and platform matrix](docs/IVHS_INSTALLER_V1.md)
- Standalone coordinator: `python tools/build_ivhs_installer_zipapp.py --output dist/ivhs-installer.pyz`
- Portable commands: `host`, `catalog`, `plan`, `install`, `list`, `rollback`
- Default install backend: DAK `dak-app` + C11 `dak_app_install_policy` + GitHub CLI `gh`

Windows x64, Linux x86_64 and macOS arm64 package selectors are registered. A project/target is supported only after its release build, smoke test and GitHub artifact attestation pass; macOS notarization is a separate publisher requirement.
## Verify the repository

~~~sh
make verify-all
~~~

The repository verification entry point is [scripts/verify-all.sh](scripts/verify-all.sh). Its output and the CI workflow identify the checks exercised on the current commit.

All golden suites share one top-level command:

~~~sh
python scripts/golden_runner.py
python scripts/golden_runner.py --json --output build/golden-report.json
~~~

See [Unified Golden Runner v1](docs/GOLDEN_RUNNER_V1.md) for the native C17, Reaper selfhost and semantic conformance suites included in the aggregate report.

The Makefile also exposes the standard CMake flow:

~~~sh
make build
make test
~~~

## First-party neural learning

Reaper includes an offline CPU neural-learning engine with eight model families: Balam, Chinch Sopio-M, JJUUy, Bell AMI, U men YART, Soni Spros, Pbravanchio and EVANJELLY. It provides local automatic differentiation, mini-batch training, Adam/SGD and JSON checkpoints without external AI services. See [Neural Frameworks v1](docs/NEURAL_FRAMEWORKS_V1.md).

```sh
reaper-neural catalog
reaper-neural self-test
```

## Neural stack AutoTeacher

The reaper.neural_teacher.AutoTeacher API supervises all eight neural model families: dataset preflight, learning-mode selection, deterministic validation splits, bounded training plans, early stopping and optional JSON checkpoints. Training stays local and uses only explicitly supplied data. See docs/NEURAL_AUTO_TEACHER_V1.md.

    reaper-neural-teacher train --data dataset.json --model all --task regression --checkpoint-dir models/learned
    reaper-neural-teacher self-test

## CLI reference

| Command or option | Purpose |
|---|---|
| python -m reaper FILE.rpr | Execute through the reference runtime |
| python -m reaper project check reaper.project.json | Statically validate a multi-file import closure and its effect policy |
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

## HYR / HopeYouRise standalone game engine

HYR is an independently buildable C17 2D runtime in `hyr/`. Reaper composes it with separately tested combat and sprite-presentation policy libraries; the game rules remain in Reaper contracts rather than being hard-coded into the operating system.

Build the engine alone:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

The integrated Reaper build also exposes `reaper_hope_you_rise_combat` and `reaper_hope_you_rise_presentation`. Duck consumes HYR through a user-space host boundary for input, session rights and surface presentation. HYR is never a kernel module. Current engine limits and ownership boundaries are documented in [HYR Engine v1](docs/HYR_ENGINE_V1.md) and [HYR ecosystem adapters v1](docs/HYR_ECOSYSTEM_ADAPTERS_V1.md).

## Documentation and contribution

### Release lifecycle

- [Release lifecycle specification](release/SPEC.md) — Alpha/Beta/RC/GA/LTS gates, deterministic artifacts, SemVer, incident triage and integration boundaries.
- [Release controller policy](release/release_lifecycle.rpr) and [executable policy tests](release/release_lifecycle_tests.rpr).
- [Release grammar and record shapes](release/GRAMMAR.md) · [Migration policy](release/MIGRATION.md) · [Known issues and evidence ledger](release/KNOWN_ISSUES.md).


### Release lifecycle

- [Release lifecycle specification](release/SPEC.md) — Alpha/Beta/RC/GA/LTS gates, deterministic artifacts, SemVer, incident triage and integration boundaries.
- [Release controller policy](release/release_lifecycle.rpr) and [executable policy tests](release/release_lifecycle_tests.rpr).
- [Release grammar and record shapes](release/GRAMMAR.md) · [Migration policy](release/MIGRATION.md) · [Known issues and evidence ledger](release/KNOWN_ISSUES.md).


- [Reaper 2027 Language Quality Standard](docs/REAPER_2027_LANGUAGE_STANDARD.md) — 300 evidence-tracked qualities and six acceptance gates.
- [Reaper Project Check v1](docs/REAPER_PROJECT_CHECK_V1.md) — non-executing checks for multi-file `.rpr` projects, import boundaries and effect policies.

- [Reaper Improvement Modules v1](docs/REAPER_IMPROVEMENT_MODULES_V1.md) — backend conformance gate, diagnostic contracts, pure effects, .rpr/.ka conversion and bounded DAP pipeline trace.
- [NEKA-27 Polyglot Profile](docs/NEKA27_POLYGLOT_INTEGRATION_V1.md) — 63-module normalized catalog, bounded epoch integration and explicit adapter maturity boundaries.
- [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md)
- [Feature matrix](docs/FEATURES.md)
- [Complete Ivan-VHS application visual surface standard](docs/IVHS_COMPLETE_UI_SURFACE_STANDARD_V1.md) — screen inventory, shared UI grammar and acceptance criteria for every product.
- [300-component language surface](docs/LANGUAGE_SURFACE_300_V1.md)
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

## Shared visual system

This repository follows the [IVHS Unified Visual System 2027](design-system/IVHS_UNIFIED_DESIGN_SYSTEM_2027.md): Neo-Industrial component grammar, Total Noir and Editorial Minimal presentation modes, and product-specific brand skins. The [machine-readable token map](design-system/ivhs-unified-design-tokens-2027.json) is the versioned semantic source for new adoption work.

The [IVHS Triad 22 palette](design-system/IVHS_COLOR_SYSTEM_V1.md) remains the source color inventory. The [2027 CSS concept](design-system/ivhs-concept-2027.css) is retained as a dark-mode prototype; scope its selectors before production use. Validate the existing 22-color contract with `python design-system/validate_palette.py`.


## New contributor resources

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.


## Product core audit

The selected main-application modules, observed implementation status, source paths and productization gates are recorded in [PRODUCT_CORE_AUDIT_V1.json](product-core/PRODUCT_CORE_AUDIT_V1.json). The manifest is an audited selection and integration contract; its status labels do not claim runtime or release verification.


## Product Core Portfolio Audit

[Cross-repository Product Core Audit](docs/IVAN_VHS_PRODUCT_CORE_AUDIT_V1.md) — selection of 12–14 main-application modules in each of the ten accessible Ivan-VHS repositories, with observed implementation states and productization gates.
