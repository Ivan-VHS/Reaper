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

- Explicit language syntax and typed program structures.
- Diagnostics and conformance tests for language behavior.
- Command-line workflows and a desktop Studio environment.
- **Reaper Atlas:** portable, interactive dependency map for multi-file `.rpr` projects, generated from the real static-analysis report.
- Shared contracts and integrations across the Ivan-VHS project family.
- **ImageForge:** offline local AI image generation, model registry, inference runtime, Reaper Studio UI and loopback API for Duck, Potreby and DIND.
- **Visual Intelligence:** structured creative briefs, deterministic prompt compilation, visual QC, bounded repair planning and curated feedback events.

## Project Atlas

Turn an existing multi-file Reaper project into one searchable, offline project map:

~~~sh
python -m reaper project atlas path/to/reaper.project.json
~~~

The generated HTML connects the .rpr module graph, static checks, effects, exports, file formats and source hashes. See [Reaper Project Atlas v1](docs/REAPER_PROJECT_ATLAS_V1.md).

## Quick start

Install the source package, check an example, or build an offline project map:

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr

# For a multi-file project with reaper.project.json:
python -m reaper project atlas examples/project-atlas/reaper.project.json --output build/reaper-atlas.html
~~~

The Atlas command writes a local `.reaper/atlas/index.html` dashboard and a normalized JSON report from the static project checker. See [Reaper Project Atlas v1](docs/REAPER_PROJECT_ATLAS_V1.md).

## Status

~~~bash
python -m reaper --check path/to/program.rpr
~~~

**Explore:** [Reaper Atlas](docs/REAPER_PROJECT_ATLAS_V1.md) · [ImageForge](docs/IMAGEFORGE_V1.md) · [Language overview](LANGUAGE.md) · [Architecture](ARCHITECTURE.md) · [Getting started](GETTING_STARTED.md) · [Releases](https://github.com/Ivan-VHS/Reaper/releases) · [License](LICENSE)
