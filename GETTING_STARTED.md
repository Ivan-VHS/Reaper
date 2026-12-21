# Reaper — Getting Started

A practical first guide to the Reaper language, reference runtime, and development tools.

## 1. What Reaper is

Reaper is a flow-first programming language and compiler toolchain. Source files normally use `.rpr`; the Ukrainian KA source profile uses `.ka`. The `::` operator composes transformations in order. Contracts and effect boundaries are explicit parts of the language model.

The Python reference runtime defines the supported execution semantics. The native C17 compiler is a limited, checked subset: a construct working in the reference runtime is not automatically supported by every backend.

## 2. Requirements

- Python 3.10 or newer.
- Git.
- CMake 3.16+ and a C17-capable compiler for native targets.

## 3. Install from the checkout

Run from the repository root:

```sh
python -m pip install -e .
```

Check that the CLI is available:

```sh
python -m reaper --help
```

## 4. Check and run a program

Check source without executing it:

```sh
python -m reaper --check examples/flow.rpr
```

Run it through the Python reference runtime:

```sh
python -m reaper examples/flow.rpr
```

A minimal flow-composition example:

```rpr
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4, 5]
make doubled := values :: map(double)
emit doubled
```

Use `python -m reaper --help` for the complete option list. Prefer `--check` before running unfamiliar code.

## 5. Open Reaper Studio

Launch the desktop IDE from the checkout:

```sh
python reaper_desktop.py
```

If the package entry point was installed, you can also try:

```sh
reaper-studio
```

The exact editor, LSP, DAP, and native-backend capabilities are tracked separately; an IDE feature does not imply backend parity.

## 6. Verify changes

Run the repository verification entry point:

```sh
make verify-all
```

The Makefile also exposes:

```sh
make build
make test
```

See [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md), [Compiler Pipeline](docs/COMPILER_PIPELINE_V1.md), [Studio guide](docs/REAPER_IDE.md), and [CONTRIBUTING.md](CONTRIBUTING.md).

## First contribution checklist

Preserve the parser, semantic, IR, runtime, and backend contracts. Add conformance coverage for language changes, document unsupported syntax explicitly, and report which backend was tested.
