# QWEN FORGE

QWEN FORGE is a standalone local-first repository engineering tool for Qwen, Gemini and GitHub Copilot.

> Integration-boundary review: 2026-12-02 · This directory documents the planned integration only; the runnable source package is not present here. Do not infer shipped functionality or add the tool as a Reaper runtime/build dependency.

**Source status:** the runnable 0.1.0 source package is currently distributed as a separate archive and is not yet tracked in this directory. This README records the intended Reaper integration boundary; it is not a placeholder Python implementation.

The tool must remain independent from the Reaper language, semantic core, compiler, VM, runtime, LSP and DAP. Do not add it as a runtime or build dependency.

See [the integration contract](../../docs/QWEN_FORGE_INTEGRATION_V1.md) and [the repository profile](../../qwen-forge.project.json).

When importing the source tree, use a separate focused PR containing the complete package, tests, dependency lock/constraints, licensing notices, and verified provider/API contracts.
