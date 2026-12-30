# Reaper Web Frontend v1

**Contract:** reaper.web.frontend/v1  
**Canonical source:** Reaper .rpr  
**Workstream:** Language Engineering  
**Status:** partial end-to-end browser slice; .rpr export, generated DOM host, semantic responsive CSS, a typed v2 action VM, a C17 WASI render-plan module and a three-engine Playwright gate are present in source. Native .rpr AOT/WASM lowering, execution of arbitrary Reaper function bodies in-browser and passing CI evidence are still open.

## 1. Product goal

A Reaper application must be able to own its complete application frontend without requiring the application author to maintain HTML templates, CSS stylesheets, JavaScript event code or a JavaScript UI framework.

The application source remains Reaper:

- the component tree is described by Reaper values and Reaper functions;
- properties and semantic styles are typed descriptors, not embedded foreign-language fragments;
- state is represented by Reaper-owned signals and bindings;
- event handlers are named Reaper symbols;
- routes and application composition are explicit Reaper descriptors;
- the browser renderer and host bridge are compiler/runtime outputs, not application source files.

This is a frontend capability of the existing Reaper language. It is not a second markup language and does not introduce a new parser or keyword dialect. Existing .rpr syntax and the Semantic Core remain authoritative.

The intended developer workflow is:

~~~text
Write .rpr UI + application logic
             |
             v
      Reaper frontend
             |
             v
      verified UI IR
             |
             v
   WebAssembly application
             |
             v
 generated browser host bridge
             |
             v
    browser DOM / browser APIs
~~~

The target is direct browser integration through typed host calls, not a mandatory JavaScript virtual-DOM framework. WebAssembly does not expose browser DOM objects by itself; a small generated host bridge is therefore required. The bridge is part of the Reaper toolchain and is not handwritten or maintained by the application author.

## 2. Reaper source surface

The first implementation surface is **dom/web/frontend.rpr**. It exports constructors and validators for:

- semantic UI nodes: screen, stack, row, grid, text, heading, button, input, form, image, link, list, canvas, component, slot, divider, modal, menu and table roles;
- a constrained semantic property set, including labels, text, values, accessibility names and form state;
- semantic style tokens such as layout, alignment, spacing, dimensions, surface, ink, typography, corners, borders, overflow and motion;
- named event descriptors for click, input, change, submit, focus, blur, keyboard and pointer events;
- signal bindings, application routes and complete application descriptors.

The canonical node envelope is:

~~~text
[
  "reaper.web.node.v1",
  role,
  node_id,
  properties,
  style_descriptor,
  event_descriptors,
  children
]
~~~

The source uses normal Reaper functions rather than HTML-like tag syntax:

~~~reaper
import "../dom/web/frontend.rpr" as web

make button_event := web["event"]("click", "increment_counter")
make button_style := web["style"]([
    ["surface", "action.primary"],
    ["ink", "text.on_action"],
    ["corner", 8],
    ["padding", 12]
])

make action := web["node"](
    "button",
    "counter-button",
    [["label", "Add one"], ["accessible_name", "Increase counter"]],
    button_style[1],
    [button_event[1]],
    []
)
~~~

A handler is an ASCII Reaper symbol, not a string of executable JavaScript. The constructor checks the symbol shape. The generated browser host validates and dispatches these names only through an explicitly supplied host callback. The browser fixture uses a recording callback to verify event delivery; it does not yet resolve the symbol against a compiled Reaper function table or execute the Reaper function inside the browser. That requires a versioned event ABI, handler-signature/effect verification and an executable Reaper runtime/backend in the browser.

No new syntax is required for this API. The language's existing craft, make, vary, change, yield, imports, lists and function-call forms are sufficient for the initial Reaper source surface.

## 3. Semantic styles instead of authored CSS

A Reaper UI style uses a finite set of semantic properties and project/theme tokens. It deliberately does not accept arbitrary CSS declarations, selectors, style strings, CSS-in-JS fragments or stylesheet source.

This makes it possible for the compiler/runtime to choose a rendering strategy while preserving meaning:

- surface: "action.primary" resolves through a theme token;
- ink: "text.primary" resolves through a semantic foreground token;
- gap, padding, dimensions and opacity have validated numeric values;
- layout, alignment, overflow, motion and typography are explicit values;
- component styles can be scoped by node/component identity in a future renderer.

The current Reaper module validates the token/property vocabulary and basic value domains. The generated host stylesheet maps the supported semantic subset to scoped CSS variables, layout primitives and responsive rules; unsupported CSS properties and arbitrary selector/source fragments remain rejected. The browser host applies only the declared semantic style set. This is not a complete implementation of the CSS cascade, arbitrary CSS interoperability or every responsive layout primitive.

