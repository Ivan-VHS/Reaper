# Reaper — Flow-First Systems Language
<p align="center"><img src="assets/ivan-vhs-brand.svg" alt="Ivan-VHS engineering portfolio — Reaper" width="100%"></p>

![Ivan-VHS](assets/ivan-vhs-brand.svg)

**A flow-first language, semantic core and multi-surface compiler toolchain.**

**Make execution explicit. Give every effect a contract. Verify semantics before trusting a backend.**

Reaper is a systems programming language with its own UTF-8 source format (.rpr), semantic specification, diagnostics and developer tools. Programs are modelled as typed flows: data movement, state transitions, invariants and effects are intended to be visible and checkable rather than hidden inside host-language conventions.

## Desktop build and release

[**Reaper Studio Windows x64 build workflow**](.github/workflows/desktop-build.yml) · [GitHub Releases](https://github.com/Ivan-VHS/Reaper/releases)

The desktop workflow tests and packages the standalone Reaper Studio IDE; `v*` tags publish `Reaper-Studio-windows-x64.zip` to a GitHub Release. Reaper Studio runs the existing language runtime and keeps execution, debugging and editor interactions on their documented host paths. As of 2026-12-09, the published Releases page contains only a source-only preview and no attached Windows binary.


- **Flow-oriented composition.** The pipeline operator makes the movement of values between operations explicit.
- **Defined language semantics.** Syntax, evaluation order, bindings, control flow, values and failure behavior are specified independently of a particular backend.
- **Contracts and invariants.** Preconditions, postconditions, resource limits and state rules are part of the engineering model.
- **Explicit effects.** I/O, mutable state and privileged operations must have declared ownership and boundaries.
- **Source-aware diagnostics.** Language tools retain source locations and structured diagnostic identity.
- **Conformance-led compatibility.** Backend parity is claimed only for cases covered by the shared conformance corpus.

- **Flow composition:** the :: operator composes transformations in an explicit order.
- **Contracts:** supported constructs express preconditions, postconditions and state invariants.
- **Effects:** I/O, state changes and privileged operations have explicit boundaries.
- **Diagnostics:** stable diagnostic codes and source locations serve CLI and editor workflows.
- **Functionalitet:** versioned, declarative language-capability descriptors with validated parameters, dependency activation, inheritance and capability introspection.
- **Execution:** the Python reference runtime is the behavioral reference for the supported language slice.
- **KA profile:** Ukrainian keywords and Unicode identifiers map to the same canonical semantics.

The project is actively evolving. The distinctions below matter when choosing Reaper for a task.

| Component | Current scope | Status and boundary |
|---|---|---|
| Lexer, parser and semantic checks | Frontend for the supported language slice | Defined by semantic tests and conformance cases |
| Python runtime | Reference execution semantics | Primary behavioral reference |
| CLI and REPL | Check, run, inspect and report | Python package entry points |
| Reaper Studio | Tk desktop IDE for .rpr and .ka | IDE availability does not imply backend parity |
| LSP and DAP | Editor protocol services | Capabilities are tracked separately |
| Native C17 compiler | Checked IR and limited lowering path | Partial; not full language, ABI or runtime parity |
| Typed IR v2 contracts | Additive native effect/capability and ownership/region verifier over Typed IR v1 | Partial; no source producer, move/borrow data-flow proof or v2 backend consumer yet |
| VOLT//15 backend | Intrinsic-gated native subset | Not a general-purpose native backend |

The Python tree-walk runtime is retained as a temporary compatibility implementation and differential reference. It is not the normative definition of Reaper and should not be mistaken for the final production runtime. Native implementations must establish compatibility with tests rather than inherit it by assertion.

## Requirements and installation

Run the repository verification entry point from the project root:

## HopeYouRise deterministic runtime integration

This runs the configured reference/compatibility checks and native CTest suite. To understand what a passing result covers, use the [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md), [feature matrix](docs/FEATURES.md) and [conformance corpus](conformance/README.md) together. Tests prove only the cases they execute.

## Studio and interface identity

Reaper Studio is the developer-facing editing surface. Its shared application chrome follows **MORA**, the Ivan-VHS design system; editor-specific syntax colours, diagnostics, source hierarchy and debugging context remain distinct so that the language stays readable.

The ecosystem's canonical theme names are **MORA Light** and **MORA Dark**. Their availability in a particular build is determined by that build's implemented UI adapter, not by the existence of a theme token alone.

| Command or option | Purpose |
|---|---|
| python -m reaper FILE.rpr | Execute through the reference runtime |
| --check / --lint | Parse and analyze without executing source |
| --syntax-only | Limit checking to lexer and parser validation |
| review-proposal FILE.json [--root DIR] | Validate a bounded improvement proposal; optional local HEAD and source-digest verification |
| --engine treewalk / --engine vm | Select a reference execution engine |
| --json | Emit structured results and diagnostics |
| --profile | Report elapsed time and interpreter steps |
| --steps N, --items N, --text-length N | Set reference-runtime resource limits |
| --emit-c PATH | Emit the supported native C17 subset |
| --native PATH | Compile the supported native subset to a host executable |
| --capsule-root PATH | Opt in to local Capsule snapshots |

Use python -m reaper --help for the complete option list. Native FFI loading is opt-in through --allow-native-ffi; load only trusted libraries.

## NOO TAH JavaScript runtime

NOO TAH runs JavaScript through the installed Node.js runtime and can use npm/npx when their CLI modules are available. Process actions accept an optional bounded `--timeout SECONDS` (0.1–86400) through the `run`, `check`, `eval`, `repl`, `npm`, `npx`, `install` and `inspect` commands. The default remains unlimited for compatibility with long-running servers and interactive sessions; choose an explicit timeout for bounded scripts and package tasks.

~~~sh
python -m reaper.noo_tah run --timeout 30 scripts/check.mjs
python -m reaper.noo_tah npm --timeout 300 ci
~~~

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

## AETHER-2X power policy

The native C17 AETHER module adds a versioned telemetry ABI shared with Pytyliki, validation, deterministic power-profile policy and a capability-gated adapter for hints to the current application only. It does not implement privileged register writes or a hypervisor.

See [AETHER-2X power policy ABI](docs/AETHER_2X_POWER_CONTROL.md).

## Documentation and contribution

- [Multi-language native expansion](docs/REAPER_MULTILANGUAGE_NATIVE_EXPANSION_V1_RU.md)
- [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md)
- [Five-language convergence](docs/REAPER_FIVE_LANGUAGE_CONVERGENCE_V1_RU.md)
- [Feature matrix](docs/FEATURES.md)
- [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Conformance corpus](conformance/README.md)
- [KA source profile](docs/KA_UKRAINIAN_CODING_PROFILE_V1.md)
- [Studio guide](docs/REAPER_IDE.md)
- [Visual UI Builder v1](docs/REAPER_UI_BUILDER_V1.md)
- [Documentation index](docs/README.md)
- [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md)

Preserve syntax, semantic, IR, runtime and backend contracts when changing the language. Reaper is distributed under [Apache-2.0](LICENSE).

## Sovereign repository operations

This repository follows the [IVHS Triad 22 color system](design-system/IVHS_COLOR_SYSTEM_V1.md). Validate the canonical 22-color token contract with `python design-system/validate_palette.py`.

## Governance: approvals, amounts and language choice

## New contributor resources

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [Native migration status](docs/REAPER_NATIVE_MIGRATION_INDEX_V1.md) — cross-repository Python-exit gates and verified boundaries.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.

## Language Platform v2

The v2 bootstrap platform adds a single compile envelope for type/effect analysis and
Typed AST v2, a capability-gated runtime adapter, and a root-confined workspace manifest.
It preserves the existing .rpr surface and explicitly stages native/IR parity rather
than claiming it prematurely. Start with
[the Language Platform v2 specification](docs/REAPER_LANGUAGE_PLATFORM_V2.md) and the
[test suite](tests/test_language_platform_v2.py).

Run the bootstrap tools from a checkout:

    python -m reaper.platform_v2 check examples/platform_v2/main.rpr
    python -m reaper.platform_v2 run examples/platform_v2/main.rpr
    python -m reaper.platform_v2 project-check examples/platform_v2

