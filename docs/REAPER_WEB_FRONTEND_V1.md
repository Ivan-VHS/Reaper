# Reaper Web Frontend v1

**Contract:** reaper.web.frontend/v1  
**Canonical source:** Reaper .rpr  
**Workstream:** Language Engineering  
**Status:** partial foundation; browser renderer, WASM backend and generated host bridge are not yet implemented.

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

A handler is an ASCII Reaper symbol, not a string of executable JavaScript. The current constructor checks the symbol shape. Resolving it against the compiled application symbol table and dispatching it in a browser runtime are subsequent compiler/host integration gates.

No new syntax is required for this API. The language's existing craft, make, vary, change, yield, imports, lists and function-call forms are sufficient for the initial Reaper source surface.

## 3. Semantic styles instead of authored CSS

A Reaper UI style uses a finite set of semantic properties and project/theme tokens. It deliberately does not accept arbitrary CSS declarations, selectors, style strings, CSS-in-JS fragments or stylesheet source.

This makes it possible for the compiler/runtime to choose a rendering strategy while preserving meaning:

- surface: "action.primary" resolves through a theme token;
- ink: "text.primary" resolves through a semantic foreground token;
- gap, padding, dimensions and opacity have validated numeric values;
- layout, alignment, overflow, motion and typography are explicit values;
- component styles can be scoped by node/component identity in a future renderer.

The current Reaper module validates the token/property vocabulary and basic value domains. It does not yet generate CSS, compute a browser cascade, or render a component. Those remain backend work; the existence of a style descriptor is not evidence of browser rendering.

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
| Reaper UI node/property/style/event descriptors | Partial: source module and smoke example added |
| Reaper application, signal binding and route descriptors | Partial: validation implemented in Reaper source |
| Duplicate node IDs, duplicate style/property/event keys and bounded tree validation | Implemented in the source validator; reference-runtime execution still needs CI confirmation |
| Inline JavaScript and arbitrary CSS rejection | Implemented in descriptor validation |
| C17 host event mailbox | Implemented, bounded and covered by native C regression tests |
| C17 host-neutral render-plan ABI | Implemented: deterministic typed operations, bounded caller-owned storage, source spans and validation; covered by `tests/test_web_plan.c` |
| CMake build/install integration | Render-plan library and CTest target are registered; full root configure/build has not yet been run |
| Typed UI IR and compiler lowering | Not implemented |
| WebAssembly code generation for Reaper applications | Not implemented |
| Generated browser host bridge / DOM renderer | Not implemented |
| Browser integration, accessibility and visual regression suite | Not implemented |
| Full replacement of HTML/CSS/JS application source | Target outcome, not yet achieved by this foundation increment |

The C event mailbox and the standalone render-plan unit test have been locally compiled and tested with strict C17 diagnostics; the render-plan test also passes AddressSanitizer and UndefinedBehaviorSanitizer in the isolated test harness. The root CMake graph now declares the previously referenced `reaper_web_frontend` library and registers the render-plan CTest target, but a clean root configure/build and CI run are still required.

The render-plan API consumes a caller-provided, pre-order typed C view of UI nodes. It emits deterministic host-neutral operations for node creation, text, typed properties, semantic styles, event bindings and parent-child attachment. It checks node identity and tree shape, source spans, UTF-8, URL schemes, input types, style tokens and numeric ranges, duplicate fields, handler IDs, resource limits and output capacity before emission. It uses caller-owned storage, allocates no memory and leaves the instruction buffer unchanged on failure.

This is not yet the missing compiler integration: the API does not parse `.rpr`, lower the Reaper descriptor model into this C view, resolve Reaper handler symbols, create DOM nodes, generate a browser host bridge or emit WebAssembly. The renderer and browser/WASM stages remain open.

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

These commands validate the descriptor foundation and event mailbox only. They do not validate a browser renderer or WASM output, which do not exist yet.
