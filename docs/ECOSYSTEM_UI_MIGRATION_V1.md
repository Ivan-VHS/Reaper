# Ecosystem UI migration v1

**Canonical application language:** Reaper (.rpr)  
**Browser/PWA frontend:** existing Reaper Web Frontend v1  
**Native surface contract:** ivhs-ui-ir-v1  
**Native host / future renderer owner:** Pytyliki  
**Machine-readable inventory:** .vhs/ecosystem-ui-migration.v1.json

## Architecture: one source language, two host paths

The ecosystem uses Reaper as the authored source of application-facing UI semantics. A browser page may still need HTML, CSS and JavaScript at runtime, and a native desktop application still needs platform drawing and input. Those files and services are generated or provided by the corresponding host; application authors do not maintain a second frontend implementation in HTML/CSS/JavaScript.

### Browser and PWA applications

Use the already-existing Reaper Web Frontend v1 as the canonical browser path:

    product .rpr application
            |
            v
    dom/web/frontend.rpr
            |
            v
    validated Reaper application descriptor
            |
            v
    reaper.web.render-plan.v1
            |
            +---- tools/compile_web_app.py
            |
            +---- tools/generate_web_host.py
                         |
                         v
             generated HTML entry + DOM host
             generated semantic CSS + bootstrap
             generated package manifest

The semantic source API covers component trees, properties, semantic styles, named Reaper event symbols, signals, bindings and routes. The render-plan exporter runs the bounded reference runtime; it is not native compiler/AOT lowering. The generated browser host safely renders text and declared properties, handles supported semantic layout, signals and routes, and sends named events through an explicit host adapter. It does not yet resolve every event symbol to a compiled Reaper function and execute all product behavior inside the browser. The existing Reaper Web Frontend v1 documentation remains normative for that path.

The generated HTML/CSS/JavaScript are build outputs of the Reaper toolchain. They are not hand-maintained application source and must be reproducible from the .rpr application and pinned host version. The migration does not claim that the browser DOM itself can be removed; it removes the need for separate hand-authored frontend logic.

### Native desktop and system surfaces

Use the existing RGUI C17 catalogue, deterministic tree validator and layout core, together with Reaper-authored policies and descriptors in stdlib/ecosystem_ui_contract.rpr. This contract adds:

- stable component IDs, parent references and bounded node counts;
- accessible names and unique keyboard focus order;
- typed state declarations with explicit lifetimes;
- explicit event transitions, stale-state checks, capability preflight and confirmation requirements;
- bounded, renderer-neutral surface descriptors.

This is a contract and policy layer, not a graphical renderer. The production Pytyliki native drawing, focus/input, DPI and platform accessibility backend is not implemented in this increment. Pytyliki's current Tk/ttk Workbench must not be called the future native RGUI renderer.

The browser path and native path share Reaper as their source language and share the semantic design-token source; they do not pretend to share a completed renderer or event ABI.

## Reaper-owned design tokens

stdlib/ecosystem_ui_tokens.rpr is the normative shared visual token source. It contains a 66-swatch catalogue, dark/light semantic color roles, typography fallback roles, spacing/radius/focus/target-size metrics, motion budgets and reduced-motion policy. It explicitly disables neon palette/glow effects and does not download or embed fonts.

tools/ui_tokens_export.rpr is an executable Reaper entry point for inspecting/exporting the typed token catalogue. This increment does not yet feed the palette values into the browser CSS bundle or a native Pytyliki backend; the token-to-renderer adapter is a remaining implementation item. Existing browser renderer styles remain part of the Reaper host, not product-specific UI source. A native Pytyliki backend also needs its own resolver before these semantic values drive native controls.

## Product application seeds

A shared builder at stdlib/ivhs_control_center.rpr defines a reusable Reaper control-center surface. Nine product-specific .rpr sources configure it:

- applications/duck/control_center.rpr
- applications/kaskad/control_center.rpr
- applications/pytyliki/control_center.rpr
- applications/oplague/control_center.rpr
- applications/ventusample/control_center.rpr
- applications/potreby/control_center.rpr
- applications/sam/control_center.rpr
- applications/kungen/control_center.rpr
- applications/reaper/control_center.rpr

Two additional, more detailed product pilots are present: applications/duck/mora/desktop.rpr and applications/kaskad/matrix_studio.rpr. The existing examples/web_browser_conformance.rpr imports all eleven product sources and both Reaper conformance fixtures, so the current web package test compiles them through the normal Reaper reference-runtime path.

These are real, source-controlled Reaper render-plan descriptors, not yet complete product integrations. Their buttons declare named host actions; they do not claim to execute those actions. Duck, Kaskad, Pytyliki, OPlague, VentuSample, Potreby, SAM and Kungen adapters must call the actual product APIs with the correct authorization and error semantics. The Kaskad starter matrix remains explicitly illustrative and does not run the solver. None of the product release builds has yet been switched to these sources.

## Repository audit

