# Reaper — Complete Product System

## Product identity and main application

**Reaper** is the programming language, compiler toolchain and developer environment. **Reaper Studio** is its main user-facing application for editing, diagnostics, checking, building, running, debugging and project navigation. CLI, Studio, LSP and DAP clients must share the same compiler services.

## Complete toolchain and application stack

```text
Reaper Studio — workspace, editor, diagnostics, debugger, inspectors
  ├─ Project and package browser
  ├─ Formatter, linter and refactoring tools
  ├─ Build / run / test controls
  └─ Language and debug views
Application services — workspace, task runner, project model, diagnostics
Language frameworks — LSP, DAP, formatter, test and package APIs
Compiler — Flow Frontend → Meaning → FlowIR → Verifier → Lowering
Runtime and standard library — collections, strings, iterators, I/O and effects
Target packs — ABI, object format, linker, runtime and platform adapters
Host integration — terminal, filesystem, process and editor bridges
```

## Ownership

The frontend owns lexing, parsing and recovery. Meaning owns symbols, types, effects and stable diagnostics. FlowIR owns typed intermediate representation. Verifier owns structural and capability invariants. Target packs own lowering and platform contracts. Studio is a client of these APIs, not a second compiler.

## Visual system

Use the shared Ivan-VHS black / white / yellow design tokens. Studio owns project navigation, editor tabs, command palette, diagnostics, build output, debugger panes and settings. Preserve code contrast, clear diagnostic severity, keyboard-first work, resizable panes, high-DPI scaling and accessible focus.

## Boundaries and completion

DAK owns OS/kernel policy; Pytyliki owns hardware characterization; VentuSample owns audio/DSP; OPlague owns supported driver lifecycle. Integrate through versioned contracts. A feature is complete only with API/grammar, implementation, positive and negative tests, diagnostics, docs, target compatibility and reproducible build evidence. The exact language spelling is **Reaper**.

## Application access and writable development

Reaper Studio and every first-party Reaper application are **read/write applications**. Users MUST be able to create, edit and save projects, source files, workspace settings, run configurations, build/test profiles, debugger state, notes and generated artifacts within a selected workspace. Compiler diagnostics and static inspection remain read-only operations over their inputs; Studio's editing, refactoring, save and build-output workflows make the product writable. Host process execution and filesystem access remain scoped and explicit, not globally disabled.

Normative access rule: [Universal Application Access Policy v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/APPLICATION_ACCESS_POLICY_V1.md) applies to this product and every application across the Ivan-VHS ecosystem. Every application must have meaningful writable application-owned state; `read-only` is operation-level only.