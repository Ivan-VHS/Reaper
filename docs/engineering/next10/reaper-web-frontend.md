# NEXT-10 — Reaper Web Frontend

**Task:** reaper-web-frontend-foundation-v1  
**Repository:** Ivan-VHS/Reaper  
**Primary stream:** Language Engineering  
**Branch:** feat/reaper-native-web-plan-lowering-v1  
**Status:** expanded implementation on this branch: immutable Typed UI IR v1, one-command Reaper-to-WASM package build, bounded scalar `craft` handler AOT and WASM dispatch, plus expanded CSS-compatible style ABI. Full self-hosted frontend AOT, complete Reaper runtime/effects, CSS-spec parity and passing CI evidence remain open.

## Outcome

Let Reaper .rpr own the full application frontend: semantic components, styles, state, events, routing and application behavior. The user should not have to author or maintain an HTML/CSS/JavaScript application frontend. A generated minimal browser host bridge is acceptable and necessary for browser APIs; it is toolchain output, not a second application language.

## Ten-stage forecast

| # | Stage / outcome | Dependency and evidence gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect compiler, grammar, DOM and web-target contracts | Read AGENTS.md, frontend pipeline, grammar, DOM source, CMake and workstream map | Existing web notes may be stale; verify against source | High | Verified |
| 2 | Freeze the first source and safety contract | Keep existing .rpr syntax; reject raw CSS/JS; use semantic styles and stable handler symbols | Avoid introducing an unimplemented syntax dialect | High | Verified |
| 3 | Add Reaper-native descriptor model and example | dom/web/frontend.rpr; positive and negative cases in examples/web_frontend_smoke.rpr and Python harness | Reference runtime may expose unsupported edge syntax; fix to current grammar | Medium | Implemented; harness execution pending |
| 4 | Add native browser event boundary | C17 mailbox + header + regression fixture; strict compile and execution | Queue is intentionally single-owner; threaded delivery needs a separate synchronization contract | High | Verified locally; CMake CI pending |
| 5 | Register feature, task, docs and build targets | Feature registry, project contract, task manifest, CMake install/test and this contract | Keep status partial until renderer and WASM exist | High | Implemented; CI pending |
| 6 | Lower Reaper descriptors into typed UI IR | UI node IDs, types, properties, event signatures, signal references and source provenance verified before codegen | Existing general compiler pipeline is bounded; implement only a verified slice | Medium | Typed UI IR v1 implemented in reaper/web_typed_ui_ir.py; immutable records and verifier cover nodes, values, styles, events, signal bindings and routes. It is currently built from the bounded reference render plan, not directly from a native compiler frontend |
| 7 | Define typed browser host ABI and WASM import profile | Versioned browser functions, memory ownership, payload layout, capability IDs and error mapping | DOM is not directly callable from WASM; retain a narrow generated host adapter | Medium | App-specific C17 document and bounded scalar Reaper handler module are compiled into a hashed WASM artifact. Handler ABI v1 resolves stable Reaper function IDs and executes five-i64-argument `craft` functions; this is a restricted pure scalar profile, not the complete Reaper runtime |
| 8 | Generate the browser host bootstrap and semantic-style output | Deterministic build output; generated host handles DOM, events, styles and teardown | Do not require application-owned JavaScript or npm frameworks | Medium | Generated host dispatches events into compiled Reaper WASM functions, applies signals/routes and renders expanded typed style properties. The generated JavaScript host remains required for browser DOM and APIs; application-authored JavaScript is not needed for the implemented subset |
| 9 | Add browser end-to-end and accessibility conformance | Real browser execution, keyboard/focus/ARIA, resizing, routes, handler execution, event ordering and failures | Browser matrix may be unavailable in local CI; separate portable unit and browser suites | Medium | Playwright checks now assert Reaper WASM handler results and computed typography/flex/grid styles in Chromium, Firefox and WebKit; passing CI evidence is still pending |
| 10 | Prove frontend replacement and publish maturity evidence | Build useful apps from .rpr only; no authored app HTML/CSS/JS; semantic/runtime parity and clean build report | Keep generated browser host as a platform adapter; never claim full parity from a bounded profile | Medium | Partial: a real `.rpr` fixture produces Typed UI IR, C17 records, compiled scalar handlers and a WASM package in one command. Full Reaper frontend AOT, general runtime effects, full JS-host replacement and CSS-spec parity are still open |

