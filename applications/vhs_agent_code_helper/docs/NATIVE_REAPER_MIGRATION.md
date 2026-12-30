# Native Reaper migration — VHS Agent Code Helper

**Target:** Reaper source and Reaper-native runtime only for application logic and, eventually, execution.
**Status:** application logic is Reaper source; full native execution is **blocked** by missing Reaper compiler/runtime capabilities.
**Rule:** no foreign-language file is accepted as application logic. A bootstrap/platform adapter is a temporary, separately identified exception, never a completion claim.

## What "native Reaper" means

A .rpr extension alone is not enough. The following must all be true:

1. Application logic, state transitions, prompt rules, file selection, context handling, cache, patch parser/applicator, event reducers and UI model are authored in Reaper.
2. The Reaper compiler compiles those files through one verified Typed AST / IR pipeline.
3. The Reaper VM or direct machine backend executes them without the Python reference runtime.
4. Console, file, clock, secrets, JSON, TLS, HTTPS, SSE and UI effects are supplied by a versioned Reaper runtime ABI with explicit capabilities.
5. Reaper can build the same compiler/runtime from Reaper source in a deterministic bootstrap chain.
6. CI runs the native Reaper artifact, not merely python -m reaper over .rpr files.

## Current source ownership

| Area | Canonical source | Current execution boundary | State |
|---|---|---|---|
| Modes, session, commands, prompt assembly | Reaper .rpr | Reaper reference runtime | source is Reaper; runtime bootstrap remains Python |
| Workspace policy and context chunking | Reaper .rpr | Reaper file/resource effects | source is Reaper; native machine backend parity is missing |
| Diff parsing, hunk validation and patch policy | Reaper .rpr | Reaper reference runtime + explicit write adapter | source is Reaper; native filesystem service is missing |
| Stream reducer and UI state model | Reaper .rpr | not yet connected to a native renderer/stream transport | Reaper logic is ready as a model; host implementation is missing |
| HTTPS/TLS, SSE frame decoding, environment secret lookup | Required Reaper host-effect contract | currently the temporary C17/libcurl adapter | transitional, not native Reaper |
| Interactive UI rendering/input | Reaper UI model contract | currently terminal ask prompt | no native Studio renderer contract is implemented |
| Reaper compiler/runtime itself | Reaper-owned .rpr compiler sources | Python reference runtime and partial native C17 backend | self-hosting is not complete |

The legacy Python CLI, Python OpenAI SDK bridge and EEL2 UI are not part of this Reaper application source tree. The C17 host adapter remains only as a temporary platform bridge until Reaper provides the required native effects. The Python reaper package still starts the current reference runtime; the current native compiler does not yet cover the full program.

## Required Reaper-native host capabilities

The machine-readable contract is implemented in src/platform/capabilities.rpr. Required capabilities are:

- console.read_line, console.write;
- clock.epoch_seconds, clock.monotonic;
- filesystem.read_utf8, filesystem.atomic_replace, filesystem.workspace_realpath;
- secrets.resolve_reference;
- json.encode, json.decode;
- network.https_post, network.sse_stream;
- tls.verify_peer, tls.verify_hostname;
- runtime.module_load, runtime.resource_limits;
- ui.event_queue, ui.native_render.

Default policy is deny. Network destination is fixed to the OpenAI Responses endpoint. TLS verification and hostname validation are mandatory; redirects and automatic POST retries are disabled. Secrets are referenced by name and never copied into Reaper request maps.

The service names above are contracts, not currently registered working builtins. The native runtime readiness gate correctly reports them as unavailable until implemented and conformance-tested.

## Required work to remove each other language

### Remove Python runtime bootstrap
- Complete the Reaper-authored lexer, parser, lexical resolver, type/effect checker and full grammar pipeline.
- Complete Typed AST -> shared verified IR for every language feature used by the application.
- Make the VM consume that same verified IR and implement Reaper-native stack/frame, allocation, text/collection, error and resource runtimes.
- Produce a deterministic stage0 -> stage1 -> stage2 compiler bootstrap; stage2 must compile the stage2 source and match the golden corpus.
- Ship a standalone Reaper runtime/compiler executable and run CI without python -m reaper.

### Remove C17/libcurl adapter
- Implement native Reaper socket and TLS services under the versioned capability ABI.
- Add bounded HTTP/1.1 request handling for the fixed HTTPS endpoint, certificate-chain and hostname validation, timeouts, cancellation, response-size limits and redirect refusal.
- Implement a bounded SSE parser and JSON UTF-8 decoder as Reaper-native library/runtime code.
- Read the API credential from a Reaper secret capability without exposing it to source values, logs, prompt text or diagnostics.
- Implement atomic workspace replacement with canonical workspace-root checks, symlink-safe path resolution, no-follow semantics, and durability/rollback rules.
- Prove the same behavior with local TLS fixtures and negative tests before removing the bridge.

### Remove terminal REPL / provide native UI
- Keep the Reaper UI model and event reducers in .rpr.
- Add a Reaper-native Studio renderer and event queue with asynchronous request execution, cancellation, bounded backpressure, keyboard/accessibility behavior and persistent editor/session state.
- Connect the stream reducer to the Reaper-native SSE transport and render deltas incrementally.
- Retire terminal ask input only after the Studio-native UI passes integration and accessibility tests.

## Exit gate

src/platform/runtime_gate.rpr is the authoritative application gate. It returns ready only when every compiler, VM, backend, module, console, filesystem, clock, secrets, JSON, TLS, HTTPS, SSE, UI and reproducible-bootstrap requirement is true. At the current repository baseline it must return blocked.

The C17 adapter and Python reference runtime may be removed only after this gate passes on a clean checkout and the standalone Reaper artifact passes the full integration suite. No extension rename, stub intrinsic, mocked native syscall or documentation-only change may satisfy a gate.
