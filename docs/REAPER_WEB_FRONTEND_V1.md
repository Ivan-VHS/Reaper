# Reaper Web Frontend v1

**Contract:** reaper.web.frontend/v1  
**Canonical source:** Reaper .rpr  
**Workstream:** Language Engineering  
**Status:** partial end-to-end browser slice; .rpr reference-runtime export, typed C17 record lowering, generated DOM host, semantic responsive CSS, a C17 WASI module and a three-engine Playwright gate are present in source. Native .rpr AOT/WASM code generation, in-browser Reaper handler execution and passing CI evidence are still open.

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
| .rpr descriptor to serialized render plan | Partial: tools/compile_web_app.py executes the bounded Reaper reference runtime to produce the versioned source plan; this frontend pass is not yet native AOT |
| Reaper-owned Typed UI IR | Implemented v1: immutable, versioned nodes/properties/styles/events/signals/bindings/routes with source digest and fail-closed reference verification in reaper/web_typed_ui_ir.py |
| Typed UI IR to C17/WASM document | Implemented bounded lowering: tools/lower_web_plan.py emits app-specific C17 records and tools/build_web_wasm.py links them into the WASI module; WASM validates the application document before DOM mount |
| One-command .rpr-to-WASM build | Implemented pipeline in tools/compile_web_wasm.py and CMake target reaper-web-source-to-wasm; it runs the bounded reference frontend, emits Typed UI IR/C17 document and compiles the artifact with the WASI SDK |
| Reaper event-handler execution in browser | Implemented bounded scalar ABI v1: named Reaper craft functions with five i64 parameters are compiled by NativeCompiler to C17/WASM; generated host dispatches DOM events into those functions and returns their i64 result |
| C17 host-neutral render-plan ABI | Implemented: deterministic typed operations, bounded caller-owned storage, source spans and validation; native regression test in tests/test_web_plan.c |
| C17 WASI render-plan module | Implemented bounded document validation and app identity/count verification; the application-specific event module is linked into the same artifact; actual WASI/browser execution is pending CI |
| Generated browser package | Implemented by tools/generate_web_host.py; emits the HTML entry shell, generated DOM bridge, automatic manifest/plan bootstrap, stylesheet and hashed package manifest |
| DOM renderer and event bridge | Implemented for the declared UI subset: safe text/properties/styles, signals, routes, viewport changes, deterministic teardown and Reaper WASM handler dispatch |
| Semantic CSS-compatible style backend | Expanded v1: typography, flex/grid, box, overflow, border and interaction properties map through typed tokens/numeric ranges; this is not yet full CSS-spec parity/cascade support |
| Application JavaScript replacement | Application-authored JS is not required for the compiled handler subset; a generated minimal JavaScript bridge is still required by browser DOM/WebAssembly integration |
| Playwright browser conformance | Runner and CI job added for Chromium, Firefox and WebKit; current run must pass before browser parity is claimed |
| CMake package/WASM targets | reaper-web-source-to-wasm plus existing package/WASM targets are registered; WASI SDK is required |
| Complete Reaper source-to-native Typed IR AOT | Not yet implemented: the Reaper reference runtime still produces the initial descriptor plan |
| Full CSS cascade and browser CSS feature parity | Not yet implemented; the current backend covers the listed semantic property subset |
| Complete replacement of browser JavaScript runtime | Not achievable by removing JavaScript entirely: a minimal generated host bridge remains necessary for DOM/browser APIs; application logic is moving to Reaper/WASM |

The native render-plan regression was previously compiled with strict C17 diagnostics, ASan and UBSan and passed in an isolated harness. This increment adds deterministic plan-to-C17 lowering and compiles the generated application records into the WASI artifact. The new lowerer, package integration and browser startup validation have not yet been executed in a clean checkout; CI must supply the first end-to-end evidence.

tools/compile_web_app.py runs the existing Python tree-walk reference runtime with explicit step, call-depth, collection, text, heap, resource and FFI limits, then serializes the Reaper render_plan result. The manifest deliberately marks this artifact as reference-runtime output and native_aot=false. It is a source-to-plan integration slice, not the compiler's typed UI IR or native Reaper code generation.

The generated entry page loads the host and bootstrap in order. It uses same-origin scripts/styles with Subresource Integrity, and a restrictive Content Security Policy that allows only the validated inline style attributes used by semantic layout. The bootstrap fetches the generated package manifest and the .rpr plan, checks package/plan schemas, same-origin URL, SHA-256 digest and application identity, then mounts the application. The browser host validates the full plan before mounting. It creates nodes with createElement, renders text with textContent, applies only fixed properties and semantic style tokens, binds events to stable Reaper symbol names, applies signal values, switches declared routes, observes viewport width and supports deterministic unmount. It does not use innerHTML or eval. Event execution remains injected through an explicit ReaperEventHost adapter or a reaper:action CustomEvent; the browser test records dispatch rather than running Reaper application functions. The package stylesheet provides the implemented semantic layout subset, not a general CSS cascade.

The one-command compiler tools/compile_web_wasm.py runs the existing bounded Reaper reference frontend, emits a versioned Typed UI IR and app-specific C17 document, compiles Reaper-authored scalar craft handlers through NativeCompiler, then links the C17 application/handler modules with the WASI SDK. The output is a hashed WASM artifact. The generated bootstrap verifies the artifact, invokes the document validator, compares app identity and descriptor counts, and exposes the handler ABI. This is an executable Reaper-to-WASM application pipeline for the declared scalar handler profile, but the first frontend evaluation still uses the Python reference runtime; it is not yet a self-hosted Reaper-to-WASM compiler. Browser DOM mounting and browser API access remain behind the generated host adapter. The Playwright runner is configured to test Chromium, Firefox and WebKit; results remain pending CI.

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

The source-level example is **examples/web_browser_conformance.rpr**. It builds screen/heading/button/input/grid nodes, creates a JennyFlash signal, connects a property binding and routes, and declares the Reaper craft handlers run_action/search_changed. The one-command build emits Typed UI IR, the C17 document, scalar handler code and a hashed WASM artifact.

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
python -m unittest tests.test_web_plan_lowering -v
~~~

Build and test the WASI module (requires WASI SDK 35.0 on PATH or WASI_SDK_PATH):

~~~sh
python tools/build_web_wasm.py --output-dir build/web
npm install --no-save --package-lock=false playwright@1.66.1
npx playwright install --with-deps chromium firefox webkit
node tests/web/browser/conformance.mjs
~~~

The browser test checks safe text rendering, Reaper WASM handler execution and result delivery, signal updates, internal routes, expanded typography/flex/grid styles, failure-atomic URL rejection, WASM ABI layout and the app-specific C17 plan validator. The same commands are assembled in .github/workflows/reaper-web-conformance.yml. A clean run of that workflow is still required before claiming browser parity or production readiness.
