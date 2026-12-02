![Ivan-VHS / Reaper](assets/ivan-vhs-brand.svg)

<p align="center">
  <img alt="Reaper 0.1.0" src="https://img.shields.io/badge/Reaper-0.1.0-1D4ED8?style=flat-square">
  <img alt="Python 3.10+" src="https://img.shields.io/badge/runtime-Python%203.10%2B-DC2626?style=flat-square">
  <img alt="No third-party runtime dependencies" src="https://img.shields.io/badge/runtime%20dependencies-none-1E40AF?style=flat-square">
  <img alt="Apache 2.0" src="https://img.shields.io/badge/license-Apache--2.0-111827?style=flat-square">
  <a href="https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml/badge.svg"></a>
</p>

<p align="center"><img src="assets/brand/hero.svg" alt="Reaper programming language" width="100%"></p>
<p align="center"><strong>WRITE CLEARLY · COMPOSE FLOWS · KEEP EFFECTS EXPLICIT</strong><br><img src="https://img.shields.io/badge/version-0.1.0-7C3AED?style=for-the-badge" alt="Version"> <img src="https://img.shields.io/badge/Python-3.10%2B-2563EB?style=for-the-badge" alt="Python"> <img src="https://img.shields.io/badge/runtime-zero%20third--party%20deps-0F766E?style=for-the-badge" alt="Runtime"> <img src="https://img.shields.io/badge/license-Apache--2.0-111827?style=for-the-badge" alt="License"></p>

Reaper 0.1 turns the accompanying design manifesto into an executable first milestone: it includes a lexer, parser, tree-walking interpreter, command-line runner, examples, documentation, and tests. The repository also contains an opt-in experimental host API for nine Reapers-inspired runtime systems; those prototypes do not silently change '.rpr' program permissions or semantics.

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

Version **0.1.0** includes a Python 3.10+ tree-walking interpreter and an additive static compiler front end that emits source-mapped portable IR. The compiler and host-runtime foundations use only the Python standard library.

The `~>` operator passes the value on its left as the first argument to the operation on its right. Bindings are immutable by default; mutation is explicit.

<p align="center"><img src="assets/brand/flow.svg" alt="Reaper flow composition" width="100%"></p>

```reaper
craft double(value) {
    yield value * 2
}

make numbers := [1, 2, 3, 4]
make answer := numbers ~> map(double) ~> sum()
emit "answer = " ++ text(answer)
```

Requirements: Python 3.10+. The interpreter uses only the Python standard library.

## What is in 0.1

| Language feature | Current implementation |
|---|---|
| **Readable source** | Unicode identifiers, comments and escaped text literals |
| **Functions** | `craft`, lexical closures, recursion and `yield` |
| **Explicit state** | Immutable `make`; mutable `vary` with explicit `change` |
| **Control flow** | `when / otherwise`, `each` and `loop while` |
| **Data flow** | `~>` composition with `map`, `keep`, `fold` and related built-ins |
| **Diagnostics** | Source-aware lexer, parser and runtime errors |
| **Execution limits** | Step budget, call-depth, collection-item and text-length limits |
| **Static compiler** | Conservative type diagnostics, source-mapped IR, deterministic digests and constant folding |
| **Host runtime** | Bounded regions, actors/channels, revocable capabilities, snapshots, profiling and limited C ABI interop |
| **Developer workflow** | CLI, check-only mode, `reaperc`, examples and standard-library tests |

## Try the checked-in examples

<p align="center"><img src="assets/reaper-terminal-preview.svg" alt="Illustrative terminal preview showing the checked-in Reaper hello example and parser check" width="100%"></p>

<sub>Illustrative terminal preview. The displayed lines are the expected output of the checked-in example and CLI check mode; this image is not a capture from a live terminal session.</sub>

### Requirements

- Python 3.10 or newer
- No third-party runtime dependencies

### Run from the repository

```bash
git clone https://github.com/Ivan-VHS/Reaper.git
cd Reaper
python -m reaper examples/hello.rpr
python -m reaper examples/flow.rpr
python -m reaper --check examples/flow.rpr
reaperc examples/flow.rpr --optimize
python -m examples.reaper_architecture
```

Install the command locally:

```bash
python -m pip install -e .
reaper examples/hello.rpr
```

<p align="center"><img src="assets/brand/terminal-preview.svg" alt="Illustrative Reaper terminal preview" width="100%"></p>
<sub>Illustrative rendering based on checked-in examples, not a captured application screenshot.</sub>

## What version 0.1 includes

