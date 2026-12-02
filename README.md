# Reaper — flow-first programming language

[CI](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml) · Python 3.10+ reference runtime · C17 native track · Windows Studio · Apache-2.0
**Developer:** [Ivan-VHS](https://github.com/Ivan-VHS)

Reaper is an expression-oriented language: `::` passes a value into the next operation. Python remains the executable compatibility reference; C17 is a developing native track, not yet a full replacement.

## Live Studio

<p align="center"><img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio running on Windows" width="100%"></p>
<sub>Live Windows 11 capture, 1920×1080.</sub>

## Capability matrix

| Area | Scope / state |
|---|---|
| Python runtime | lexer, parser, interpreter, CLI, REPL, modules, closures, quotas and audit |
| NOO TAH | official Node.js integration: V8/libuv, ESM/CommonJS, core APIs, streams, workers, npm/npx, N-API and Inspector; Studio JS run/check/debug/stop |
| Division/allocation | checked Euclidean division, balanced partition and proportional allocation |
| Reaper Studio | Windows IDE foundation: project tree, syntax coloring, line numbers, search, check/run, debugger, breakpoints, variables, call stack; semantic LSP/Git panels remain planned |
| Native C17 | lexer, expression parser, owned AST, checked IR and limited lowering |
| МОСТ | 54 exact aliases: 21 executable in reference subset, 33 lexically reserved |
| QCS 1.0 | separate hardware-domain parser and JSON AST; no hardware execution |
| THESIS | typed evidence graph; claims are not auto-verified |
| Registries | 813 feature proposals; 666 API contracts; 666 reserved token lexemes |
| Plugin platform | 18 built-ins plus manifest discovery and explicitly trusted local Python extensions; lifecycle/events/diagnostics in the Python reference host |
| Federation | OPlague snapshots, VentuSample pack v1, optional Pytyliki C ABI |
| Internal products | 18 Reaper modules with callable services and a Dropaul workflow planner |

## Internal product ecosystem

`python -m reaper.products --list` · `python -m reaper.products --describe Dropaul` · `reaper-products --run Dropaul plan_workflow --input '{"steps":[]}'`.

## IDE language and debug services

- `python -m reaper.lsp` — versioned UTF-16 LSP workbench with background indexing, completion, navigation and rename.
- `python -m reaper.dap` — DAP launch, line breakpoints, statement stepping, stack and local-variable inspection.
- Installed entry points: `reaper-lsp` and `reaper-dap`.

See [Experimental Language Workbench](docs/EXPERIMENTAL_LANGUAGE_WORKBENCH.md) for the current implementation boundary.

## Run and test

```sh
python -m reaper examples/flow.rpr
python -m reaper --check examples/flow.rpr
python -m reaper --repl
python -m unittest discover -s tests -v
```

NOO TAH integrates the official cross-platform Node.js runtime: V8, libuv, core APIs, ESM/CommonJS, streams, workers, child processes, npm/npx, N-API and Inspector. Reaper Studio provides JavaScript run/check/debug/stop, npm commands and runtime diagnostics. Commands: `reaper-noo-tah doctor`, `reaper-noo-tah run app.mjs`, `reaper-noo-tah npm run build`. See [NOO TAH architecture](docs/NOO_TAH.md).

Studio: `python reaper_desktop.py` (Windows). Native: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, then `cmake --build build --parallel` and `ctest --test-dir build --output-on-failure`.

```reaper
craft double(value) { yield value * 2 }
make result := [1, 2, 3] :: map(double) :: sum()
emit "result = " ++ text(result)
```

[IDE 666 contract](docs/IDE_666_IMPLEMENTATION.md) · [Plugin platform](docs/PLUGINS.md) · [Plugin manifest schema](schemas/ivan-vhs.plugin.v1.schema.json) · [Internal products](docs/INTERNAL_PRODUCTS.md) · [Features](docs/FEATURES.md) · [Language](LANGUAGE.md) · [Division](docs/DIVISION_ENGINE.md) · [Architecture](docs/ARCHITECTURE.md) · [813 registry](docs/REAPER_813_FEATURE_ARCHITECTURE.md) · [Federation](docs/PROJECT_FEDERATION_MATRIX.md) · [Docs index](docs/README.md)

[Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [Releases](https://github.com/Ivan-VHS/Reaper/releases) · [Apache-2.0](LICENSE)


## Kora plugins and Cockos REAPER applications

Kora provides 66 standard functions in seven manifest-backed modules: ZDORO, DILLY, BAPLAP, KALI, PYEMONT, LIUR and SRETUO. Three ready-to-load Lua ReaScripts run inside Cockos REAPER: **Track Health Dashboard** (read-only project diagnostics), **Prefix Selected Tracks** (undoable selected-track renaming), and **Marker and Region Report** (arrangement index in the ReaScript console). In REAPER use **Actions → Show action list → ReaScript → Load** and select a script from `reaper_scripts/kora/`. No standalone Node.js process is launched. See [Kora for REAPER](docs/KORA_REAPER.md). These are ReaScripts, not compiled VST/AU/CLAP effects.
