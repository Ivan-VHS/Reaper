# Reaper Web Frontend v1

**Contract:** reaper.web.frontend/v1  
**Canonical source:** Reaper .rpr  
**Workstream:** Language Engineering  
**Status:** partial end-to-end browser slice; .rpr export, generated DOM host, semantic responsive CSS, a C17 WASI render-plan module and a three-engine Playwright gate are present in source. Native .rpr AOT/WASM lowering, in-browser Reaper handler execution and passing CI evidence are still open.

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
| C17 WASI render-plan module | Implemented as a bounded C backend for caller-populated typed records, with linear-memory checks and exported ABI layout; actual WASI compilation/browser execution is pending CI |
| Generated browser package | Implemented by tools/generate_web_host.py; emits the HTML entry shell, DOM host, automatic manifest/plan bootstrap, stylesheet and hashed package manifest |
| DOM renderer and event bridge | Partial: generated index bootstraps the plan, validates before mounting, then applies safe DOM/text/properties/styles, named events, signals, routes, resizing and teardown; Reaper handler resolution/execution is still a host integration gate |
| Semantic CSS and responsive layout | Partial: finite semantic token map, flex/grid/stack rules, compact/medium/wide viewport handling, focus and reduced-motion support |
| Playwright browser conformance | Runner and CI job added for Chromium, Firefox and WebKit; no passing browser result is claimed until the workflow finishes |
| CMake package/WASM targets | Optional reaper-web-package and reaper-web-wasm targets are registered; WASI SDK is required for the latter |
| Reaper-native typed UI IR and .rpr AOT lowering | Not implemented |
| WebAssembly code generation and execution of Reaper application logic | Not implemented |
| Full replacement of arbitrary XML/HTML/CSS/JS application sources | Target outcome, not yet achieved |

The first native render-plan regression was previously compiled with strict C17 diagnostics, ASan and UBSan and passed in an isolated harness. The current branch adds a Reaper source exporter, generated browser package, DOM host bridge, WASI build script and Playwright browser matrix. These newly added stages have not been executed in a clean checkout yet; CI must supply the first end-to-end evidence.

tools/compile_web_app.py runs the existing Python tree-walk reference runtime with explicit step, call-depth, collection, text, heap, resource and FFI limits, then serializes the Reaper render_plan result. The manifest deliberately marks this artifact as reference-runtime output and native_aot=false. It is a source-to-plan integration slice, not the compiler's typed UI IR or native Reaper code generation.

The generated entry page loads the host and bootstrap in order. It uses same-origin scripts/styles with Subresource Integrity, and a restrictive Content Security Policy that allows only the validated inline style attributes used by semantic layout. The bootstrap fetches the generated package manifest and the .rpr plan, checks package/plan schemas, same-origin URL, SHA-256 digest and application identity, then mounts the application. The browser host validates the full plan before mounting. It creates nodes with createElement, renders text with textContent, applies only fixed properties and semantic style tokens, binds events to stable Reaper symbol names, applies signal values, switches declared routes, observes viewport width and supports deterministic unmount. It does not use innerHTML or eval. Event execution remains injected through an explicit ReaperEventHost adapter or a reaper:action CustomEvent; the browser test records dispatch rather than running Reaper application functions. The package stylesheet provides the implemented semantic layout subset, not a general CSS cascade.

The WASI target compiles the C17 plan validator and mailbox into a browser-loadable module. It exports a versioned ABI and a C layout table, checks top-level and nested linear-memory ranges, and includes an executable plan smoke entry point. It is not a WebAssembly compiler for .rpr: callers still have to populate the C typed records, and the new .rpr JSON plan is not yet lowered into those records. The Playwright runner is configured to test the generated package and WASM module in Chromium, Firefox and WebKit, but those browser results remain pending CI.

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
cmake --build build --target reaper-web-frontend-tests
ctest --test-dir build -R native-web-frontend-event-queue --output-on-failure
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


## Native scene adapter v1

The native semantic scene contract now has a direct adapter into the canonical
Reaper web frontend descriptor. `frameworks/native_ui_web_adapter_v1.rpr`
converts the existing ten-field scene model into a validated Reaper application
tree and render plan. It keeps stable node IDs, component kinds, layout regions,
data-binding names, theme identity, focus order, visibility/disabled/selected
state, and action IDs. Named UI events use the fixed
`dispatch_scene_action` Reaper handler symbol.

The adapter is exercised against every scene registered in
`frameworks/web_surface_migration_v1.rpr`; the browser package test compiles the
DAK desktop scene to the canonical render-plan schema and verifies node, event,
route and metadata operations.

This is a real scene-to-render-plan bridge, not a completed product cutover.
The current browser host still needs a runtime-provided handler table that
resolves each emitted event to the corresponding native scene action and invokes
the Reaper function under the scene's capability/confirmation policy. Native
AOT/WASM execution and visual, interaction and accessibility parity with each
legacy page remain release gates. Existing HTML/CSS/JS compatibility sources
must not be deleted until those gates pass. Generated browser host JavaScript,
CSS and the minimal HTML entry shell remain compiler/runtime artifacts, not
application-authored source.


### Action metadata bridge

Each interactive native scene node now carries its referenced action descriptor
into the Reaper render plan and generated DOM metadata: stable action ID, action
kind, required capability, confirmation requirement, shortcut and target. The
browser event detail includes that descriptor alongside the node ID and input
payload. A consuming `ReaperEventHost` can therefore resolve the declared
operation and enforce capability/confirmation policy before execution.

This remains a metadata bridge, not a claim that a Reaper runtime dispatcher is
already embedded in the browser package. The generated bootstrap forwards the
event to `ReaperEventHost.dispatch` when an application host provides it, or
raises the documented `reaper:action` event for a native/container host.


## Extended controls and pointer semantics

The v1 semantic event vocabulary now includes `pointer_move`, mapped by the generated host to the browser's `pointermove` event and appended as event kind 11 in the C17 queue ABI. Existing event-kind numeric values are unchanged. The semantic input type set now includes `range` for bounded controls such as zoom. These additions do not grant file, clipboard, network or media access; those operations remain explicit host actions guarded by capability admission.

The HopeYouRise Frame Inspector is the first consumer of this expanded surface. Its Reaper source covers the control tree, zoom signal/binding, pointer sampling event, local-import/export requests and deterministic numeric helpers. Its C17/browser host services still need to execute image decoding, pixel-buffer access, canvas rendering, PNG encoding and clipboard writing.
