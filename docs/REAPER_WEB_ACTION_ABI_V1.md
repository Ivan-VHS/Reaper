# Reaper Web Native Action ABI v1

**Contract:** `reaper.web.actions.v1`  
**ABI:** C17, `REAPER_WEB_ACTION_ABI_VERSION = 1`  
**Public header:** `include/reaper/web_actions.h`  
**Implementation:** `src/web_actions.c`  
**Tests:** `tests/test_web_actions.c`

## Purpose

The generated browser host already translates DOM input into versioned `ReaperWebEvent` records. This ABI adds the native dispatch boundary that validates those records and maps stable numeric handler IDs to native Reaper entry points or verified host thunks.

The action table is compiler-facing infrastructure. This change does not claim that the current .rpr compiler emits the table yet, nor that the browser host already executes Reaper functions. Until compiler lowering and the browser/WASM bridge are integrated, a host must provide the validated table explicitly.

## Contract

- Handler IDs are nonzero and strictly increasing. Validation rejects duplicates and unsorted entries; dispatch uses binary search.
- Every handler declares its accepted event-kind bitmask, exact payload kind and required capability set.
- A dispatch is rejected before invoking the handler when the event shape, event kind, payload kind or capability grants do not match.
- Inline text payloads are checked for valid UTF-8. Boolean values must be 0 or 1, floating-point values must be finite, and larger text/byte values require a nonzero opaque host handle.
- External payloads are capped at 1 MiB. The host owns handle resolution, storage lifetime and UTF-8 validation for external text.
- The host-issued capability set is independent from the handler table. A declaration can request a capability but cannot grant it.
- The action table and entries are immutable and remain alive while the runtime uses them. Dispatch and capability updates are caller-serialized; this v1 runtime does not add implicit threading or scheduling.

## Build and verify

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-web-actions-tests
ctest --test-dir build -R native-web-action-dispatch --output-on-failure
```

The native test covers accepted dispatch, capability denial and grant, unknown handlers, disallowed event kinds, payload mismatch, invalid booleans, non-finite numbers, malformed UTF-8, external payload limits, duplicate/unsorted tables and handler failure propagation.

## Remaining integration gates

1. Lower verified .rpr handler symbols to stable IDs and emit the immutable action table from typed UI IR.
2. Verify handler signatures and effects against the language Semantic Core before native code generation.
3. Connect browser event records and opaque payload handles to the WASM/native runtime with explicit ownership and cancellation semantics.
4. Execute Reaper handlers in the browser target and compare their state transitions with the reference runtime.
5. Pass browser, accessibility, resource-limit and reproducible-build conformance before retiring legacy frontend sources.


## Migration update — pointer movement and build integration

The append-only Reaper web event kind `REAPER_WEB_EVENT_POINTER_MOVE = 11` is now admitted by the native action ABI, included in the action event mask and covered by a dispatch regression test. Existing numeric event IDs remain unchanged.

`src/web_actions.c` is now part of the `reaper_web_frontend` static library. CMake exposes `reaper-web-actions-tests` and registers `native-web-action-dispatch` in CTest; the event mailbox is independently tested by `reaper-web-frontend-tests` / `native-web-frontend-event-queue`. The web migration workflow builds these two native targets and runs both tests. A queued GitHub run is not considered a passing test result.
