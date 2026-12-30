# Reaper: Flow-First Programming Language

> Reaper is a flow-first programming language with a Python reference runtime, explicit module system, developer tooling and an evolving native C17 implementation.

**English** · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## Language and runtime

- Lexer, parser, syntax profiles and a structured language runtime for .rpr source files.
- Static analysis and diagnostics through the command-line interface.
- Explicit module imports, isolated scopes, cached exports and dependency-cycle diagnostics.
- Canonical IR with a selectable Python bytecode VM; the tree-walk interpreter remains the compatibility path.
- REPL, JSON output, execution limits and optional hash-chained audit logs.
- Tooling and integrations for editors, frameworks and local project workbenches.

## Reaper Web Runtime

Build server-side web applications in .rpr: route handlers, JSON endpoints, HTML/text responses, escaped server-rendered templates, static assets, bearer authentication and host-granted capabilities. The reference host has no PHP dependency and runs only on numeric loopback addresses.

~~~sh
reaper-web serve examples/reaper_web/app.rpr
~~~

This is a Reaper web application stack, not a PHP syntax interpreter or Composer-compatible drop-in. See [Reaper Web Runtime v1](docs/REAPER_WEB_RUNTIME_V1.md) for the application model, security boundary and feature gaps.

## Reaper Native Web Runtime

The native C17 serving target runs trusted native Reaper Web ABI modules without a Python process. It provides bounded HTTP/1.1 sockets, route dispatch, a versioned application ABI, the existing SQLite facade, persistent sessions, and installable native targets.

~~~sh
cmake -S . -B build/native-web -DREAPER_ENABLE_SQLITE=ON -DREAPER_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/native-web --parallel --target reaper-web-native reaper-web-native-example reaper-web-native-tests reaper-database-tests
ctest --test-dir build/native-web --output-on-failure -R 'native-(database|web-runtime-sessions-and-sockets|http-request-line-and-head)'
~~~

The native serving app is currently a C ABI module, **not yet general `.rpr` AOT parity**. For the language boundary, runtime contract and Docker/systemd deployment profile, see [Reaper Native Web Runtime v1](docs/REAPER_NATIVE_WEB_RUNTIME_V1.md) and [deployment files](deploy/native-web/).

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

HYR is the canonical C17 2D runtime in `hyr/`. The current branch extends the existing entity, texture and sprite core with a shared renderer-neutral draw list, AABB contact solver, fixed-capacity PCM16 mixer, scene persistence and edit-command model, rollback snapshot/input timeline, optional SDL2 accelerated presentation and optional PNG/JPEG/WebP decoders. Reaper continues to own game policy; DAK or another trusted host owns file I/O, authenticated networking, process/device permissions and application lifecycle.

Build the standalone core:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

For SDL2 accelerated 2D presentation and PNG/JPEG/WebP import, install the system development libraries and configure with `-DHYR_ENABLE_SDL2_HOST=ON -DHYR_ENABLE_IMAGE_CODECS=ON`. The optional targets are `hyr-sdl` and `hyr-codecs`; they are not silently substituted when dependencies are absent.

HYR now has an AABB impulse solver and a real PCM mixer, but it is not a general-purpose 3D physics engine or a DAW-grade audio graph. The SDL2 path is accelerated 2D presentation, not a direct Vulkan/D3D12/Metal renderer. It includes keyboard/mouse/gamepad providers and an interactive scene viewport with selection, transform movement and undo/redo, but not yet a full outliner/inspector authoring suite. Rollback includes snapshots, ordered input frames and versioned packet framing, not a secure network transport or ready-made online-match protocol. These boundaries are documented in [HYR Engine v3](docs/HYR_ENGINE_V3.md); [v2](docs/HYR_ENGINE_V2.md) and [v1](docs/HYR_ENGINE_V1.md) remain historical specifications.

## Documentation and contribution

- [Reaper 2027 Language Quality Standard](docs/REAPER_2027_LANGUAGE_STANDARD.md) — 300 evidence-tracked qualities and six acceptance gates.

- [Reaper Improvement Modules v1](docs/REAPER_IMPROVEMENT_MODULES_V1.md) — backend conformance gate, diagnostic contracts, pure effects, .rpr/.ka conversion and bounded DAP pipeline trace.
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
