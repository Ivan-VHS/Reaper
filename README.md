# Reaper — flow-first systems programming language

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/dashboard.svg">
  <img src="assets/readme/dashboard-light.svg" alt="Reaper language and developer tools overview" width="100%">
</picture>

> A flow-first `.rpr` language, reference runtime and developing native C17 compiler/toolchain for bounded systems and hardware-adjacent programming.

**Specification**

| Field | Current record |
|---|---|
| Repository | [Ivan-VHS/Reaper](https://github.com/Ivan-VHS/Reaper) |
| Product status | Alpha / active development; multiple implementation tracks |
| Product version | No single unified release version declared |
| Python package | `reaper-lang 0.1.0`, Python 3.10+ |
| Native track | C17 / CMake 3.16+; partial compiler and host ABI components |
| Runtime platforms | Windows, Linux, macOS (reference runtime) |
| Desktop platform | Windows Studio |
| License | [Apache-2.0](LICENSE) |
| Code of Conduct | Not published (no root `CODE_OF_CONDUCT.md`) |
| Last documentation review | 2026-11-26 |

<picture><source media="(prefers-color-scheme: dark)" srcset="assets/readme/dashboard.svg"><img src="assets/readme/dashboard-light.svg" alt="Reaper language and developer tools overview" width="100%"></picture>

## Contents

- Reaper source language, lexer/parser, reference runtime and diagnostics.
- CLI, REPL, Windows Studio foundation, LSP and DAP services.
- Experimental native C17 implementation; it is not yet feature-equivalent to the reference runtime. The native core now includes a shared typed HIR/MIR/LIR contract for bounded scalar and aesthetic nodes, an expression-AST-to-HIR frontend (i64/f64/text/bool and same-type numeric arithmetic), plus deterministic C17 instruction-table emission; full language/backend parity remains incomplete.
- NOO TAH delegates JavaScript execution to the official Node.js runtime.
- Jora application scaffolding and capability composition; catalog packs remain specifications, not installable editors.
- PLAGUE 1.0.0 repository-evolution foundation is proposed in a separate open PR. The native C17 core also now provides SHA-256-pinned patch descriptors and a fail-closed transaction engine contract for signed grants, path scopes, isolated workspaces, sandboxed registered checks, topic-branch publication, audit and rollback. Concrete Windows/POSIX Git and sandbox adapters are not yet shipped, and SOMO apply remains blocked.
- RAAEF adds a proposed Reaper-native typed aesthetic-profile pipeline and architecture/design/source evolution planner. Its C17 core IR now handles the bounded scalar/design node set, but compilation of the full imported .rpr family and native renderer integration remain pending.

See [Framework catalogue](frameworks/README.md), [Aesthetic & Architecture Evolution](docs/AESTHETIC_EVOLUTION.md), [Native typed compiler IR](docs/NATIVE_IR_EXECUTION.md), [Native evolution apply engine](docs/REAPER_AUTONOMOUS_EVOLUTION.md), [Features](docs/FEATURES.md), [Architecture](docs/ARCHITECTURE.md), [Hardware Language](docs/HARDWARE_LANGUAGE.md), [Jora factory](docs/JORA_APPLICATION_FACTORY.md), [PLAGUE](docs/PLAGUE.md), [Studio and IDE](docs/REAPER_IDE.md) and [NOO TAH](docs/NOO_TAH.md).

## Quick start

Requirements: Python 3.10+; Git is recommended. Install the editable package:

```sh
python -m reaper apps list
python -m reaper apps describe telemetry_guard
python -m reaper apps run telemetry_guard --input readings.json
python -m unittest tests.test_apps -v
```

Start the REPL or Studio:

```sh
python -m reaper --repl
python reaper_desktop.py
```

Run the reference-runtime tests:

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

    python -m venv .venv
    python -m pip install -e .
    python -m reaper --check examples/flow.rpr
    python -m reaper examples/flow.rpr

Open the Windows Studio with:

    python reaper_desktop.py
    python -m reaper --repl

Run the reference-runtime tests:

    python -m unittest discover -s tests -v

The CLI help and the [runtime platform reference](docs/RUNTIME_PLATFORM.md) define command options and limits.

## Native C17 track

Requirements: CMake 3.16+ and a C17 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The native track includes lexer/parser, Canonical IR, optimizer/lowering and tested ABI/tooling components. It remains a partial compiler implementation; do not infer complete language support, general-purpose machine-code generation or freestanding kernel compilation.

## Interfaces and ecosystem

| Interface | Direction / use | Boundary |
|---|---|---|
| Pytyliki C ABI v1 | Optional native metric calls | Explicit trusted library path; in-process native code |
| OPlague device snapshot v1 | Read-only JSON import and comparison | Snapshot is evidence, not certification |
| VentuSample pack v1/v2 | File-based metadata inspection | Manifest metadata; WAV assets are not modified |
| DAK integration | Policy and contract relationship | Host/reference contracts do not imply kernel integration |

See [Federated Integration](docs/FEDERATED_INTEGRATION.md), [System Runtime ABI v1](docs/SYSTEM_RUNTIME_ABI_V1.md) and the [NEXUS federation profile](docs/NEXUS_FEDERATION_PROFILE_V1.md). Peer projects retain independent release cycles and licenses.

## Limitations and security boundaries

> Execution quotas are resource limits, not a security sandbox for arbitrary untrusted programs.

The Python reference runtime remains the compatibility default. Native C17 is partial; self-hosting covers a tested frontend subset, not a complete self-hosted compiler. Static type analysis is conservative and leaves unknown host/module values unresolved. The MMIO C API validates descriptors and capabilities through a host-supplied adapter; it does not map physical memory or operate hardware by itself.

Native FFI executes trusted native code in-process. Only explicitly selected ABI-compatible libraries should be loaded. Filesystem, process, network, clock and shell effects are separate capability boundaries. Hardware/embedded documentation includes reference and simulation surfaces; it must not be interpreted as firmware flashing or live hardware debugging.

The current package version and CMake project version describe separate artifacts. No single unified Reaper product release is declared.

## Documentation and contribution

Start with [Documentation Index](docs/README.md) and [Information Architecture](docs/INFORMATION_ARCHITECTURE.md).

- [Feature matrix](docs/FEATURES.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Architecture foundation: 66 concepts](docs/REAPER_ARCHITECTURE_FOUNDATION_66.md)
- [Runtime platform and quotas](docs/RUNTIME_PLATFORM.md)
- [Native compiler](docs/NATIVE_COMPILER.md)
- [Hardware language](docs/HARDWARE_LANGUAGE.md)
- [Studio and IDE](docs/REAPER_IDE.md)
- [Diagnostics](docs/errors/DIAGNOSTICS.md)
- [Shared documentation standard](docs/UNIFIED_DOCUMENTATION_STANDARD.md)

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing syntax, runtime behavior or public contracts. Security reports follow [SECURITY.md](SECURITY.md). The project is licensed under [Apache-2.0](LICENSE); retain third-party attribution and notices.

## Versioning and history

The Python distribution currently declares `0.1.0`; the native CMake project declares `0.2.0`. These version fields apply to different deliverables and are not a unified language release number. The project remains in alpha development. Release history and compatibility transitions should be linked to actual Git tags, release artifacts and migration documents; do not infer stable API status from package metadata.
