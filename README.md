![Ivan-VHS / Reaper](assets/ivan-vhs-brand.svg)

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

**Reaper is an expression-oriented language built around readable syntax and explicit data flow.** Its `::` operator passes a value into the next operation. The repository contains a Python reference interpreter, a developing native C17 implementation and the first Reaper-written self-hosting frontend component.

**Engineering standard:** [Unified Engineering Standard](docs/UNIFIED_ENGINEERING_STANDARD.md) — common rules for language semantics, reference/native parity, interoperability and verification.

## Example

```reaper
craft double(value) {
    yield value * 2
}
make numbers := [1, 2, 3, 4]
make answer := numbers :: map(double) :: sum()
emit "answer = " ++ text(answer)
```

## 666-token symbolic catalogue

Reaper includes a canonical 666-entry vocabulary of unique three-symbol lexemes, with no digits, over `: ; [ { ] } + = _ - *`. The Python and native C lexers recognize the reserved codes; inspect them with `reaper --catalog`, `--catalog-group memory` or `--catalog-token ':::'`. Reserved catalogue entries are not yet executable operations. See [the token catalogue](docs/TOKEN_CATALOG.md).

## 66-language systems capability matrix

Reaper exposes a capability catalogue covering memory ownership, linear resources, regions, compile-time programming, C ABI/FFI, concurrency, formal verification, embedded targets, SIMD and GPU/shader toolchains. The duplicate Clay and Nimrod/early-Nim source entries remain explicit aliases. Compiler discovery is separate from native backend implementation.

```bash
reaper --glyphs
reaper --glyphs-json
reaper --systems-languages
reaper --systems-languages --language-profile reaper
reaper --available-languages --language-profile reaper
reaper --systems-json
```

Toolchain checks are PATH-only: they do not run or install compilers. The matrix is included in Python package data and its tests are registered with CTest.

## 66 low-level reference ecosystems

A second, separate registry preserves the 66 low-level and specialized entries supplied for Reaper: CPU assembly targets, systems languages, stack/register VMs, HDL, GPU/parallel toolchains and esoteric machines. It complements the existing systems-language capability matrix rather than replacing it.

```sh
reaper compat verify
reaper compat list
reaper compat list --profile reaper
reaper compat list --profile embedded
reaper compat list --category hdl
reaper compat list --profile gpu
reaper compat show "RISC-V"
reaper compat show "LLVM IR" --json
```

The registry maps each ecosystem to Reaper compiler layers and capability tags, and performs PATH-only discovery of candidate toolchain executables. It does not invoke external tools, translate all 66 syntaxes, or claim that 66 backends are implemented. All entries are currently **catalogued-only**. See [the reference ecosystem bridge](docs/REFERENCE_ECOSYSTEM_BRIDGE.md) and [the machine-readable registry](reaper/reference_ecosystems.json).

## Systems architecture matrix

Reaper complements its 66-position language and toolchain matrix with **14 CPU, MCU and virtual-ISA architecture profiles**. Use `python -m reaper --systems-architectures`, `--architecture-profile reaper`, `--available-architectures` or `--architectures-json`. Toolchain checks only look up executable names on PATH; they do not compile or run external code. See [the architecture matrix](docs/SYSTEMS_ARCHITECTURE_MATRIX.md).

## Systems ecosystem integration matrix

Reaper also includes a separate, validated **40-entry systems ecosystem registry** spanning the seven requested ISA families, nine systems languages, five HDLs, nine VM/bytecode systems and ten specialized/GPU environments. It provides exact target lookup, project-profile ranking, category filtering, JSON output and PATH-only toolchain discovery:

```bash
python -m reaper --systems-ecosystems
python -m reaper --ecosystem-category isa
python -m reaper --ecosystem-profile reaper
python -m reaper --ecosystem "RISC-V"
python -m reaper --available-ecosystems
python -m reaper.systems_ecosystems --verify
```

Discovery does not execute compilers or prove backend support. The registry is an integration contract and capability map, not 40 bundled compilers, emulators, HDL simulators or GPU runtimes. See [Systems ecosystem integration](docs/SYSTEMS_ECOSYSTEM_INTEGRATION.md).

## Implemented today

