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

## Documentation

- [Language guide](LANGUAGE.md)
- [Getting started](GETTING_STARTED.md)
- [Project contract](docs/UNIFIED_PROJECT_CONTRACT.md)
- [Examples](examples/README.md)

## Contributing and license

See [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) and [LICENSE](LICENSE).

## Visual help and quick reference

Open the [Visual Help Atlas](VISUAL_HELP_ATLAS.md) for a compact project overview, the relevant visual reference or screenshot, a workflow diagram, first steps, and troubleshooting links.


## Search visibility and project growth

Use the [Reaper growth and search-visibility playbook](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md), [offline HTML visibility audit](growth/search_visibility_audit.py) and [Google Sheets measurement workbook](growth/google_sheets_dashboard.gs). The playbook distinguishes implemented runtime capabilities from evolving native work.