The recursive main branch tree was audited on 2026-12-25 for .html, .htm, .css, .js, .mjs and .webmanifest paths. Counts below are repository-wide extension counts, not a claim that each file is a live product screen. They include test utilities, scripts, examples, archived/recovered files, static assets and tooling.

| Repository | HTML/HTM | CSS | JS | MJS | Web manifests | Total |
|---|---:|---:|---:|---:|---:|---:|
| Reaper | 9 | 24 | 9 | 25 | 1 | 68 |
| DAK | 34 | 50 | 46 | 103 | 4 | 237 |
| Kaskad | 3 | 16 | 1 | 24 | 0 | 44 |
| Pytyliki | 4 | 14 | 1 | 13 | 0 | 32 |
| OPlague | 5 | 13 | 2 | 10 | 0 | 30 |
| VentuSample | 4 | 13 | 1 | 10 | 0 | 28 |
| Potreby | 3 | 2 | 7 | 3 | 0 | 15 |
| SAM | 4 | 14 | 2 | 10 | 0 | 30 |
| Kungen | 3 | 14 | 1 | 2 | 0 | 20 |
| **Total** | **69** | **160** | **70** | **200** | **5** | **504** |

A full per-repository path inventory and candidate application entrypoints are recorded in .vhs/ecosystem-ui-migration.v1.json. The extension count is used to scope the audit only; it must never be interpreted as a migration checklist of 504 active UI files.

## Ownership and product boundaries

Reaper owns application-facing view semantics: component trees, typed state, event symbols/transitions, navigation, accessibility intent, theme tokens and workflow policy.

Pytyliki owns future bounded native host mechanisms: windows, drawing, layout measurement, physical input, focus, DPI behavior and platform accessibility integration. Native host operations must re-check capabilities at dispatch time; a Reaper descriptor cannot grant itself operating-system privileges.

Every product repository retains its own domain implementation, data formats, native source, ABI, license and security boundary. In particular:

- Duck keeps its kernel, OS services and compositor implementation.
- Kaskad keeps matrix mathematics, research models and solver behavior.
- OPlague keeps device/driver and hardware-inspection policy.
- VentuSample keeps audio generation and DSP.
- Potreby keeps the native C++20 game simulation and renderer.
- SAM keeps orchestration, repository policy and merge-engine behavior.
- Kungen remains an editorial/methodology corpus unless an audited live UI surface is present.

A Reaper UI event name is not a substitute for a domain API implementation.

## Migration and deletion policy

Treat every product surface as an independent migration unit. For each surface, inventory its routes, states, events, keyboard behavior, accessible names, focus order, storage, error/loading/empty states, responsive behavior and capability use. Then:

1. Express its complete view semantics in Reaper .rpr.
2. Validate the source with the existing Reaper Web Frontend or native RGUI contract, as appropriate.
3. Lower to a deterministic, versioned host plan and source map.
4. Implement every declared host action through the product's real API with capability checks.
5. Run old/new differential tests, visual tests, accessibility tests and target builds.
6. Switch behind a reversible feature flag and exercise rollback.
7. Remove old hand-maintained HTML/CSS/JS only after parity and rollback evidence is recorded for that exact surface and target build.

Legacy retirement remains disabled. Existing sources remain in compatibility status until all required evidence is present. Unknown/unscanned surfaces must not be deleted. Generated web assets remain valid outputs when they are reproducible from Reaper source and the pinned renderer.

## Current implementation gaps

Not yet implemented by this increment:

- every DAK, Kaskad, Pytyliki, OPlague, VentuSample, Potreby, SAM and Kungen product screen converted to Reaper;
- a complete audit and screen/state/action inventory for every candidate entrypoint;
- Reaper compiler typed UI IR/source-map lowering and native AOT/WASM generation for browser apps;
- in-browser resolution/execution of Reaper event handlers through a versioned typed event ABI;
- production native Pytyliki RGUI renderer and cross-platform focus/input/accessibility adapter;
- wiring all nine Reaper product application sources into their product release builds;
- production host adapters for every Duck/Kaskad and remaining product action;
- demonstrated visual, interactive and accessibility parity on target devices.

## Verification

The existing Reaper Web Conformance workflow runs the established package tests, which compile examples/web_browser_conformance.rpr. That example imports the nine control centers, two detailed app pilots, and the native surface/token conformance fixtures. The focused command already used by the workflow is:

    python3 -m unittest tests.test_web_frontend tests.test_web_package -v

Reaper source checks can also be run directly:

    python -m reaper --check stdlib/ecosystem_ui_contract.rpr
    python -m reaper --check stdlib/ecosystem_ui_tokens.rpr

The dedicated Reaper Web Conformance workflow also builds the browser package/WASI slice and runs the Chromium, Firefox and WebKit matrix. A queued run is not a passing run; check the exact PR head and workflow job conclusions before promoting the implementation status.

A passing descriptor or render-plan test proves only that the source validates and serializes. It does not prove that a native window rendered, that a domain action executed, or that the old product frontend can be safely removed.