- **Python reference runtime:** Python 3.10+, tree-walking interpreter, lexer, parser, runtime, CLI and standard-library tests.
- **Language core:** Unicode identifiers, comments, strings, functions and closures, recursion, immutable `make`, mutable `vary` with explicit `change`, conditionals, iteration and flow composition.
- **Punctuation glyph registry:** 666 unique digit-free operator tokens; first 120 are callable memory/buffer/arena primitives in the Python runtime, with maximal-munch lexing in Python and C17. Remaining entries are explicitly reserved.
- **Built-ins and diagnostics:** higher-order collection operations (map/filter/fold/reduce), stable key sorting, chunking/slicing/flattening/de-duplication, UTF-8 string utilities, source-aware errors and bounded execution.
- **Metric standard library:** L1/L2/L-infinity norms, normalization, Euclidean/Manhattan/Chebyshev distances, cosine similarity, angles, projections and centroids, alongside quadratic forms and non-Euclidean models.
- **CLI:** --lint, persistent line-oriented --repl, structured --json, --profile, selectable `--engine vm`, `--module-graph`, and opt-in `--allow-native-ffi`.
- **`.rpr` modules:** explicit import/export, isolated module scopes, cached exports, dependency graphs and cycle diagnostics.
- **Managed runtime resources:** tracked heap ledger, mark/sweep roots, LIFO regions, bounded text-file handles and deterministic cleanup.
- **C ABI / Pytyliki:** opt-in typed bridge for the public `pl_*` API and Pytyliki ABI v1. Reaper can query native MCU profiles and reuse Pytyliki’s overflow-checked FLASH/SRAM budget through `pytyliki_embedded_profiles` and `pytyliki_embedded_budget`.
- **40-entry systems ecosystem integration layer:** ISA, systems-language, HDL, VM/bytecode and GPU/esoteric descriptors with schema validation, target selection, project ranking and PATH-only toolchain discovery. Foreign backends remain separately gated.
- **Canonical IR / VM:** selectable Python bytecode VM over Canonical IR; tree-walk remains the default compatibility engine.
- **Reaper Studio debugger:** statement breakpoints (F9), step/continue/stop, variable inspector and call stack.
- **Native C17 track:** lexer, expression parser and owned AST, verified integer Canonical IR, checked constant folding, a limited AST-to-IR lowering slice, CLI bring-up and C tests.
- **Self-hosting bootstrap — Stage 0 + partial Stage 1:** `selfhost/lexer.rpr` implements tokenization and `selfhost/parser.rpr` implements a Reaper-written Pratt expression parser with the real `::` flow operator, precedence, right-associative exponentiation, list literals, calls and indexing. Bootstrap assertions and Python/CTest tests cover both programs. The lexer still has an ASCII-identifier gap; the parser does not yet cover declarations, blocks or statement grammar and does not replace the reference frontend. See [the bootstrap plan](docs/SELF_HOSTING_BOOTSTRAP.md).
- **MOST:** an exact Russian keyword-alias profile over REAPER 0.1. It reuses REAPER's grammar, parser, AST, standard operations and runtime; the Python reference executes a limited Russian subset, while the C17 lexer exposes canonical REAPER token spellings. No separate language engine is planned.

The C implementation is not yet a full language interpreter. Full REAPER declarations/blocks, type checking, ownership analysis, native code generation and WASM are not complete. МОСТ adds no separate parser or intent-resolution layer. Python remains the compatibility reference until runtime and CLI parity is demonstrated.

## Quantum Contour Syntax (QCS)

Reaper provides an independent QCS 1.0 frontend for hardware-domain source files. It includes a position-aware lexer, recursive-descent frame/declaration parser, Pratt expressions, a JSON-serializable AST and a 65-domain registry. It does not alter the existing `.rpr` grammar or claim that hardware operations and invariants are executable/proven.

```sh
reaper-qcs check examples/qcs_irq.qcs
reaper-qcs tokens examples/qcs_irq.qcs
reaper-qcs ast examples/qcs_irq.qcs
python -m reaper.qcs check examples/qcs_irq.qcs
```

The native C11 companion in Pytyliki provides frame-aware validation and AST inspection. See [QCS frontend specification](docs/QCS_FRONTEND.md).

## Runtime platform

Contracts and examples: [RUNTIME_PLATFORM.md](docs/RUNTIME_PLATFORM.md).

```sh
python -m reaper --engine vm examples/flow.rpr
python -m reaper --module-graph examples/modules/main.rpr
python -m reaper --heap-bytes 67108864 --open-resources 64 examples/flow.rpr
python -m reaper --allow-native-ffi path/to/ffi_program.rpr\nreaper --embedded-targets
```

The managed heap is an accounting and reachability layer over Python's allocator (`sys.getsizeof`), not a separate physical allocator or process-RSS cap. The bytecode VM currently runs in the Python reference runtime; the native C17 core is not claimed to have VM parity. Native FFI runs in-process, requires trusted ABI-compatible libraries, and ctypes cannot guarantee portable physical library unloading.