## Known / inferred / unknown

### Known

- Reaper is the canonical owner of general application logic and language semantics.
- Current .rpr grammar already has functions, imports, lists, conditionals and loops; this increment does not add grammar keywords.
- The Reaper compiler can compile a bounded scalar `craft` subset to C17; the browser handler pipeline reuses that checked AOT subset. The general `.rpr` UI frontend still uses the reference interpreter to produce the descriptor plan.
- The new C17 event mailbox compiled locally with -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror and its regression executable passed.
- The C17 native action dispatch ABI validates sorted handler tables, event/payload shape, UTF-8/finite numeric payloads and host-issued capability grants before dispatch; its isolated test executable passed with strict diagnostics, AddressSanitizer and UndefinedBehaviorSanitizer.
- The C17 host-neutral render-plan API emits deterministic node/text/property/style/event/child operations from pre-order typed input records; its isolated regression executable passed with AddressSanitizer and UndefinedBehaviorSanitizer.
- Root CMake now declares the `reaper_web_frontend` target and a `native-web-render-plan` CTest entry; a clean repository-wide configure/build and CI result are still pending.
- The Reaper source module now exports `render_plan`; the package compiler runs the existing tree-walk reference runtime with bounded resources and serializes its JSON-compatible plan. The manifest marks this output as reference-runtime output, not native AOT.
- The generated browser host validates plans before mounting, uses textContent and DOM element/property APIs, rejects unsafe URLs, applies semantic style values, updates signals/routes and calls compiled Reaper WASM handlers through a versioned scalar ABI. The host is generated JavaScript because browsers expose DOM and ordinary web APIs through JavaScript bindings.
- A WASI build tool compiles the bounded C17 application-document validator plus a generated module containing Reaper scalar event handlers. The browser bootstrap verifies the module digest, validates the native UI document and dispatches DOM events to stable Reaper handler IDs. Handler input is limited to five scalar i64 arguments; string payloads are represented by a length and deterministic fingerprint, while raw text remains in the browser signal store.
- A Playwright runner and GitHub Actions workflow are configured for Chromium, Firefox and WebKit. The updated suite checks actual handler results and computed styles, but no passing run has yet been observed.
- CMake integration and the reference-runtime source harness have been added to the feature branch.

### Inferred

- A generated JavaScript host bridge is the practical browser boundary for WebAssembly, but application-authored logic and UI remain Reaper.
- Direct DOM updates plus a typed event queue can satisfy the no-framework requirement without introducing a competing UI runtime.

### Unknown

- Direct native frontend compilation from the Reaper parser/Typed IR to the WASM application document; the current UI descriptor pass still executes through the bounded tree-walk reference runtime.
- Full Reaper runtime/effect/capability ABI, typed state mutation and general function support inside browser WASM; only the verified scalar event-handler subset executes.
- A capability-secure event bridge with signature/effect verification and cancellation semantics.
- Actual Chromium, Firefox and WebKit test results, visual/accessibility parity and performance under real applications.
- Full CSS-spec compatibility including general selectors, cascade/layers, complete at-rules, animations/keyframes, custom properties, fonts and all layout modules.
- Replacement of the generated JavaScript browser adapter itself; browser DOM APIs still require a host bridge.
- Full CSS-spec compatibility, including complete cascade/selectors/layers/at-rules/keyframes/custom properties and every property/value grammar.
- Removal of the generated JavaScript browser adapter itself; the current platform needs a DOM/Web API bridge.
- Clean CMake and WASI SDK build results for the new targets.
