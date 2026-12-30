# One Program Contract — Reaper

**Target product:** Reaper Studio  
**Canonical entry point:** `reaper-studio`  
**Application boundary:** one language workbench and developer toolchain.

## Composition

Reaper Studio is the single host application. Its pages and services own:

- language editing, syntax, parsing and semantic analysis;
- the canonical typed FlowIR, effect gate and verifier;
- target packs, ABI/object generation and build receipts;
- diagnostics, code actions, formatting and project navigation;
- LSP, DAP, CLI and build-system integration;
- embedded workbenches such as RPR Files, Polyglot, Native Workbench, ImageForge and portfolio tools where they belong to Reaper.

## Single-program rules

- One grammar and one semantic implementation per language construct.
- One compiler facade and one canonical FlowIR/verifier boundary.
- Studio, CLI, LSP, DAP and build adapters call the same compiler services.
- Workbenches are pages or commands inside Reaper Studio, not separately maintained product shells.
- The exact language name is **Reaper**.
- Tests, examples, standard-library sources, target packs and packaging remain internal product components.

## Migration gate

Inventory every script and GUI entry point. Keep `reaper-studio` as the primary interactive launch and route shared operations through the compiler/application facade. Retire competing implementations only after conformance, LSP/DAP and package tests pass.

**Completion means:** one Reaper application, one compiler/semantic pipeline and thin interface adapters—not one giant file or one restricted workflow.
