![Ivan-VHS / Reaper](assets/ivan-vhs-brand.svg)

# Reaper
### A small, flow-first programming language

<p align="center"><img src="assets/brand/hero.svg" alt="Reaper programming language" width="100%"></p>
<p align="center"><strong>WRITE CLEARLY · COMPOSE FLOWS · KEEP EFFECTS EXPLICIT</strong><br><img src="https://img.shields.io/badge/version-0.1.0-7C3AED?style=for-the-badge" alt="Version"> <img src="https://img.shields.io/badge/Python-3.10%2B-2563EB?style=for-the-badge" alt="Python"> <img src="https://img.shields.io/badge/runtime-zero%20third--party%20deps-0F766E?style=for-the-badge" alt="Runtime"> <img src="https://img.shields.io/badge/license-Apache--2.0-111827?style=for-the-badge" alt="License"></p>

Reaper 0.1 turns the accompanying design manifesto into an executable first milestone: it includes a lexer, parser, tree-walking interpreter, command-line runner, examples, documentation, and tests. The repository also contains an opt-in experimental host API for nine Reapers-inspired runtime systems; those prototypes do not silently change '.rpr' program permissions or semantics.

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## Make data flow visible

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

Requirements: Python 3.10+. The interpreter uses only the Python standard library.

```bash
git clone https://github.com/Ivan-VHS/Reaper.git
cd Reaper
python -m reaper examples/hello.rpr
python -m reaper examples/flow.rpr
python -m reaper --check examples/flow.rpr
python -m reaper --items 50000 --text-length 500000 examples/flow.rpr
python -m reaper --architecture
python examples/reaper_architecture.py
~~~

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

'reaper.reaper_systems' provides opt-in, test-covered host APIs for the nine systems: Citadel Relays, Epochal Harvesting, Indoctrination Effects, Harbinger Tiering, Synthesis IR, Dragon's Teeth FFI, Dark Space snapshots, Sovereign Units, and the Vanguard Sentinel.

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

## Resource limits

Reaper starts with a small, executable core. Static type checking, language-level algebraic effect handlers, parser-to-IR lowering, bytecode/native backends, ABI-aware FFI generation, structured concurrency and distributed execution remain future milestones. GPU and distributed execution will only be claimed after actual backends and conformance tests exist. See the [AETHER-ANAS integration roadmap](docs/AETHER_ANAS_ROADMAP.md) and [Reapers architecture specification](docs/REAPERS_ARCHITECTURE.md) for staged acceptance gates.

## License

Apache License 2.0 — see [LICENSE](LICENSE).