## Desktop workbench

Reaper Studio provides a native Windows desktop editor and execution window for the Python reference runtime. It is a practical source workbench, not a claim that the developing C17 runtime has reached feature parity.

## Run the Python interpreter

Requirements: Python 3.10 or newer. No third-party runtime dependencies.

```bash
git clone https://github.com/Ivan-VHS/Reaper.git
cd Reaper
python -m reaper examples/hello.rpr
python -m reaper examples/flow.rpr
python -m reaper --check examples/flow.rpr
python -m reaper --repl
python -m reaper --json --profile examples/flow.rpr
python -m reaper polyglot init --target-language Spanish --code es --support-language Russian
python -m reaper polyglot plan
python -m reaper polyglot status
python -m unittest discover -s tests -v
```

Editable CLI installation:

## Consolidated engineering updates

## Build the native C17 core

Requirements: CMake and a C17-capable compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/reaper-c --tokens examples/hello.rpr
./build/reaper-c --evolution-status
```

The native executable currently exposes the implemented bring-up and analysis paths; it is not a drop-in replacement for the Python interpreter.


## Native desktop application

**Reaper Studio** adds a Windows x64 desktop workbench on top of the existing Python reference runtime: edit `.rpr` files, open/save source, parse-check a program, run it, and inspect output/errors. The C17 implementation remains a separate developing core; the desktop app does not claim full C-runtime parity.

- [Windows x64 Releases](https://github.com/Ivan-VHS/Reaper/releases)
- [Desktop build workflow and CI artifacts](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml)
- [Latest workflow runs](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml?query=branch%3Amain)

A successful workflow run uploads `Reaper-Studio-windows-x64.zip`; a `v*` tag publishes the same archive as a GitHub Release. Run from source with Python 3.10+ using `python reaper_desktop.py`.


## Polyglot immersion

Reaper now includes a local-first language-learning subsystem in its Python reference package: multi-language profiles, an offline content library, contextual phrase cards, spaced repetition, adaptive daily plans, comprehensibility estimates, practice logs and JSON export.

```sh
reaper polyglot init English --native Russian --level A0 --minutes 45
reaper polyglot content add lesson.srt --kind dialogue --level A1
reaper polyglot phrase add "Could you say that again?" --translation "Не могли бы вы повторить?" --context "Polite clarification"
reaper polyglot plan
reaper polyglot review
reaper polyglot report
```

Data is stored locally in SQLite.

Profiles also retain script-family defaults/overrides, tonal-language guidance, phonetic focus and a temporary romanization bridge. Phrase cards support personal examples and optional learner-supplied frequency ranks; reports show a coarse exposure phase. These are practice aids, not proficiency predictions. The 70–90% content band is a transparent estimate based on reviewed phrase cards, not an automatic comprehension test. Media playback, ASR/TTS, automatic translation and AI pronunciation scoring are not yet implemented. See [Polyglot immersion guide](docs/POLYGLOT_IMMERSION.md).

## Programming-language polyglot

A separate `polyglot-code` subsystem models programming-language learning as engineering practice: semantic concept tracking, execution and memory models, cross-language comparisons, katas, idiom notes, an error journal, adaptive study plans and progress export. It does not replace or alter the natural-language `polyglot` command.

```sh
reaper polyglot-code init Rust --known C,C++ --level working --minutes 60
reaper polyglot-code concept list
reaper polyglot-code compare memory --known-language C++ --known-model "References and RAII" --target-model "Ownership and borrowing"
reaper polyglot-code kata list
reaper polyglot-code plan
reaper polyglot-code diagnose
reaper polyglot-code report
```

The subsystem uses a separate local SQLite database. Toolchain discovery is PATH-only; it does not install compilers or execute learner code. Kata status and proficiency are explicitly self-recorded, not automatically graded. See [Programming-language immersion guide](docs/POLYGLOT_CODE.md).

## Design and safety boundaries

Programs are tokenized, parsed into an AST and evaluated by a bounded interpreter. Console effects are explicit through operations such as `emit`, `say` and `ask`. Ordinary expressions do not silently gain filesystem, network, clock, process, shell or hardware access.

Default runtime quotas include 1,000,000 execution steps, 256 nested calls, 100,000 collection items and 1,000,000 characters from text concatenation. These are resource guardrails, **not a security sandbox**. Do not treat execution of untrusted programs as isolated from the host.

## Polyglot code absorption and language evolution

OmniCore adds a bounded, local-first ingestion path for external codebases. It recognizes source files, grammar artifacts, build manifests and JSONL runtime traces; normalizes supported syntax into a UAST; extracts evidence for language features; and produces deterministic, reviewable `lang-evo-*` proposals with provenance. Python uses its standard AST, optional installed Tree-sitter grammars may be used, and other languages currently use a conservative structural fallback.

```sh
reaper absorb ./external-project
reaper absorb ./external-project --mode co-design
reaper absorb ./external-project --json --include-uast --output ./omnicore-report.json
reaper absorb ./external-project --proposal-dir ./.reaper/evolution/proposals --memory ./.reaper/evolution/memory.json
```

M1 is analysis/proposal-only in every mode: it does not execute foreign code, run toolchains, access the network, rewrite sources or publish changes to the language core. Full parsers, static type/CFG/ownership/effect analysis, isolated runtime replay, differential verification, code generation and native C17 ingestion remain later acceptance-gated milestones. See [OmniCore Language Evolution Engine](docs/OMNICORE_LANGUAGE_EVOLUTION.md).

## Documentation

- [Language reference](LANGUAGE.md)
- [Quantum Contour Syntax frontend](docs/QCS_FRONTEND.md)
- [Runtime platform: modules, heap, FFI, VM and debugger](docs/RUNTIME_PLATFORM.md)
- [Runtime and CLI implementation update (20 Nov 2026)](docs/IMPLEMENTATION_UPDATE_2026-11-20.md)
- [Unified REAPER/MOST architecture](docs/REAPER_UNIFIED_ARCHITECTURE.md)
- [48-point engineering architecture and acceptance roadmap](docs/ENGINEERING_48_ROADMAP.md)
- [Self-hosting bootstrap plan](docs/SELF_HOSTING_BOOTSTRAP.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Concatenation and composition architecture](docs/CONCATENATION_ARCHITECTURE.md)
- [Orthogonal metric engine](docs/ORTHOGONAL_METRIC_ENGINE.md)
- [Systems architecture matrix](docs/SYSTEMS_ARCHITECTURE_MATRIX.md)
- [Systems ecosystem integration](docs/SYSTEMS_ECOSYSTEM_INTEGRATION.md)
- [Systems-language matrix](reaper/systems_languages.json)
- [MOST Russian keyword aliases](docs/MOST_LANGUAGE_SPEC.md)
- [66 rules for the Russian REAPER surface](docs/MOST_RUSSIAN_66_RULES.md)
- [C migration plan](docs/C_MIGRATION.md)
- [Examples](examples/) · [Tests](tests/) · [20-triad algebraic operator matrix](docs/ALGEBRAIC_OPERATOR_MATRIX.md) · [20-triad algebraic operator matrix](docs/ALGEBRAIC_OPERATOR_MATRIX.md)

## CI and license

GitHub Actions tests Python 3.10, 3.11 and 3.12, runs the unit suite (including the Reaper-written bootstrap lexer and partial Pratt parser), checks an example and executes the flow example. The native C core has its own CMake/CTest coverage.

[Apache License 2.0](LICENSE).

> 千里之行，始于足下。 — A journey of a thousand miles begins with a single step.


## Execution audit trail

The optional audit mode writes a local hash-chained journal of source fingerprints and run lifecycle events without copying program output. Enable it with --audit-log PATH and verify it with --verify-audit-log PATH. The chain detects record edits but is not a digital signature or remote attestation; see docs/EXECUTION_AUDIT.md.


## Project ecosystem

This repository is part of a federation of three independent projects. Reaper owns the language, runtime and orchestration; OPlague owns read-only Windows device inventory and driver-package inspection; Pytyliki owns the C11 processor, memory and numerical core. See the [3 × 3 federation matrix](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PROJECT_FEDERATION_MATRIX.md) for the 3 × 3 cross-product, implemented interfaces, data directions and safety boundaries.

- [Reaper — language, runtime and orchestration](https://github.com/Ivan-VHS/Reaper/blob/main/README.md) · [integration contract](https://github.com/Ivan-VHS/Reaper/blob/main/docs/FEDERATED_INTEGRATION.md)
- [OPlague — read-only Windows device inventory and driver-package inspection](https://github.com/Ivan-VHS/OPlague/blob/main/README.md) · [integration contract](https://github.com/Ivan-VHS/OPlague/blob/main/docs/FEDERATED_INTEGRATION.md)
- [Pytyliki — C11 processor, memory and numerical core](https://github.com/Ivan-VHS/Pytyliki/blob/main/README.md) · [integration contract](https://github.com/Ivan-VHS/Pytyliki/blob/main/docs/FEDERATED_INTEGRATION.md)
