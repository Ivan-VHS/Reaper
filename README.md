
<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="assets/readme/hero-banner-dark.svg"><source media="(prefers-color-scheme: light)" srcset="assets/readme/hero-banner-light.svg"><img src="assets/readme/hero-banner-light.svg" alt="Reaper systems language and developer studio" width="880"></picture></p>
<h1 align="center">Reaper — Systems Programming Language and Developer Studio</h1>
<p align="center"><strong>A flow-first language with a Python reference runtime, CLI, Windows Studio, stdio LSP/DAP services and a separately evolving native C17 track.</strong></p>
<p align="center"><a href="https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml"><img alt="Python CI" src="https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/ci.yml?branch=main&style=flat-square&label=Python%20CI"></a> <a href="https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml"><img alt="Windows Studio" src="https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/desktop-build.yml?branch=main&style=flat-square&label=Windows%20Studio"></a> <a href="LICENSE"><img alt="Apache-2.0" src="https://img.shields.io/github/license/Ivan-VHS/Reaper?style=flat-square"></a></p>

[Quick start](#quick-start) · [Revival](#documentation-revival) · [Visuals](#visual-overview) · [Architecture](#architecture) · [Docs](docs/README.md)

<picture><source media="(prefers-color-scheme: dark)" srcset="assets/readme/dashboard.svg"><img src="assets/readme/dashboard-light.svg" alt="Reaper language and developer tools" width="100%"></picture>

[![CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/ci.yml?branch=main&style=flat-square&label=CI)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml) [![Apache-2.0](https://img.shields.io/github/license/Ivan-VHS/Reaper?style=flat-square)](LICENSE)

**Status:** the Python reference runtime, CLI/REPL, Windows Studio foundation, stdio LSP/DAP services and a partial native C17 track are present. Native compiler parity and privileged hardware services are not complete.

## Project constitution and code style

- [Reaper Psychoporter 666 Code](docs/PSYCHOPORTER_666.md) defines the language's naming, syntax, architecture, error handling, tests, tooling, human layer and security principles.
- [Ivan-VHS Code Style](docs/IVAN_VHS_CODE_STYLE.md) defines the active implementation and review style.
- [Psychoporter cognitive-ergonomics profile](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/PSYCHOPORTER_CODE_STYLE.md) is the shared reader-centred engineering profile.

The 666 Code distinguishes current syntax, target capabilities and host/platform responsibilities. It does not claim that future compiler, runtime or hardware features are already implemented. Source, tests, CI and the maturity notes below remain authoritative.

## What is included

- Reaper source language, lexer/parser, reference runtime and diagnostics.
- CLI, REPL, Windows Studio foundation, LSP and DAP services.
- Experimental native C17 implementation; it is not yet feature-equivalent to the reference runtime.
- NOO TAH delegates JavaScript execution to the official Node.js runtime.
- Jora application scaffolding and capability composition; catalog packs remain specifications, not installable editors.

See [Features](docs/FEATURES.md), [Architecture](docs/ARCHITECTURE.md), [Hardware Language](docs/HARDWARE_LANGUAGE.md), [Jora factory](docs/JORA_APPLICATION_FACTORY.md), [Studio and IDE](docs/REAPER_IDE.md) and [NOO TAH](docs/NOO_TAH.md).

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
~~~

Open the Windows Studio with:

~~~sh
python reaper_desktop.py
~~~

Run the test suite:

~~~sh
python -m unittest discover -s tests -v
~~~

## Documentation revival

| Before | Revival documentation |
|---|---|
| Single static banner | Matching light/dark SVG hero with fallback alt text |
| Runtime and native compiler maturity easy to conflate | Explicit Python reference vs partial native C17 boundary |
| UI screenshot and data-flow drawing mixed together | Real Windows Studio capture plus a separately labelled workflow illustration |
| Broad feature descriptions | Concrete service, platform and language-service limits |
| Long navigation | Topic hubs, information map and publishing standard |

This is a documentation refresh, **not a new Reaper language version or release**. Verify feature maturity in source, tests and [FEATURES.md](docs/FEATURES.md).

## Current implementation

### Optional NOO TAH / Node.js checks

Install Node.js from the official distribution and make `node` available on `PATH`, then run:

```sh
reaper-noo-tah version
reaper-noo-tah doctor
reaper-noo-tah check app.mjs
reaper-noo-tah run app.mjs
reaper-noo-tah npm run build
```

These commands operate on the selected local Node project. If the project starts its own HTTP server, its port is controlled by that project; Reaper itself does not expose a web preview URL.

## Reproducible workflows, examples and data

The checked-in examples are local source programs, not responses from a live API:

- `examples/flow.rpr` is the basic language smoke example.
- `examples/duckos_ritual_trap_grid.rpr` is a DuckOS Concrete Thump companion that calculates swing timing markers; it does not render audio or create MIDI.
- `examples/device_audit.rpr` demonstrates a read-only audit path and produces a versioned JSON report when run.
- `tests/` contains parser, runtime, language-service, debugger, registry and integration tests.
- The NOO TAH conformance suite tests Node built-ins, ESM/CommonJS, streams, workers, child processes and loopback HTTP/TCP. It does not rely on a public test service.

Try the core scenarios:

1. **Syntax only:** `python -m reaper --check examples/flow.rpr`; expect diagnostics or a successful parse without program execution.
2. **Run the example:** `python -m reaper examples/flow.rpr`; inspect the emitted result.
3. **Alternative execution engine:** `python -m reaper --engine vm examples/flow.rpr`; compare with the default tree-walk engine.
4. **Interactive prompt:** `python -m reaper --repl`; exit the prompt to end that in-memory session.
5. **LSP service:** `python -m reaper lsp`; it reads framed JSON-RPC from stdin and writes protocol messages to stdout.
6. **DAP service:** `python -m reaper dap`; use a trusted local program for launch and statement-boundary debugging.
7. **Node compatibility:** `node --test tests/noo_tah/conformance.test.mjs`; tests use local loopback networking and Node built-ins.

The CLI applies explicit resource limits: by default, one million execution steps, 100,000 collection items, one million characters of text, a 64 MiB managed heap and 64 simultaneously open managed files. The values can be changed through documented CLI options. A limit is an interpreter guardrail, not an OS-level sandbox.

Runtime state lives in the process and in files the operator chooses. An optional `--audit-log PATH` appends a local hash-chained execution journal; `--verify-audit-log PATH` checks it. Closing the process ends the active memory session but does not delete source files or journals. There is no browser localStorage, sessionStorage, IndexedDB or cookie state.

## Configuration, environment and trust

There is no root `.env.example`, Docker Compose web stack, hosted account system, demo login, CORS policy or application HTTPS setup. The Python runtime works without Node.js. NOO TAH has three documented environment overrides:

| Variable | Purpose | Default / behavior |
|---|---|---|
| Python reference runtime | Lexer, parser, interpreter, scopes, values, quotas and CLI/REPL | Compatibility reference |
| Static analysis | Conservative AST/type diagnostics in check, Studio and LSP | Static-only; does not execute source |
| Studio | Windows editor/debugger, command palette and MCU profile views | No live device inspector |
| LSP | stdio, UTF-16 positions, local diagnostics, completion, hover and symbols | Document-local; no cross-file type inference |
| DAP | Launch, line breakpoints, statement-boundary stepping, stack and locals | Documented runtime subset |
| Native C17 | Lexer, expression parser, owned AST, checked i64 IR and limited lowering | Partial; not full language parity |
| QCS / hardware contracts | Syntax validation and checked MMIO descriptor API | No physical mapping or complete device runtime |
| NOO TAH | Optional integration with official Node.js | Node.js is not required for .rpr execution |

## Visual overview

<table><tr><td width="50%"><a href="assets/screenshots/reaper-studio.png"><img src="assets/screenshots/reaper-studio.png" alt="Captured Reaper Studio window running on Windows" width="100%"></a><p><sub><strong>Real Studio capture</strong> — Windows desktop, 1920×1080.</sub></p></td><td width="50%"><img src="assets/readme/workflow.svg" alt="Reaper source, parser, Python runtime and developer services workflow" width="100%"><p><sub><strong>Architecture illustration</strong> — the implemented source-to-tooling path, not a UI screenshot.</sub></p></td></tr></table>

## Architecture

~~~mermaid
flowchart LR
  A[.rpr source] --> B[Lexer and parser]
  B --> C[AST and source spans]
  C --> D[Python reference runtime]
  D --> E[CLI / REPL]
  D --> F[Windows Studio]
  D --> G[stdio LSP / DAP]
  C -. partial track .-> H[Native C17 IR and limited lowering]
  I[Optional Node.js] --> J[NOO TAH adapter]
~~~

The native C17 path is deliberately shown as a separate partial branch. It is not treated as equivalent to the Python reference runtime.

## Configuration and trust

There is no hosted web service, account system or root .env contract. NOO TAH accepts these optional path overrides:

| Variable | Purpose |
|---|---|
| NOO_TAH_NODE | Explicit Node executable path |
| NOO_TAH_NPM_CLI | Explicit npm-cli.js path |
| NOO_TAH_NPX_CLI | Explicit npx-cli.js path |

Useful runtime switches include --check / --lint, --engine treewalk|vm, --allow-native-ffi and bounded resource options such as --steps, --items, --text-length, --heap-bytes and --open-resources. FFI is disabled unless explicitly allowed. The interpreter is not an OS sandbox; only run trusted programs and libraries.

## Repository map

| Path | Responsibility |
|---|---|
| reaper/ | Python language frontend, runtime and command services |
| native/ / src/ | Partial C17 implementation and native contracts |
| examples/ | Runnable .rpr programs |
| tests/ | Runtime, parser, diagnostics and integration tests |
| editors/vscode/ | Syntax-only VS Code support |
| docs/ | Language, compiler, runtime, IDE and hardware contracts |
| assets/readme/ | Theme-aware hero and workflow illustration |
| .github/workflows/ | Python CI, Windows Studio build and integrations |

## Verification and roadmap

~~~sh
python -m unittest discover -s tests -v
python -m reaper --check examples/flow.rpr
git diff --check
~~~

When changing the native track, also configure and run the repository's CMake/CTest targets. Read [Architecture](docs/ARCHITECTURE.md), [Features](docs/FEATURES.md), [Hardware Language](docs/HARDWARE_LANGUAGE.md), [IDE contract](docs/REAPER_IDE.md) and the [information architecture map](docs/INFORMATION_ARCHITECTURE.md) for current maturity and next milestones.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md), [README Visual Standard](docs/README_VISUAL_STANDARD.md) and [SECURITY.md](SECURITY.md). Changes to grammar, diagnostics, runtime quotas, LSP/DAP or native contracts should include focused regression tests.

## License

[Apache-2.0](LICENSE).