- Position-aware lexer with Unicode identifiers, comments and escaped text literals.
- Recursive-descent statement parser and Pratt expression parser.
- Immutable `make` bindings; explicit `vary` and `change` mutation.
- Functions, lexical closures, recursion and `yield`.
- Lists, indexing, arithmetic, comparisons, booleans and strict text concatenation.
- `when / otherwise`, `each` and `loop while`.
- Flow composition with `~>`, plus `map`, `keep`, `fold`, `sum` and related built-ins.
- Explicit console effects through `emit`, `say` and `ask`.
- Source-aware diagnostics and bounded execution.
- Standard-library tests and GitHub Actions CI for Python 3.10–3.12.

## Experimental Reapers architecture

<p align="center"><img src="assets/reaper-nine-systems.svg" alt="Reaper — nine runtime systems and trust boundaries" width="100%"></p>

Reaper adds an experimental, opt-in host architecture across nine areas: local routing, epoch-managed memory, scoped capabilities, profiling, semantic IR, C ABI interop, state snapshots, cooperative actors and health supervision. These are bounded APIs, not claims of network zero-copy, hard-real-time GC, native JIT or live-process hibernation.

Source text is tokenized, parsed into an AST and evaluated by a bounded tree-walking interpreter. Console interaction is explicit through language operations such as `emit`, `say` and `ask`. Ordinary expressions do not silently gain filesystem, network, clock, process, shell or hardware access.

The prototypes provide local routing, explicit epoch lifetimes, scoped capabilities, measured hot-call dispatch, canonical IR, guarded callable adapters, authenticated JSON snapshots, bounded actors, and bounded recovery hooks. They do **not** claim network zero-copy, hard real-time reclamation, native JIT compilation, automatic safe C/C++ translation, microsecond wake-up, distributed consensus, or cloud orchestration. See [docs/REAPERS_ARCHITECTURE.md](docs/REAPERS_ARCHITECTURE.md) for API contracts, limits and acceptance gates.

## Documentation

- LANGUAGE.md — language design, syntax and runtime limits.
- docs/ARCHITECTURE.md — implementation layers and product boundaries.
- docs/REAPERS_ARCHITECTURE.md — nine runtime systems, APIs, limitations and tests.
- docs/ARCHITECTURE_66.md — 66 enforceable autonomy, modularity and safety requirements.
- docs/AETHER_ANAS_ROADMAP.md — staged AETHER-ANAS integration plan with explicit implementation status and acceptance gates.
- docs/CONSTITUTION_666_PROFILE.md — project-specific application of all six sections and 666 constitutional rules.
- docs/ANATIDAE_CONSTITUTION.md — project architecture principles and engineering laws (Russian).
- docs/CHINESE_PROVERBS_100_ENGINEERING_CROSSWALK.md — source-derived engineering ledger with defensive security interpretation and evidence gates.
- examples/ — runnable Reaper programs and host-API architecture example.
- tests/ — conformance, boundary and runtime tests.

Run the standard-library test suite with 'python -m unittest discover -s tests -v'.

- [Engineering standard](docs/ENGINEERING_STANDARD.md) — composition, testing, automation and UI contracts.
- [Language reference](LANGUAGE.md) — syntax, expressions, built-ins and runtime limits.
- [Architecture](docs/ARCHITECTURE.md) — implementation layers and product boundaries.
- [Reaper Cyclic Runtime Architecture](docs/REAPERS_ARCHITECTURE.md) — executable runtime primitives, subsystem contracts and staged roadmap.
- [Architecture requirements](docs/ARCHITECTURE_66.md) — enforceable modularity and safety requirements.
- [AETHER-ANAS roadmap](docs/AETHER_ANAS_ROADMAP.md) — staged integration plan and acceptance gates.
- [20-system engineering programme](docs/20_SYSTEM_ENHANCEMENTS.md) — engineering contracts and acceptance focus.
- [Constitution profile](docs/CONSTITUTION_666_PROFILE.md) — project-specific rules and conformance states.
- [HMGA v3.0 bounded operator matrix](docs/HMGA_V3.md) — finite 20×20 operator catalogue and governed evolution contract.
- [Runnable examples](examples/) and [tests](tests/).

The 20 engineering tracks are **contracts and planned work**, not twenty completed runtime subsystems. The static checker and portable IR frontend are implemented; native compilation/JIT, language-level effect types, GPU execution, distributed scheduling, package management, formal verification and self-hosting remain future milestones. The nine host systems and their boundaries are documented in `docs/REAPER_SYSTEMS.md`.

## CI and current boundary

GitHub Actions tests Python **3.10, 3.11 and 3.12**. The workflow compiles the package and tests, runs the unit suite, checks an example without executing it, and runs the flow example.

Reaper 0.1 is an interpreter — **not** a native-code compiler, operating system, package registry, plugin host or autonomous agent. Resource quotas are not an isolation boundary.

## License

Apache License 2.0 — see [LICENSE](LICENSE).
