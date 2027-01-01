# Reaper — Getting Started

A practical first guide to Reaper source, the native toolchain and the migration-stage command interface.

## 1. What Reaper is

Reaper is a flow-first programming language and compiler toolchain. Source files normally use `.rpr`; the Ukrainian KA source profile uses `.ka`. The `::` operator composes transformations in order. Contracts and effect boundaries are explicit parts of the language model.

The Reaper Semantic Core and conformance corpus define language behavior. Reaper is the canonical language and toolchain; the native C17 backend currently executes a verified, bounded subset. The broad compatibility host is transitional and must not be treated as the target production runtime.

## 2. Requirements

- Git.
- CMake 3.16+.
- A C17-capable compiler for the native Reaper toolchain.

## 3. Install from the checkout

The intended user-facing command is `reaper`. Check an installed Reaper toolchain with:

```sh
reaper --version
reaper --help
```

The complete native self-hosted installer is still under qualification. Do not package the migration-stage compatibility host as a production runtime.

## 4. Check and run a program

Check source without executing it:

```sh
reaper --check examples/flow.rpr
```

Run it through the Reaper command interface:

```sh
reaper examples/flow.rpr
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

Use `reaper --help` for the complete option list. Prefer `--check` before running unfamiliar code.

## 5. Open Reaper Studio

Launch the desktop IDE from the checkout:

```sh
reaper-studio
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
