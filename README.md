# Reaper

<p align="center"><strong>A general-purpose systems programming language and developer toolchain.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio desktop preview" width="100%"></p>

## Project Atlas

[Open the interactive project map](https://cdn.jsdelivr.net/gh/Ivan-VHS/Reaper@main/PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Builder and validation](tools/project_atlas.py)

## Overview

Reaper is a language and tooling project for readable systems and application code. The repository brings together the language frontend, reference runtime, compiler/toolchain work, diagnostics, tests, and Reaper Studio.

## Highlights

- Explicit language syntax and typed program structures.
- Diagnostics and conformance tests for language behavior.
- Command-line workflows and a desktop Studio environment.
- Shared contracts and integrations across the Ivan-VHS project family.
- **ImageForge:** offline local AI image generation, model registry, inference runtime, Reaper Studio UI and loopback API for Duck, Potreby and DIND.

## Quick start

Install the source package and check an example:

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
~~~

## Reaper Loom — Workspace Fabric

[Open the Reaper Loom workbench](web-surfaces/reaper-loom/index.html) · [Architecture and contracts](docs/REAPER_LOOM_WORKSPACE_FABRIC_V1.md)

One read-only view across Reaper's lexer/parser, semantic core, compiler and backends, runtime/VM, self-hosting, native C17 layer, Studio and verification evidence. Loom delegates to the existing module loader, project checker, file-format registry and toolchain inventory.

```sh
python -m reaper loom scan . --output reaper.loom.report.json
python -m reaper loom doctor . --output reaper.loom.doctor.json
python -m reaper loom graph examples/flow.rpr --output flow.loom.graph.json
```

`.rpr` is Reaper language source; `.ka` selects its Ukrainian source profile. Loom does not treat `.rpr` files as DAW sessions.

## Status

Compiler, runtime, self-hosting, and desktop-package maturity are tracked separately. Check the feature documentation and Releases before assuming a capability or binary is available.

**Explore:** [ImageForge](docs/IMAGEFORGE_V1.md) · [Language overview](LANGUAGE.md) · [Architecture](ARCHITECTURE.md) · [Getting started](GETTING_STARTED.md) · [Releases](https://github.com/Ivan-VHS/Reaper/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)
