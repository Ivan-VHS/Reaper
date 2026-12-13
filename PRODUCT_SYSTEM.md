# Reaper — Complete Product System

## Product boundary

**Reaper** is the programming language, compiler toolchain and developer environment. Its primary application is **Reaper Studio**. The Studio is the user-facing control center for editing, diagnostics, checking, running, debugging, package inspection and project navigation; the compiler remains the authoritative execution service.

## Canonical application stack

```text
Reaper Studio — project home, editor, diagnostics, debugger and inspectors
  ├─ Project / package browser
  ├─ Formatter, linter and refactor tools
  ├─ Build, run and test controls
  └─ Language server and debug views
Application services — workspace, task runner, project model, diagnostics
Language frameworks — LSP/DAP, formatter, test harness, package APIs
Compiler pipeline — Flow Frontend → Meaning → FlowIR → Verifier → Lowering
Runtime and standard library — collections, strings, iterators, IO and effects
Target packs — ABI, object format, linker, runtime and platform adapters
Host / OS integrations — terminals, filesystem, processes and editor bridges
```

Keep language semantics independent from the Studio UI. CLI, editor, LSP and build tools must call the same compiler services and produce the same diagnostics for identical inputs.

## Main application and helper tools

- **Reaper Studio** is the main desktop application and single workspace entry point.
- **Reaper CLI** provides deterministic check, format, build, run, test and inspect commands.
- **Language Server** owns completion, navigation, semantic diagnostics and code actions.
- **Debugger adapter** owns DAP transport, breakpoints, stack views and variable inspection.
- **Project and package tools** inspect manifests, dependency graphs, lock state and target compatibility.
- **Developer utilities** include formatter, linter, IR dump, AST dump, benchmark runner and conformance inspector. They remain thin clients over canonical compiler APIs.

## Visual and interaction system

Use the existing `design-system/` and `studio/` assets with the Ivan-VHS black / white / yellow palette. The Studio shell owns project navigation, editor tabs, command palette, diagnostics panel, build output, debugger layout and settings. Editor syntax colors are semantic language tokens, not arbitrary brand decoration. Preserve readable code contrast and clear diagnostic severity independent of yellow accent styling.

The interface must support keyboard-first work, resizable panes, high-DPI scaling, accessible names, stable focus, localization and explicit long-running task state. Keep expensive analysis off the UI thread.

## Frameworks and subsystem ownership

- **Flow Frontend:** lexing, parsing, source spans and syntax recovery.
- **Meaning:** symbol resolution, type/effect checking and stable diagnostics.
- **FlowIR:** typed intermediate representation with explicit control and data flow.
- **Verifier:** structural, capability, bounds and target invariant checks.
- **Lowering / Target Pack:** backend translation and versioned target contracts.
- **Runtime / standard library:** owned by Reaper, with narrow, documented host effects.
- **Studio framework:** editor model, workspace, plugins/extensions, task services and UI adapters.

Duck/DAK kernel policy, hardware probing and audio DSP remain outside Reaper. Integrate through stable target, hardware-profile or audio-automation contracts rather than duplicating those engines.

## Completion gates

A feature is complete only when it has grammar or API definitions, implementation, diagnostics, positive and negative tests, documentation, compatibility coverage and reproducible build evidence. Studio features must additionally pass interaction and accessibility tests. Keep the source language spelling **Reaper** exact throughout filenames, UI and docs.