## 4. State, events and host boundary

The first source layer reuses JennyFlash signals. A UI binding identifies a signal, node and supported property. Signal updates remain Reaper values; the browser host is expected to deliver input events to Reaper handlers and apply verified state changes back to the affected nodes.

The native event boundary added with this contract is:

- a versioned C17 ABI;
- caller-owned queue storage;
- a bounded FIFO with monotonic sequence IDs;
- stable numeric node and handler IDs;
- typed boolean, integer, finite floating-point, text and byte payload kinds;
- 256 bytes of inline data for small payloads, with 64-bit opaque host-buffer
  handles and a 32-bit payload length for larger text/byte values;
- fail-closed validation for unknown event kinds, invalid payload shapes, oversize data, invalid queue state and full queues.

The queue is single-owner and caller-serialized. It is not a thread-safe queue, a DOM implementation, a browser API, a scheduler or a privilege grant. Payloads larger than the inline area are referenced by opaque 64-bit handles; the host keeps their storage alive until dispatch completes and owns their release. The queue never dereferences host memory. The host must validate UTF-8 before passing text payloads. Event delivery and state mutation remain governed by the Reaper runtime's effect/capability rules.

## 5. Safety and escape hatches

The public UI model intentionally excludes executable foreign-language escape hatches:

- no arbitrary JavaScript attributes or inline scripts;
- no untrusted innerHTML path;
- no arbitrary CSS declarations in semantic style descriptors;
- no implicit network, storage, clipboard, media, device or navigation permissions;
- no ambient browser object access.

Text must be rendered as text, not interpreted as markup. URL navigation, network requests, storage, clipboard, camera/microphone, audio, GPU and other browser APIs require individually typed host contracts and explicit capability admission. A descriptor cannot grant its own capabilities.

An explicitly trusted host adapter may be supplied by a platform integration, but it must not become a place to hide application behavior in JavaScript. Application policy and event handlers remain Reaper code.

## 6. Current implementation and limits

This increment adds:

| Surface | Status in this branch |
|---|---|
| Reaper UI node/property/style/event descriptors | Implemented in dom/web/frontend.rpr; reference-runtime smoke and package tests are registered |
| Reaper application, signal binding and route descriptors | Implemented and revalidated at the render_plan boundary |
| .rpr descriptor to serialized render plan | Partial: tools/compile_web_app.py executes the existing tree-walk reference runtime and exports the versioned JSON plan; this is not native compiler lowering |
| C17 host-neutral render-plan ABI | Implemented: deterministic typed operations, bounded caller-owned storage, source spans and validation; native regression test in tests/test_web_plan.c |
| C17 native action dispatch ABI | Implemented: stable handler table, event/payload checks, host-issued capability gates and deterministic symbol lookup; compiler emission and browser/WASM connection remain open |
| C17 WASI render-plan module | Implemented as a bounded C backend for caller-populated typed records, with linear-memory checks and exported ABI layout; actual WASI compilation/browser execution is pending CI |
| Generated browser package | Implemented by tools/generate_web_host.py; emits the HTML entry shell, DOM host, automatic manifest/plan bootstrap, stylesheet and hashed package manifest |
| DOM renderer and event bridge | Partial: generated index bootstraps the plan, validates before mounting, then applies safe DOM/text/properties/styles, named events, signals, routes, resizing and teardown; native dispatch ABI exists, but compiler symbol emission and browser/WASM execution remain open |
| Semantic CSS and responsive layout | Partial: finite semantic token map, flex/grid/stack rules, compact/medium/wide viewport handling, focus and reduced-motion support |
| Playwright browser conformance | Runner and CI job added for Chromium, Firefox and WebKit; no passing browser result is claimed until the workflow finishes |
| CMake package/WASM targets | Optional reaper-web-package and reaper-web-wasm targets are registered; WASI SDK is required for the latter |
| Reaper-native typed UI IR and .rpr AOT lowering | Not implemented |
| WebAssembly code generation and execution of Reaper application logic | Not implemented |
| Full replacement of arbitrary XML/HTML/CSS/JS application sources | Target outcome, not yet achieved |

The first native render-plan regression was previously compiled with strict C17 diagnostics, ASan and UBSan and passed in an isolated harness. The current branch adds a Reaper source exporter, generated browser package, DOM host bridge, WASI build script and Playwright browser matrix. These newly added stages have not been executed in a clean checkout yet; CI must supply the first end-to-end evidence.

