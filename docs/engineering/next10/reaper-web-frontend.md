# NEXT-10 — Reaper Web Frontend

**Task:** reaper-web-frontend-foundation-v1  
**Repository:** Ivan-VHS/Reaper  
**Primary stream:** Language Engineering  
**Branch:** feature/reaper-web-render-plan-2026-12-21  
**Status:** partial end-to-end browser path added on this branch; the generated package, reference-runtime plan export, DOM renderer, WASI C backend and Playwright matrix await clean CI evidence. Reaper-native AOT and in-browser handler execution remain open.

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
| 6 | Lower Reaper descriptors into typed UI IR | UI node IDs, types, properties, event signatures, signal references and source spans verified before codegen | Existing general compiler pipeline is bounded; implement only a verified slice | Medium | Partial: dom/web/frontend.rpr emits a versioned render plan; tools/compile_web_app.py exports it using the reference tree-walk runtime. Native typed UI IR and compiler lowering remain open |
| 7 | Define typed browser host ABI and WASM import profile | Versioned browser host functions, memory ownership, payload layout, capability IDs and error mapping | DOM is not directly callable from WASM; retain a narrow generated host adapter | Medium | Partial: C17 WASI plan backend exports ABI/layout metadata and bounded linear-memory validation; it is not an .rpr-to-WASM compiler |
| 8 | Generate the browser host bootstrap and semantic-style output | Deterministic build output; generated host handles DOM, events, styles and teardown | Do not require application-owned JavaScript or npm frameworks | Medium | Partial: generated package, safe DOM mount, events, signals, routes, responsive CSS and unmount added; native action dispatch ABI added; compiler symbol emission and browser/WASM connection are still open |
| 9 | Add browser end-to-end and accessibility conformance | Real browser execution, keyboard/focus/ARIA, resizing, routes, event ordering and failures | Browser matrix may be unavailable in local CI; separate portable unit and browser suites | Medium | CI configured: Playwright runner targets Chromium, Firefox and WebKit; actual results are pending |
| 10 | Prove frontend replacement and publish maturity evidence | Build at least one useful app from .rpr only; no authored HTML/CSS/JS; backend parity and clean build report | Keep legacy web code only as a migration fixture; never claim completion on descriptor validation alone | Medium | Predicted |

## Known / inferred / unknown

### Known

- Reaper is the canonical owner of general application logic and language semantics.
- Current .rpr grammar already has functions, imports, lists, conditionals and loops; this increment does not add grammar keywords.
- The existing compiler pipeline is a bounded slice and does not yet provide Reaper-to-WASM application code generation.
- The new C17 event mailbox compiled locally with -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror and its regression executable passed.
- The C17 native action dispatch ABI validates sorted handler tables, event/payload shape, UTF-8/finite numeric payloads and host-issued capability grants before dispatch; its isolated test executable passed with strict diagnostics, AddressSanitizer and UndefinedBehaviorSanitizer.
- The C17 host-neutral render-plan API emits deterministic node/text/property/style/event/child operations from pre-order typed input records; its isolated regression executable passed with AddressSanitizer and UndefinedBehaviorSanitizer.
- Root CMake now declares the `reaper_web_frontend` target and a `native-web-render-plan` CTest entry; a clean repository-wide configure/build and CI result are still pending.
- The Reaper source module now exports `render_plan`; the package compiler runs the existing tree-walk reference runtime with bounded resources and serializes its JSON-compatible plan. The manifest marks this output as reference-runtime output, not native AOT.
- The generated browser host validates plans before mounting, uses textContent and DOM element/property APIs, rejects unsafe URLs, applies a fixed semantic style vocabulary and implements signal updates, route switching, typed v2 Reaper actions (with v1 callback compatibility) and unmount.
- The v2 render-plan contract and generated host add a bounded action table for signal set/add/toggle/append, event-to-signal transfer, declared route navigation and focus. This executor handles only registered typed operations; it does not run arbitrary Reaper function bodies.
- A WASI build tool and C exports were added for the bounded C render-plan validator, with a versioned memory-layout table and nested linear-memory range checks. It does not yet compile Reaper source into WASM or execute Reaper application functions.
- A Playwright runner and GitHub Actions workflow are configured for Chromium, Firefox and WebKit, but no passing run has yet been observed.
- CMake integration and the reference-runtime source harness have been added to the feature branch.

### Inferred

- A generated JavaScript host bridge is the practical browser boundary for WebAssembly, but application-authored logic and UI remain Reaper.
- Direct DOM updates plus a typed event queue can satisfy the no-framework requirement without introducing a competing UI runtime.

### Unknown

- Reaper `.rpr` descriptor-to-typed-IR lowering and native AOT pipeline; the current JSON plan export uses the tree-walk compatibility runtime.
- Lowering the serialized `.rpr` render plan into the WASM C record ABI and executing arbitrary Reaper handler function bodies inside the browser; the current v2 action executor is intentionally a small typed operation set.
- A capability-secure event bridge with signature/effect verification and cancellation semantics.
- Actual Chromium, Firefox and WebKit test results, visual/accessibility parity and performance under real applications.
- Clean CMake and WASI SDK build results for the new targets.
