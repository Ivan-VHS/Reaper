# Reaper: Flow-First Programming Language

> **Project Atlas:** [Interactive module explorer](PROJECT_ATLAS.html) · [Architecture map](PROJECT_ATLAS.md) · [Control Center](control-center/index.html)


<p align="center"><strong>A general-purpose systems programming language and developer toolchain.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

![Reaper — project visual preview](docs/uiux/hero.svg)

![Reaper Studio desktop application screenshot](assets/screenshots/reaper-studio.png)

> Reaper Studio interface preview; desktop distribution assets are tracked separately in GitHub Releases.
## Repository map

Generate a local map for a real `.rpr` project, including its resolved imports and static checks:

```sh
python -m reaper project atlas path/to/project
```

Reaper Studio exposes the same action through **File → Project Atlas…** and the **Atlas** toolbar command.

## Overview


**Reaper Nexus** assembles a non-executing workspace snapshot: source hashes, the resolved `.rpr` import graph, static diagnostics, and an offline HTML dashboard. It uses the existing project manifests and compiler/module services rather than introducing a second project format or parser.

## Highlights

- Explicit language syntax and typed program structures.
- Diagnostics and conformance tests for language behavior.
- **Project Loom:** one source-backed view of `.rpr` imports, static checks, package-lock integrity and delivery evidence, with JSON and standalone HTML reports.
- Command-line workflows and a desktop Studio environment.
- **Reaper Nexus:** one project view for `.rpr` sources, module connections, static analysis and provenance. Reaper Studio can generate and open the same dashboard directly from its Nexus controls.
- Shared contracts and integrations across the Ivan-VHS project family.
- **Reaper Loom:** a self-contained offline atlas for `.rpr` import graphs, module effects, static findings and project integrity fingerprints.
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
python -m reaper project atlas examples/project-atlas/reaper.project.json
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

~~~bash
python -m reaper --check path/to/program.rpr
~~~

**Explore:** [ImageForge](docs/IMAGEFORGE_V1.md) · [Language overview](LANGUAGE.md) · [Architecture](ARCHITECTURE.md) · [Getting started](GETTING_STARTED.md) · [Releases](https://github.com/Ivan-VHS/Reaper/releases) · [License](LICENSE)
## Repository Atlas

A generated map of the product surfaces, module roots, architecture registries, entry points, tests and CI delivery paths.

Run `python tools/repository_atlas.py` to create `ATLAS.html` (interactive dashboard) and `ATLAS.md` (GitHub-renderable map). Run `python tools/repository_atlas.py --check` to validate discovered architecture JSON files.

The **Repository Atlas** GitHub Actions workflow publishes both reports as a downloadable artifact on pushes to `main`; it can also be started manually from Actions.