tools/compile_web_app.py runs the existing Python tree-walk reference runtime with explicit step, call-depth, collection, text, heap, resource and FFI limits, then serializes the Reaper render_plan result. The manifest deliberately marks this artifact as reference-runtime output and native_aot=false. It is a source-to-plan integration slice, not the compiler's typed UI IR or native Reaper code generation.

The generated entry page loads the host and bootstrap in order. It uses same-origin scripts/styles with Subresource Integrity, and a restrictive Content Security Policy that allows only the validated inline style attributes used by semantic layout. The bootstrap fetches the generated package manifest and the .rpr plan, checks package/plan schemas, same-origin URL, SHA-256 digest and application identity, then mounts the application. The browser host validates the full plan before mounting. It creates nodes with createElement, renders text with textContent, applies only fixed properties and semantic style tokens, binds events to stable Reaper symbol names, applies signal values, switches declared routes, observes viewport width and supports deterministic unmount. It does not use innerHTML or eval. Event execution remains injected through an explicit ReaperEventHost adapter or a reaper:action CustomEvent; the browser test records dispatch rather than running Reaper application functions. The package stylesheet provides the implemented semantic layout subset, not a general CSS cascade.

The native action ABI in include/reaper/web_actions.h and src/web_actions.c validates a sorted immutable handler table, stable event/payload contracts and host-issued capability grants before calling a native action thunk. It is a dispatch primitive, not yet compiler output: handler IDs are not currently emitted from verified .rpr symbols, and the browser/WASM event path does not invoke this table yet. See docs/REAPER_WEB_ACTION_ABI_V1.md for its exact ownership and limits.\n\nThe WASI target compiles the C17 plan validator and mailbox into a browser-loadable module. It exports a versioned ABI and a C layout table, checks top-level and nested linear-memory ranges, and includes an executable plan smoke entry point. It is not a WebAssembly compiler for .rpr: callers still have to populate the C typed records, and the new .rpr JSON plan is not yet lowered into those records. The Playwright runner is configured to test the generated package and WASM module in Chromium, Firefox and WebKit, but those browser results remain pending CI.


## 6A. Reaper action runtime v2

The v2 render-plan profile adds a closed, typed action table to the Reaper application descriptor. Application events no longer have to stop at an external callback: the generated host can execute an action program authored through Reaper's `action()`, `application_with_actions()` and `render_plan_with_actions()` functions.

The plan schema is `reaper.web.render-plan.v2` and has seven fields:

1. schema identifier;
2. application identifier;
3. the v1 deterministic render instructions;
4. Reaper signal records;
5. signal bindings;
6. route descriptors;
7. validated Reaper action descriptors.

An action is a list of typed operations, not JavaScript source. The first runtime profile supports:

| Operation | Meaning | Validation |
|---|---|---|
| `signal_set` | Set a signal to a scalar value | Value type must match the signal's initial type |
| `signal_add` | Add a finite number | Numeric signal and finite operand required |
| `signal_toggle` | Toggle a boolean | Boolean signal required |
| `signal_append` | Append text | Text signal and text operand required |
| `signal_from_event` | Copy event `value` or `checked` into a signal | Source field and destination type must match |
| `navigate` | Switch to a declared route | Route must exist in the application descriptor |
| `focus` | Focus a declared interactive node | Target must be a supported focusable control |

The validation boundary checks action count (512 maximum), operations per action (64 maximum), unique action identifiers, operation shapes, signal types, route/node references and complete event-to-action coverage. The browser host repeats the validation before mounting. Signal writes are staged and type-checked before they are committed to the DOM bindings. A v2 event can still be observed by an explicitly installed host callback, but the typed Reaper action is executed internally first. The v1 callback-only profile remains supported for compatibility.

Example:

~~~reaper
make run_action := web["action"]("run_action", [["signal_add", "count", 1]])
make search_action := web["action"]("search_changed", [["signal_from_event", "query", "value"]])

make app := web["application_with_actions"](
    "example.counter",
    root[1],
    theme[1][1],
    [count_signal[1], query_signal[1]],
    [count_binding[1], query_binding[1]],
    [home_route[1]],
    [run_action[1], search_action[1]]
)
make plan := web["render_plan_with_actions"](app[1])
~~~

This is a bounded action VM profile, not general execution of arbitrary `.rpr` function bodies in WebAssembly. It does not yet provide async functions, user-defined function calls, effects, timers, network/storage APIs, full forms or the complete browser/OS API surface. Unsupported operations fail closed. The C17/WASI module remains a render-plan validator and mailbox; it is not an `.rpr` compiler or the executor for this action table.

