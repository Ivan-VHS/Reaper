# Reaper: Flow-First Programming Language

<!-- README_LANGUAGE_SWITCHER -->
**Read this in:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->

![Reaper — project visual preview](docs/uiux/hero.svg)

![Reaper Studio desktop application screenshot](assets/screenshots/reaper-studio.png)

> Reaper Studio interface preview; desktop distribution assets are tracked separately in GitHub Releases.
## Repository map

> **Design system:** [Shared IVHS design system](design-system/README.md) · [Color](design-system/IVHS_COLOR_SYSTEM_V1.md) · [Typography](design-system/TYPOGRAPHY_SYSTEM_V1.md)


> **Experience system:** [IVHS Design System 2027](docs/IVHS_DESIGN_SYSTEM_2027.md) · [Product profile](docs/IVHS_EXPERIENCE_PROFILE.md)

> Portfolio map: [Ivan-VHS project portfolio](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).
> **Unified experience:** [IVHS Unified Experience 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_UNIFIED_EXPERIENCE_2027.md)

> **Portfolio design:** [IVHS Modern 2027 — shared visual and interaction standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_PORTFOLIO_DESIGN_SYSTEM_2027.md). Product-specific identity and domain semantics remain authoritative.

> **Design convergence:** [IVHS Visual Convergence 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PORTFOLIO_DESIGN_CONVERGENCE_2027.md) · [Product naming](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PRODUCT_NAMING_STANDARD.md)

> **Shared experience system:** [IVHS Modern Editorial 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_MODERN_EDITORIAL_2027.md).

> **Product system:** [PRODUCT_SYSTEM.md](PRODUCT_SYSTEM.md)

**Главный центр приложения:** [Control Center](control-center/) · [Карта системы](CONTROL_CENTER.md).


![REAPER — visual concept board](docs/uiux/concept-board.svg)

> **Visual concept:** [Open board](docs/uiux/concept-board.svg) · [Refresh specification](docs/uiux/CONCEPT_REFRESH_2026.md) — concept reference, not a live build screenshot.

## Language and runtime

- Lexer, parser, syntax profiles and a structured language runtime for .rpr source files.
- Static analysis and diagnostics through the command-line interface.
- Explicit module imports, isolated scopes, cached exports and dependency-cycle diagnostics.
- Canonical IR with a selectable Python bytecode VM; the tree-walk interpreter remains the compatibility path.
- REPL, JSON output, execution limits and optional hash-chained audit logs.
- Tooling and integrations for editors, frameworks and local project workbenches.

## Reaper Web Runtime

Build server-side web applications in .rpr: route handlers, JSON endpoints, HTML/text responses, escaped server-rendered templates, static assets, bearer authentication and host-granted capabilities. The reference host has no PHP dependency and runs only on numeric loopback addresses.

