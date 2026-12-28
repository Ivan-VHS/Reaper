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
- **RGUI Studio:** visual component designer, bounded C17 layout core, native host contract, `.rpr` import/export and three ready-to-open Stand v4 presets.
- Shared contracts and integrations across the Ivan-VHS project family.
- **ImageForge:** offline local AI image generation, model registry, inference runtime, Reaper Studio UI and loopback API for Duck, Potreby and DIND.

## Quick start

Install the source package and check an example:

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
~~~

## Status

Compiler, runtime, self-hosting, and desktop-package maturity are tracked separately. Check the feature documentation and Releases before assuming a capability or binary is available.

**Explore:** [RGUI Builder v2 (RU)](docs/REAPER_GUI_BUILDER_V2_RU.md) · [RGUI Builder architecture](docs/REAPER_GUI_BUILDER_V1.md) · [ImageForge](docs/IMAGEFORGE_V1.md) · [Language overview](LANGUAGE.md) · [Architecture](ARCHITECTURE.md) · [Getting started](GETTING_STARTED.md) · [Releases](https://github.com/Ivan-VHS/Reaper/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

## Repository Intelligence v1

[frameworks/ecosystem/repo_intelligence.rpr](frameworks/ecosystem/repo_intelligence.rpr) · [Integration contract](docs/REAPER_REPOSITORY_INTELLIGENCE_V1.md)

Reusable bounded project analysis, dependency graph review, path drift and review-only refactor planning.