## 7. Completion gates

A production-ready Reaper web frontend must pass all of the following before it is advertised as a full HTML/CSS/JS replacement:

1. **Frontend semantics:** Reaper-authored node, property, style, event, signal and route descriptors lower into a versioned typed UI IR with source provenance.
2. **Handler resolution:** every event symbol resolves to a valid Reaper function with a checked signature and permitted effect set.
3. **Renderer contract:** the browser host API covers node lifecycle, attributes/properties, text, events, focus, accessibility, layout invalidation and deterministic teardown.
4. **WASM backend:** compilation emits a verified module and a reproducible package for a declared browser/runtime profile.
5. **Generated host bridge:** the build produces the minimal browser bootstrap and typed imports; application authors do not write or maintain JavaScript.
6. **Style backend:** semantic theme tokens become scoped rendered styles with responsive layout and reduced-motion support.
7. **Security:** untrusted text/URLs, event payloads, fetch and storage effects are validated; no raw-script or raw-markup bypass exists.
8. **Parity:** Reaper handler/state behavior is deterministic across the reference runtime and browser/WASM backend for the advertised subset.
9. **Browser tests:** Chromium, Firefox and WebKit coverage includes malformed descriptors, event ordering, cancellation, keyboard/accessibility, resize, navigation and fault recovery.
10. **Toolchain independence:** a clean build can compile and run a Reaper web application without a user-authored HTML/CSS/JS application frontend or mandatory third-party JavaScript framework.

## 8. Example and verification

The source-level example is **examples/web_frontend_smoke.rpr**. It builds a screen, heading and button, creates a JennyFlash signal, connects a property binding and a route, and checks rejection cases.

Run the current reference-runtime smoke test:

~~~sh
python -m unittest tests.test_web_frontend -v
~~~

Run the native event boundary test:

~~~sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-web-frontend-tests reaper-web-actions-tests
ctest --test-dir build -R "native-web-frontend-event-queue|native-web-action-dispatch" --output-on-failure
~~~

Build the browser package and compile the Reaper browser fixture:

~~~sh
python tools/generate_web_host.py --output-dir build/web
python tools/compile_web_app.py examples/web_browser_conformance.rpr --output-dir build/web
~~~

Build and test the WASI module (requires WASI SDK 35.0 on PATH or WASI_SDK_PATH):

~~~sh
python tools/build_web_wasm.py --output-dir build/web
npm install --no-save --package-lock=false playwright@1.66.1
npx playwright install --with-deps chromium firefox webkit
node tests/web/browser/conformance.mjs
~~~

The browser test checks safe text rendering, named event dispatch, signal updates, internal routes, responsive row layout, failure-atomic URL rejection, WASM ABI layout and its plan smoke test. The same commands are assembled in .github/workflows/reaper-web-conformance.yml. A clean run of that workflow is still required before claiming browser parity or production readiness.


## 8. Reaper Studio Workbench 2027

The dedicated Studio browser surface is authored in `studio/web/reaper_studio.rpr`. It composes the explorer, source editor, inspector, frontend pipeline, output/diagnostics panel and textual status strip through the canonical descriptors in `dom/web/frontend.rpr`. The visible language ownership map distinguishes Reaper application source, C17 native mechanisms, Python reference tooling and generated JavaScript/CSS host artifacts.

Build the standalone Studio package:

```sh
cmake -S . -B build/studio-web \
  -DREAPER_BUILD_WEB_PACKAGE=ON \
  -DREAPER_BUILD_WEB_WASM=ON
cmake --build build/studio-web --target reaper-web-studio reaper-web-studio-wasm
python -m http.server 8080 --directory build/studio-web/web-studio
```

The generated package is written to `build/studio-web/web-studio`. Its HTML entry, JavaScript DOM host and semantic CSS are generated by `tools/generate_web_host.py`; they are not hand-authored application sources. Reaper remains the owner of view semantics, state descriptors and named event symbols. C17 remains the bounded host/WASM boundary; Python remains the bounded reference compiler path.

**Maturity boundary:** the Studio source and render-plan package are a browser workbench implementation slice. In-browser buttons emit stable Reaper action symbols, but this does not yet resolve those symbols to executable Reaper functions. The current render-plan compiler is the bounded Python reference runtime (`native_aot=false`); native typed UI IR/AOT lowering and end-to-end Reaper handler execution remain separate gates. Do not describe the browser surface as a full native IDE or claim build/run/save is executed by the browser until those integrations are implemented and tested.
