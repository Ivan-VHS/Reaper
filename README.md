
**A flow-first systems-programming language and local development workbench for compiler tooling, embedded software and hardware-adjacent programs.**

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/dashboard.svg">
  <img src="assets/readme/dashboard-light.svg" alt="Reaper language and developer tools overview" width="100%">
</picture>

  [![CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/ci.yml?branch=main&style=flat-square&label=CI)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml)
  [![Apache-2.0](https://img.shields.io/github/license/Ivan-VHS/Reaper?style=flat-square)](LICENSE)

[Quick start](#quick-start) · [Revival](#documentation-revival) · [Visuals](#visual-overview) · [Architecture](#architecture) · [Docs](docs/README.md)

**Implementation status:** the Python reference runtime, CLI/REPL, Windows Studio foundation, stdio LSP/DAP services and a partial native C17 track are present. Native compiler parity and privileged hardware services are not complete.

## Language workflow

```mermaid
flowchart LR
  SRC[".rpr source"] --> FRONT["Lexer and parser"]
  FRONT --> CHECK["Static checks and diagnostics"]
  CHECK --> REF["Python reference runtime"]
  REF --> CLI["CLI / REPL"]
  REF --> STUDIO["Windows Studio"]
  FRONT -.->|partial implementation| NATIVE["Native C17 track"]
  REF --> LSP["LSP / DAP services"]
  EXT["JavaScript source"] --> NODE["Official Node.js runtime"]
  NODE --> NOOTAH["NOO TAH adapter"]
```

The diagram distinguishes the available reference execution path from the incomplete native path and the external JavaScript runtime boundary.

## A small flow-first example

The following is the repository's `examples/flow.rpr` sample:

```reaper
craft double(value) {
    yield value * 2
}

craft is_large(value) {
    yield value >= 6
}

make values := [1, 2, 3, 4, 5]
make result := values :: map(double) :: keep(is_large)
```

The `::` operator passes the left-hand value into the next operation. The example file continues with a fold, loop and emitted results.

## Project constitution and code style

- [Reaper Psychoporter 666 Code](docs/PSYCHOPORTER_666.md) defines the language's naming, syntax, architecture, error handling, tests, tooling, human layer and security principles.
- [Ivan-VHS Code Style](docs/IVAN_VHS_CODE_STYLE.md) defines the active implementation and review style.
- [Psychoporter cognitive-ergonomics profile](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/PSYCHOPORTER_CODE_STYLE.md) is the shared reader-centred engineering profile.

The 666 Code distinguishes current syntax, target capabilities and host/platform responsibilities. It does not claim that future compiler, runtime or hardware features are already implemented. Source, tests, CI and the maturity notes below remain authoritative.

## What is included

- Reaper source language, lexer/parser, reference runtime and diagnostics.
- CLI, REPL, Windows Studio foundation, LSP and DAP services.
- Experimental native C17 implementation; it is not yet feature-equivalent to the reference runtime.
- Native framework-family registry with 66 Latin-named repository-engineering profiles, lookup and evidence gates; see [Framework Family 66](docs/FRAMEWORK_FAMILY_66.md).
- NOO TAH delegates JavaScript execution to the official Node.js runtime.
- Jora application scaffolding and capability composition; catalog packs remain specifications, not installable editors.
- RForge framework collection: 20 separately importable Reaper `.rpr` modules covering ten mirrored architecture pairs. Reference-runtime smoke tests are authored but not yet verified; native AOT is not supported for these modules.

See [Framework Federation v1](docs/REAPER_FRAMEWORK_FEDERATION_V1.md), [Reaper source handlers v1.1](docs/FRAMEWORK_FEDERATION_HANDLERS_V1.md), [Features](docs/FEATURES.md), [Architecture](docs/ARCHITECTURE.md), [Hardware Language](docs/HARDWARE_LANGUAGE.md), [Jora factory](docs/JORA_APPLICATION_FACTORY.md), [Studio and IDE](docs/REAPER_IDE.md) and [NOO TAH](docs/NOO_TAH.md).

## Quick start

**Requirements:** Python 3.10+, Git. Tkinter is required for the Studio GUI. CMake 3.16+ and a C17 compiler are only needed for the partial native track. Node.js is optional for NOO TAH.

Genuine capture of the running Reaper Studio window on Windows, created by the repository's README screenshot workflow. The banner and flow diagram are original SVG illustrations, not screenshots.

### Architecture at a glance

<p align="center"><img src="assets/readme/workflow.svg" alt="Reaper implemented data flow" width="100%"></p>

Implemented path: `.rpr` source → lexer and parser → Python reference runtime → CLI, Studio, LSP and DAP.


[![Python CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/ci.yml?branch=main&label=Python%20CI)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml)  [![Live Studio capture](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/readme-screenshots.yml?branch=main&label=Live%20Studio%20capture)](https://github.com/Ivan-VHS/Reaper/actions/workflows/readme-screenshots.yml)  [![License](https://img.shields.io/github/license/Ivan-VHS/Reaper)](LICENSE)


> **Scope:** Reaper is evolving into a low-level systems language and hardware development workbench while preserving the existing .rpr language and Python compatibility runtime. It is a local developer tool and Windows desktop IDE, not a hosted web service. Documentation was checked against the feature branch on **2026-11-23**.

## Source provenance and unified lowering

The Python frontend now carries half-open UTF-8 byte-range `Span` data from lexer tokens into the canonical stack IR. `CanonicalIR.source_map` provides a deterministic instruction-to-source mapping, including the original source name. The native C17 expression slice carries UTF-8 byte offsets from tokens through AST nodes into IR nodes, alongside the existing 1-based line/column coordinates. The coordinate and encoding contract is documented in [Source spans](docs/SOURCE_SPANS.md).

`MOST` remains an exact lexical alias profile, not an independent grammar: aliases normalize to canonical Reaper tokens. The same source-provenance expectations apply to every syntax profile. This does not make the native C17 frontend a complete implementation of the Python language runtime; see the [repository adoption standard](docs/REAPER_REPOSITORY_ADOPTION_STANDARD.md) for supported boundaries and project-specific integration roles.

## Purpose and implementation status

Reaper is being reoriented around systems programming: firmware, embedded software, platform components and hardware-adjacent development. Its expression-oriented `::` composition remains available, as do the Python reference runtime, CLI/REPL, Windows Studio, stdio LSP/DAP and optional NOO TAH integration.

**Available today:** a limited native scalar AOT path through C17, a partial C17 lexer/parser/IR core, a QCS hardware-description validation frontend, MCU profile/linker tooling, and a new checked MMIO descriptor API that dispatches only through a supplied host adapter.

**Still under development:** full native type/ownership/effect checking, a general machine-code/object backend, source-level hardware constructs, real OS-backed MMIO/IRQ/DMA services, and the complete hardware-focused Studio workspace. See [Hardware Language](docs/HARDWARE_LANGUAGE.md) for the staged migration and exact boundaries.

The intended audience is embedded and firmware developers, systems programmers, platform/driver engineers, compiler developers and educators.

### What is implemented

| Component | Current scope | Boundary |
|---|---|---|
| Python runtime | lexer, parser, interpreter, CLI, REPL, modules, closures, quotas and audit log | current executable reference |
| Typed results and streaming | `ResultValue<T, E>`, `map_ok`, `map_err`, `zip3_ok`, bounded single-use `StreamValue`, lazy fused `map/filter/fold`, strict numeric/RFC 3339 parsing and bounded map aggregation | interpreter-level implementation; no compile-time generic checking or native C17 stream lowering yet |
| Static type analysis | inferred primitive/list types, operator/index checks, mutability and call-arity diagnostics | partial; built into `reaper --check`, Studio and LSP |
| Reaper Studio | Windows IDE foundation, project tree/editor/debugger, plus systems/hardware overview with MCU profiles and capability boundaries | local desktop application; no live device inspector |
| LSP | stdio JSON-RPC, diagnostics, completion, hover, symbols, lexical navigation, semantic tokens, document formatting and local inferred-type checks | per-open-document; no cross-file type inference |
| Toolchain inventory | discovers compilers, builders, parsers, formatters, debuggers and WASM runtimes; pins binary hashes | PATH and SHA-256 only; discovered tools are never executed by inventory |
| DAP | stdio debug adapter, line breakpoints, stepping, stack and locals | statement-boundary debugging; trusted local programs only |
| NOO TAH | project/process management around the official Node.js runtime, npm/npx and Inspector | Node/V8/libuv are supplied by upstream Node |
| Native C17 + MMIO | lexer, expression parser, owned AST, checked i64 IR, limited lowering and checked MMIO adapter contract | experimental partial track; no physical mapping or Python-runtime parity |
| QCS / embedded tools | separate hardware-domain parser, JSON AST and bounded embedded helpers | reference/analysis tools, not hardware execution |
| Kora | optional standard-library helpers in seven manifest-backed modules | separate from the Reaper language runtime |

Catalogues and registries may contain proposed or reserved entries. An item in a catalogue is not automatically an implemented runtime feature. The capability pages record maturity and boundaries: [Features](docs/FEATURES.md), [Polyglot capability layer](docs/POLYGLOT_CAPABILITY_LAYER.md), [REAPER IDE](docs/REAPER_IDE.md), [NOO TAH](docs/NOO_TAH.md) and [Kora helpers](docs/KORA.md).

The image below is a capture of the Windows Studio application, not a browser-based playground.


## First-party application suite

Reaper now includes a 15-service application suite in `reaper/apps/`, with a versioned manifest, bounded JSON CLI, `.rpr` front-ends and regression tests. Start with [Application Suite](docs/APP_SUITE.md):

```sh
python -m reaper apps list
python -m reaper apps describe telemetry_guard
python -m reaper apps run telemetry_guard --input readings.json
python -m unittest tests.test_apps -v
```

The services run on the Python reference runtime. Actions that would require OS/device/network privileges are deliberately plan-only; see the application contracts for the exact boundaries.

## Related OS product: DuckOS

The seven-app **Mora** suite (Cockos, Kavun, Ka-bon, Gloverty, Po, Illidia and Unify) is specified in the separate [DuckOS project](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/PREINSTALLED_APPLICATIONS.md). It is an operating-system application layer, not a component of Reaper. This repository does not claim to ship those applications or provide their OS services. Its own capabilities and interfaces remain independently defined by this repository's source, tests and versioned contracts.

## Plugin runtime policy

The built-in product host now supports bounded input/output, per-plugin concurrency admission, observed deadlines and local readiness/metrics. See [Plugin execution policy](docs/PLUGIN_EXECUTION_POLICY.md). The Python deadline is observational, not forced cancellation.


### DuckOS systems-language target

The checked Reaper source target for DuckOS's boot handoff v1 contract is documented in [DuckOS target: boot-info v1](docs/DUCKOS_TARGET.md). It provides split-u64 range helpers, memory-region ordering, framebuffer validation and a two-region conformance model. The DuckOS CTest integration compares reference and native Reaper output with the C contract. This is an executable specification and migration gate, not a freestanding kernel replacement.


### Jora application factory

[DuckOS Jora](https://github.com/Ivan-VHS/DuckOS) is being integrated as the Jora platform and application store. Each generated application receives its own independent product name; application names must not contain Jora. It composes capability packs such as Text Editor + Audio Editor + Translator into a separately named application such as Sonaris, then generates a Reaper project scaffold and EN/RU/UK/MOST interface dictionaries. Name suggestions are derived from application capabilities and never reuse the platform brand. Graph variants can optimize for balance, latency, modularity, extensibility or minimum complexity, and are exported as JSON plus Mermaid diagrams. See [Jora application factory](docs/JORA_APPLICATION_FACTORY.md). Current packs are specifications rather than functioning editors; the generated project is statically checked but is not installable. Reaper is the only integrated source generator in this increment; additional compiler targets remain pending.

## Quick Start

### Requirements

- Python **3.10 or newer**. CI currently tests Python 3.10, 3.11 and 3.12.
- Tkinter for the Studio GUI (normally included with standard Python distributions; some minimal Linux Python packages split it out).
- Git.
- CMake **3.16+** and a C17 compiler only if you want to build the partial native track.
- Node.js is optional for NOO TAH. The compatibility workflow tests Node.js **22 and 24**; it is not required to run Reaper `.rpr` programs.

The Python package declares `setuptools>=68` as its build-system requirement and has no third-party runtime dependency list in `pyproject.toml`.

### Install the Python reference runtime

```sh
python -m venv .venv
# Windows PowerShell: .venv\Scripts\Activate.ps1
# Linux/macOS: source .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
python -m reaper examples/frameworks/federation_handlers_smoke.rpr
```

Open the Windows Studio with:

~~~sh
python reaper_desktop.py
~~~

Run the reference-runtime tests:

```sh
reaper-noo-tah version
reaper-noo-tah doctor
reaper-noo-tah check app.mjs
reaper-noo-tah run app.mjs
reaper-noo-tah npm run build
```

## Architecture and status

The native CLI exposes `reaper-c --frameworks` and `reaper-c --framework NAME` for framework discovery. Profile assessment is evidence-gated and review-only; it does not modify files or merge changes.

The .rpr reference runtime, partial native C17 work, developer tools and external runtime adapters are separate tracks. A catalogue entry or planned capability is not proof of implementation.

- [Implementation roadmap](docs/IMPLEMENTATION_ROADMAP.md)
- [Kora standard-library helpers](docs/KORA.md)
- [Documentation index](docs/README.md)
- [Shared ecosystem standards](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/SHARED_STANDARDS.md)
- [Project Evolution Ladder](docs/PROJECT_LADDER.md) · [Machine-readable rung](.github/project-ladder.v1.json)

A catalogue entry, policy contract or roadmap item is not proof of a completed native implementation. The reference runtime, partial C17 path, developer tools and external runtime adapters are tracked separately.

[Contributing](CONTRIBUTING.md) · [Security policy](SECURITY.md) · [Apache-2.0](LICENSE)