[![CI](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml)
[![Desktop build](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml)
[![CodeQL](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml)

- **Language:** [reaper/](reaper/) · [src/](src/) · [include/](include/) · [stdlib/](stdlib/) · [language/](language/) · [language-fabric/](language-fabric/) · [selfhost/](selfhost/)
- **Products:** [applications/](applications/) · [studio/](studio/) · [editors/](editors/) · [backend/](backend/) · [frameworks/](frameworks/) · [games/](games/)
- **Domains + contracts:** [domains/](domains/) · [hyr/](hyr/) · [plague/](plague/) · [schemas/](schemas/) · [contracts/](contracts/) · [data/](data/) · [spec/](spec/)
- **QA:** [tests/](tests/) · [examples/](examples/) · [conformance/](conformance/) · [Unified Golden Runner](docs/GOLDEN_RUNNER_V1.md)
- **Docs + UI:** [docs/](docs/) · [assets/](assets/) · [design-system/](design-system/) · [site/](site/) · [mora/](mora/)
- **Tooling + policy:** [.github/](.github/) · [tools/](tools/) · [scripts/](scripts/) · [cmake/](cmake/) · [.architecture/](.architecture/) · [.vhs/](.vhs/)
## GitHub language and module federation

The connected Ivan-VHS repository fleet is governed by Reaper `.rpr` contracts. See [Reaper GitHub Fleet Control v1](docs/REAPER_GITHUB_FLEET_CONTROL_V1.md), [machine-readable fleet manifest](ecosystem/github_fleet.v1.json), and [Reaper fleet source](ecosystem/github_fleet.v1.rpr). Native peer implementations remain in their owning languages and repositories.

## Desktop application

[**GitHub Releases — no binary package currently published**](https://github.com/Ivan-VHS/Reaper/releases)

The `desktop-build.yml` workflow is configured to build a standalone Reaper Studio desktop ZIP and a universal Python runtime wheel (`reaper_lang-<version>-py3-none-any.whl`) for version tags (`v*`). The currently published Releases entry is `preview-2026-12-04` and has no attached assets (checked 2026-12-22), so neither binary package is currently downloadable. Install the Python reference runtime from source using the instructions below.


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

The first catalog covers Reaper Studio, Pytyliki Workbench, OPlague Workbench, VentuSample, Duck Native Desktop, Kaskad Workbench, Ynifed Workbench and MEMENTO Desktop. Actual availability is determined from each repository's published release assets: a Windows-only package is never offered to Linux or macOS. The installer binary is built for Windows, Linux and macOS; other Python-supported hosts can use the source package when a matching application archive is published. See [IVHS-Installer v1](docs/IVHS_INSTALLER_V1.md) for the contract and current platform boundaries.



### Host-broker integration and release gates

The first-party application installer discovers versioned releases, verifies SHA-256 metadata, then hands installation to the Duck host broker for publisher-attestation verification, native admission, explicit approval and transactional per-user installation.

- [IVHS-Installer architecture, trust model and platform matrix](docs/IVHS_INSTALLER_V1.md)
- Standalone coordinator: `python tools/build_ivhs_installer_zipapp.py --output dist/ivhs-installer.pyz`
- Portable commands: `host`, `catalog`, `plan`, `install`, `list`, `rollback`
- Default install backend: Duck host broker (`dak-app`) + C11 `dak_app_install_policy` + GitHub CLI `gh`

Windows x64, Linux x86_64 and macOS arm64 package selectors are registered. A project/target is supported only after its release build, smoke test and GitHub artifact attestation pass; macOS notarization is a separate publisher requirement.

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

A construct not implemented by a particular backend must not be assumed to work merely because it parses in another tool. The [Universal Language v1 migration](docs/UNIVERSAL_LANGUAGE_V1_MIGRATION.md) maps the uploaded Python prototype into the existing Reaper-native compiler, VM, package, formatter, linter and LSP contracts without creating a competing grammar.

## Implementation status

The Python reference runtime is the primary executable language implementation. Native C17 libraries and integrations are developing alongside it; they do not yet imply full native compiler parity, self-hosting or native ahead-of-time compilation for every language feature.

## Quick start

Use Python 3.10 or newer from the repository root:

~~~bash
python -m reaper --version
python -m reaper --repl
~~~

Check a source file without executing it:

~~~bash
python -m reaper --check path/to/program.rpr
~~~

Run a Reaper program:

~~~bash
python -m reaper path/to/program.rpr
~~~

## Native components

The repository also contains C17 components and CMake configuration. Build the native targets with a C17-capable toolchain:

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
~~~

## Platforms

The reference runtime targets Windows, Linux and macOS. The desktop application workbench is currently focused on Windows.

## Reaper Chat

Reaper Studio includes **Reaper Chat**, a fully local programming workbench. Open it from **Инструменты → Reaper Chat** or press **Ctrl+Alt+I**. It uses Reaper's own language parser, type checker, symbol index, formatter and bounded code recipes. Prompts and source context stay inside the Reaper process; the feature has no external provider, network client, model endpoint or API-key setting.

The local engine inspects and explains Reaper source, reports syntax/type diagnostics, indexes symbols, formats source and produces parser-validated Reaper function recipes. It also embeds **RVoid Code v1**, a trainable offline 8-token-context source model with a local intent classifier. RVoid can be trained on a user-selected local source tree and can continue an explicit source prefix; the full generated program is checked by Reaper's Parser and TypeChecker before preview. The model artifact is stored in the user's local data directory and integrity-checked on load.

RVoid Code v1 is a compact statistical source model, not yet the larger decoder-only Transformer architecture. Full Transformer inference, neural backpropagation training, production tokenizer and general natural-language-to-code synthesis remain separate milestones. Unsupported requests are not answered with fabricated code. Generated code is previewed before explicit insertion or saving and is never executed automatically.

See [Reaper Chat mode v1](docs/REAPER_CHAT_MODE_V1.md) and [RVoid Code Runtime v1](domains/rvoid/docs/RVOID_CODE_RUNTIME_V1.md) for the local architecture, capability boundary and tests.

## IVHS-Installer

- [Language guide](LANGUAGE.md)
- [Getting started](GETTING_STARTED.md)
- [Project contract](docs/UNIFIED_PROJECT_CONTRACT.md)
- [Examples](examples/README.md)

## Contributing and license

The Makefile also exposes the standard CMake flow:

~~~sh
make build
make test
~~~

## CLI reference

The public verb interface is:

~~~sh
reaper run FILE.rpr
reaper check FILE.rpr
reaper lint FILE.rpr
reaper fmt FILE.rpr
reaper repl
reaper build [ARGS]
reaper version
~~~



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

## HYR / HopeYouRise standalone game engine

HYR is an independently buildable C17 2D runtime in `hyr/`, with a separate `hyr_audio` game playback/mixing library for streamed music, SFX, voice buses and retro-to-next-gen sonic profiles. Reaper composes it with combat, sprite-presentation and audio-cue policy. See [HopeYouRise Game Audio Integration v1](docs/HOPE_YOU_RISE_AUDIO_V1.md) and [HYR Game Audio Runtime v1](hyr/AUDIO_ENGINE_V1.md).

Build the standalone core:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

The integrated Reaper build also exposes `reaper_hope_you_rise_combat` and `reaper_hope_you_rise_presentation`. Duck consumes HYR through a user-space host boundary for input, session rights and surface presentation. HYR is never a kernel module. Current engine limits and ownership boundaries are documented in [HYR Engine v1](docs/HYR_ENGINE_V1.md) and [HYR ecosystem adapters v1](docs/HYR_ECOSYSTEM_ADAPTERS_V1.md).

## Documentation and contribution

- [Reaper 2027 Language Quality Standard](docs/REAPER_2027_LANGUAGE_STANDARD.md) — 300 evidence-tracked qualities and six acceptance gates.

- [Reaper Improvement Modules v1](docs/REAPER_IMPROVEMENT_MODULES_V1.md) — backend conformance gate, diagnostic contracts, pure effects, .rpr/.ka conversion and bounded DAP pipeline trace.
- [Engine Online Runtime v1](docs/ENGINE_ONLINE_RUNTIME_V1.md) — provider-neutral online services and explicit host-adapter boundaries.
- [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md)
- [Feature matrix](docs/FEATURES.md)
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

This repository follows the [IVHS Triad 22 color system](design-system/IVHS_COLOR_SYSTEM_V1.md). Validate the canonical 22-color token contract with `python design-system/validate_palette.py`.


## New contributor resources

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.

## Polyglot Native

## Product core audit

The selected main-application modules, observed implementation status, source paths and productization gates are recorded in [PRODUCT_CORE_AUDIT_V1.json](product-core/PRODUCT_CORE_AUDIT_V1.json). The manifest is an audited selection and integration contract; its status labels do not claim runtime or release verification.


## Product Core Portfolio Audit

[Cross-repository Product Core Audit](docs/IVAN_VHS_PRODUCT_CORE_AUDIT_V1.md) — selection of 12–14 main-application modules in each of the ten accessible Ivan-VHS repositories, with observed implementation states and productization gates.

## Creative Platform v1

[Reaper Creative Platform v1](docs/REAPER_CREATIVE_PLATFORM_V1.md) defines the executable capability registry and ownership contracts for advanced visual design, game development, VentuSample audio handoff, cross-project interoperability and evidence-gated self-improvement.

Validate the capability contracts in both reference engines:

```sh
python -m unittest tests.test_creative_platform -v
python -m reaper tests/creative_platform.rpr
python -m reaper --engine vm tests/creative_platform.rpr
```

The registry is a contract/control-plane slice. It does not claim that native GPU providers, the full game engine, or the Reaper-to-VentuSample audio bridge are already qualified.
