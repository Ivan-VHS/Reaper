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
- **NEKO:** universal byte-exact joining of any two files, with a four-letter extension formed from the first two extension letters of each input; supports arbitrary binary formats and a safe streaming CLI/API.
- **RPR File Editor:** a multi-document `.rpr` source workbench integrated into Reaper Studio, with canonical syntax/type diagnostics, syntax highlighting, safe saves and formatting.
- Shared contracts and integrations across the Ivan-VHS project family.
- **ImageForge:** offline local AI image generation, model registry, inference runtime, embedded Reaper Studio page and loopback API for Duck, Potreby and DIND.

## Quick start

Install the source package and check an example:

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
~~~

## One Reaper Studio application

The `reaper-studio` entry point owns one desktop window. IDE, RPR Files, Native Workbench, UI/UX/RGUI builders, Portfolio, Polyglot Studio, ImageForge, VHS-66 and the other workbenches open as pages inside that same application. Shared navigation, theme, command palette, status and shutdown behavior are owned by the host. See [the one-window architecture](docs/REAPER_UNIFIED_STUDIO_V1.md).

## Reaper Studio RPR File Editor

Open the embedded editor from **Reaper Studio → Workspace → RPR Files**, the shared toolbar, or `Ctrl+Shift+R`. It supports multiple `.rpr` tabs, UTF-8 open/save, bounded document size, syntax highlighting, canonical parser/type-check diagnostics (`F5`), and token-preserving formatting (`Ctrl+Shift+F`). Saving uses an atomic same-directory replacement and refuses symbolic-link targets. Source is edited but never executed implicitly. See [RPR File Editor](docs/RPR_FILE_EDITOR.md).

## Status

Compiler, runtime, self-hosting, and desktop-package maturity are tracked separately. Check the feature documentation and Releases before assuming a capability or binary is available.

**Explore:** [NEKO](docs/NEKO_V1.md) · [ImageForge](docs/IMAGEFORGE_V1.md) · [Language overview](LANGUAGE.md) · [Architecture](ARCHITECTURE.md) · [Getting started](GETTING_STARTED.md) · [Releases](https://github.com/Ivan-VHS/Reaper/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

## Repository Intelligence v1

[frameworks/ecosystem/repo_intelligence.rpr](frameworks/ecosystem/repo_intelligence.rpr) · [Integration contract](docs/REAPER_REPOSITORY_INTELLIGENCE_V1.md)

Reusable bounded project analysis, dependency graph review, path drift and review-only refactor planning.
