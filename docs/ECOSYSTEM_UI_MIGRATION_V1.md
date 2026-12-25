# Ecosystem UI migration v1

**Canonical language:** Reaper (.rpr)  
**Surface contract:** ivhs-ui-ir-v1  
**Native host/renderer owner:** Pytyliki  
**Inventory:** .vhs/ecosystem-ui-migration.v1.json

## What this increment implements

- A Reaper-authored, renderer-neutral surface descriptor with bounded node, state, event and capability collections.
- Stable numeric node IDs, explicit parent links, supported component names, unique keyboard focus order and accessible names.
- Typed state declarations with explicit lifetime; no implicit persistence.
- Event transition declarations with current-state checks, capability preflight and explicit-confirmation requirements.
- Two executable Reaper descriptors: Duck / Mora Desktop and Kaskad Matrix Studio.
- Positive, negative and boundary conformance fixtures executed through the Reaper reference interpreter.
- A nine-repository migration inventory that separates verified source paths from roots that still need a complete file scan.

The descriptors are application semantics, not a renderer. A returned OK means that Reaper accepted the surface contract; it does not mean that a native window was drawn or that an event was dispatched.

## Ownership

Reaper owns the authored view model: component identity, hierarchy, state, event transitions, navigation, accessibility intent, responsive policy, design tokens and workflow rules.

Pytyliki owns bounded host mechanisms: native windows, drawing, layout measurement, physical input, focus delivery, DPI behavior, platform accessibility integration and capability-checked host dispatch.

Each product repository retains its domain implementation. The migration does not move the Duck kernel, Kaskad mathematics, OPlague device policy, VentuSample DSP, Potreby combat simulation or SAM orchestration into a UI library.

## Current implementation boundary

The Reaper module stdlib/ecosystem_ui_contract.rpr is executable and validates the first surface/transition model. The existing RGUI C17 catalogue and deterministic layout core remain the native design-tree foundation.

Still not implemented in this increment:

- full Reaper compiler integration that parses UI declarations into the canonical typed compiler IR;
- deterministic UI-IR serialization and source maps;
- a live Pytyliki native renderer and cross-platform input/accessibility adapter;
- production data binding, event dispatch, theme rendering and code generation;
- porting every listed browser screen and its complete interaction set.

The Pytyliki desktop Workbench is currently a Tk/ttk host; it must not be represented as the planned native renderer. The renderer status in the machine-readable inventory intentionally remains not_implemented.

## Migration rules

1. Treat each application surface as an independent migration unit.
2. Inventory exact source files, routes, state, events, keyboard behavior, accessible names, focus order, storage, error states and declared capabilities.
3. Re-express view semantics in Reaper source and verify the typed surface contract.
4. Lower to a deterministic, versioned host plan and implement the required Pytyliki host capabilities.
5. Run old/new differential tests on the target platforms.
6. Switch behind a reversible application selector and verify rollback.
7. Retire legacy sources only when all eleven items in the retirement policy are recorded for that exact surface and build.

HTML/CSS/JavaScript may remain as generated compatibility output only when the output can be reproduced from Reaper sources and the versioned host contract. Hand-authored foreign frontend logic is not a target architecture.

## Verification

Run the focused Reaper reference-runtime tests:

    python -m unittest tests.test_ecosystem_ui_contract tests.test_ecosystem_ui_tokens
    python -m reaper --check stdlib/ecosystem_ui_contract.rpr
    python -m reaper --check stdlib/ecosystem_ui_tokens.rpr

The test suite covers both application descriptors, event-state conflicts, missing capability grants, missing confirmation, duplicate node/state IDs, orphan parents, duplicate focus order, unsupported components and typed-state mismatches.

A successful contract test is not renderer-parity evidence. Existing HTML/CSS/JavaScript sources remain in compatibility status until the native path is built and verified.
