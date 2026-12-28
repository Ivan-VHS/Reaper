# Reaper

<p align="center"><strong>A general-purpose systems programming language and developer toolchain.</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md)</p>

<p align="center"><img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio desktop preview" width="100%"></p>

[Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/Reaper@main/PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Atlas builder](tools/project_atlas.py)

## Overview

Reaper is a language and tooling project for readable systems and application code. The repository brings together the language frontend, reference runtime, compiler and toolchain work, diagnostics, conformance tests, command-line workflows, and Reaper Studio. The language, editor, diagnostic model, and ecosystem integrations are developed as one coherent toolchain, while their implementation maturity is tracked separately.

## Core capabilities

- Explicit language syntax and typed program structures.
- Diagnostics and conformance tests for language behavior.
- Command-line workflows and a desktop Studio environment.
- RPR File Editor: multiple `.rpr` documents, syntax highlighting, canonical parser/type diagnostics, safe saves, and token-preserving formatting.
- ImageForge: offline local image generation, a model registry, inference runtime, Reaper Studio UI, and loopback API for approved integrations.
- Repository Intelligence: bounded project analysis, dependency review, path-drift detection, and review-only refactor plans.

## How the parts fit together

The language frontend defines how source text is parsed and checked. Compiler, runtime, and self-hosting components have separate maturity levels and must be evaluated independently. Reaper Studio is the desktop integration surface; the CLI remains suitable for scripted checks and automation. The RPR File Editor is deliberately separated from execution: opening, formatting, or saving a source file does not execute it. ImageForge owns local model loading and inference; consuming applications own creative context and human review.

A practical development loop: undefined

## RPR File Editor

Open the editor from Reaper Studio → Internal Products → RPR File Editor, the toolbar, or `Ctrl+Shift+R`. It supports multiple `.rpr` tabs, UTF-8 open/save, bounded document size, syntax highlighting, canonical parser/type diagnostics (`F5`), and token-preserving formatting (`Ctrl+Shift+F`). Saving uses an atomic same-directory replacement and refuses symbolic-link targets. Source is edited but never executed implicitly. See `docs/RPR_FILE_EDITOR.md`.

## Local ImageForge service

For local image generation, install the optional extra and start the loopback service: `python -m pip install -e '.[imageforge]'`, then `reaper-imageforge serve --host 127.0.0.1 --port 8765`. The service does not bundle foundation-model weights. Model availability, VRAM needs, inference speed, and output quality depend on the local backend and selected model. Generated images are candidate assets, not evidence of a finished animation or film.

## Quick start

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper --help
~~~

For ImageForge, install the optional extra only when local generation is required. The model files are managed separately from the Python package.

## Validation and evidence

A passing check establishes only the behavior exercised by that command, revision, and environment. Compiler, runtime, self-hosting, desktop packaging, and external inference must be tested as separate capabilities. Preserve stable diagnostic identifiers, add regression fixtures for rejected syntax as well as valid syntax, and record the exact command used. Do not promote a plan, preview, or source-level check into a claim of a completed native build or rendered asset.

- Run the small language check before expanding the program.
- Verify stable diagnostic codes and test both positive and negative cases.
- Treat source validation, runtime execution, native compilation, and media rendering as separate stages.
- Keep external dependencies and approvals explicit in automated workflows.

## Status and boundaries

Compiler, runtime, self-hosting, and desktop-package maturity are tracked separately. The commands below require the Python package/runtime to be available in the checkout or installed environment. ImageForge does not bundle model weights. A successful source check does not prove that a native executable has been produced, and a valid production plan does not prove that a provider rendered the requested media.

Reaper is an evolving toolchain. Check the current feature documentation and Releases before depending on a capability in a production workflow.

## Contribution and security

Use the language guide and small fixtures to understand current syntax before building larger programs. When a diagnostic changes, preserve its stable code and add a fixture for both the triggering input and nearby valid input. Treat editor saves, parser checks, runtime execution, native compilation, and packaging as separate claims. For ImageForge, record the model identifier, backend version, configuration, and approval state; do not imply a local render happened because a plan was accepted.

The editor's safe-save behavior reduces the risk of accidental writes to symbolic-link targets; it does not sandbox source execution. The local ImageForge service binds to loopback by default and requires a compatible local backend and separately installed model weights. Keep model files, generated media, tokens, and private user data out of Git. Review external workflows and network integrations explicitly before enabling them.

Keep changes scoped to the language, compiler, runtime, Studio, editor, or a named integration. Update the matching contract, tests, and user documentation together. Prefer deterministic fixtures and minimal reproducers. A good issue includes the expected behavior, actual behavior, Reaper revision, Python/toolchain versions, operating system, and exact command. A good pull request describes what was verified and what remains host-dependent.

## Documentation

[Language overview](LANGUAGE.md) · [Architecture](ARCHITECTURE.md) · [Getting started](GETTING_STARTED.md) · [RPR File Editor](docs/RPR_FILE_EDITOR.md) · [ImageForge](docs/IMAGEFORGE_V1.md) · [Repository Intelligence](docs/REAPER_REPOSITORY_INTELLIGENCE_V1.md) · [Releases](https://github.com/Ivan-VHS/Reaper/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

---

<p align="center"><sub>Reaper · Systems programming language · Developer toolchain · Four-language documentation</sub></p>
