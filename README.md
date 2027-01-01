# Reaper — Flow-First Systems Language
<p align="center"><img src="assets/ivan-vhs-brand.svg" alt="Ivan-VHS engineering portfolio — Reaper" width="100%"></p>

[Ivan-VHS brand standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_BRAND_STANDARD_V1.md)

**Make execution explicit. Give every effect a contract. Verify semantics before trusting a backend.**

Reaper is a systems programming language with its own UTF-8 source format (.rpr), semantic specification, diagnostics and developer tools. Programs are modelled as typed flows: data movement, state transitions, invariants and effects are intended to be visible and checkable rather than hidden inside host-language conventions.

The language is defined by the **Semantic Core** and its versioned conformance corpus. A parser, runtime, compiler prototype or editor may implement part of that definition, but no implementation gets to redefine the language by itself.

<p align="center"><img src="assets/reaper-hero.svg" alt="Reaper flow-first language and execution pipeline" width="100%"></p>

[Start with the Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) · [Feature matrix](docs/FEATURES.md) · [Conformance corpus](conformance/README.md) · [Build and verify](#build-and-verify) · [Studio / IDE](docs/REAPER_IDE.md) · [Architecture](docs/ARCHITECTURE.md) · [Documentation index](docs/README.md)

Open the **Native Workbench** from View, the toolbar, or **Ctrl+Alt+W** for a live AST inspector, source-flow view, type/theme quality report, Reaper language templates and bounded source/AST exports. The workbench is native Tkinter UI and delegates parsing, type checking, execution and debugging to existing Reaper services. Its ZIP output is a source archive, not a compiled binary. It also opens a separate native **UI Builder** with editable component layers, a property inspector, interactive Tk preview, locale/device/theme controls, and versioned `.reaper-ui.json` documents (kept separate from Reaper grammar).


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
| Language definition, lexer/parser and reference execution | Implemented language slice documented by the Semantic Core | The specification and conformance corpus are normative |
| CLI and REPL | Available reference/developer tools | Verify the exact feature coverage before relying on a particular construct |
| Static type analysis | Conservative checks for supported expressions, operators, bindings, indexes and call arity | Partial; static analysis is not a proof of program correctness |
| Studio, LSP and DAP | Editor, diagnostics and debugger foundations | Partial; not every IDE or language-service feature is complete |
| Native C17 compiler path | Typed IR and a limited AOT subset | Partial; not a full interpreter or general machine-code backend |
| VOLT//15 | Fifteen native handlers and an intrinsic-gated runtime ABI | A native backend slice, not general .rpr source lowering |
| Privileged hardware services | Versioned contracts and reference models | No complete privileged runtime or target-qualified hardware backend is implied |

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

- [Four-Lens Improvement Guard](docs/NEURO_IMPROVEMENT_GUARD_V1.md)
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

See [the approval, amounts and language policy](docs/APPROVAL_BUDGET_LANGUAGE_POLICY_V1.md) and [its machine-readable profile](governance/approval-policy.v1.json). C, C++ and C# are accepted by module ownership and target constraints; no blanket migration is required. Money remains blocked until a currency, budget ceiling and approval bands are explicitly configured. Policy files do not replace GitHub Rulesets or verified CI enforcement.
