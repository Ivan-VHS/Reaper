# Reaper — Visual Help Atlas

> A concise guide to the Reaper programming language, its runtime, and the tools around `.rpr` source files.

## At a glance

Reaper is a flow-first programming language. The Python reference runtime is the primary executable implementation; the native C17 components are evolving and do not imply full native compiler parity or self-hosting.

## Visual reference

![Reaper Studio screenshot](assets/screenshots/reaper-studio.png)

This is the committed Studio screenshot. Supporting visual references: [terminal preview](assets/reaper-terminal-preview.svg), [toolchain preview](assets/reaper-toolchain-preview.svg), and [architecture map](assets/reaper-architecture.svg).

## Source-to-execution path

```mermaid
flowchart LR
  A[.rpr source] --> B[Lexer and parser]
  B --> C[Checks and diagnostics]
  C --> D[Canonical IR]
  D --> E[Python bytecode VM]
  E --> F[Program result]
  G[CLI and editor tools] --> C
```

## Quick help

```bash
python -m reaper --version
python -m reaper --repl
python -m reaper --check path/to/program.rpr
python -m reaper path/to/program.rpr
```

Use [Getting started](GETTING_STARTED.md) for first use, [Language reference](LANGUAGE.md) for syntax and semantics, [Architecture](ARCHITECTURE.md) for implementation boundaries, and [FAQ](FAQ.md) / [Support](SUPPORT.md) for troubleshooting.

## Useful links

[README](README.md) · [Getting started](GETTING_STARTED.md) · [Language reference](LANGUAGE.md) · [Architecture](ARCHITECTURE.md) · [FAQ](FAQ.md) · [Support](SUPPORT.md)