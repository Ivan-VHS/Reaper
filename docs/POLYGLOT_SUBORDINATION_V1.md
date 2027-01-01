# Reaper Polyglot Subordination Integration v1

**Status:** L0-L3 admission routing is implemented as an additive C17 API. Only synchronous C ABI dispatch is executable in this release.

## Purpose and workbook interpretation

The workbook contains 24 technical domains and one dashboard. Each domain repeats a set of 87 authority/mode/status combinations and example declarations. Those rows are useful as a coverage matrix, but they are not 2,088 independent runtime implementations.

The machine-readable map is `language-fabric/v2/reaper-subordination.v1.json`. It records domain ownership, source evidence, implementation maturity and the boundary that still applies. Repeated examples were consolidated into domain-level contracts rather than copied into Reaper as duplicate runtime features.

Reaper remains the canonical language and policy owner. Foreign grammars are not merged into `.rpr`. A toolchain catalogue entry does not prove that the tool is installed, trusted or backed by a working adapter.

## Authority levels

| Level | Meaning | Admission rule |
|---|---|---|
| L0 / `core` | Reaper language semantics, policy and dispatcher | Reaper-owned; it is not a foreign-adapter route |
| L1 / `subordinate` | Host-approved first-party component | Requires a host-verified adapter and synchronous C ABI |
| L2 / `adapter` | Separately registered foreign-language adapter | Inspect/validate by default; privileged operations require verification, capability and host authorization |
| L3 / `sandbox` | Untrusted code | In-process dispatch is denied; an external supervisor is required and is not shipped by Bridge v1 |

The verification value is an admission decision supplied by a trusted host. The bridge does not authenticate module signatures or create an operating-system sandbox by itself.

## Transport modes

| Mode | v1 status | Contract |
|---|---|---|
| `sync-c-abi` | Implemented | Existing bounded C17 callback ABI, exact language/runtime pair, sealed registry |
| `async-ipc` | Planned | External-process supervisor, bounded framing, cancellation and enforced resource limits |
| `zero-copy-shm` | Planned | Host-owned shared-region lifecycle, bounds, ownership and synchronization |
| `parallel-stream` | Planned | Host scheduler, explicit ordering, thread-safety and cancellation semantics |

The modes are not interchangeable. A C ABI callback is not IPC, shared memory, a scheduler or a sandbox. Unsupported transports return `REAPER_POLYGLOT_UNSUPPORTED`; untrusted in-process dispatch returns `REAPER_POLYGLOT_ACCESS_DENIED`.

## ABI and runtime integration

The existing adapter-registry and request ABI v1 layouts remain unchanged. The route descriptor is a separate additive ABI:

```c
ReaperPolyglotRouteV1 route = {0};
route.abi_version = REAPER_POLYGLOT_SUBORDINATION_ABI_VERSION;
route.struct_size = (uint32_t)sizeof route;
route.authority = REAPER_POLYGLOT_AUTHORITY_ADAPTER;
route.transport = REAPER_POLYGLOT_TRANSPORT_SYNC_C_ABI;

ReaperPolyglotStatus status = reaper_polyglot_dispatch_routed(
    &registry, "javascript", "node", &route, &request,
    response, sizeof response, &response_size,
    diagnostic, sizeof diagnostic
);
```

`reaper_polyglot_route_validate` is a preflight check; it does not grant a capability token. Routed dispatch still delegates to the existing bridge, which validates JSON/UTF-8, payload sizes, resource ceilings, adapter capabilities, verification state and the host authorization callback.

The root CMake build links `reaper_polyglot` into `reaper_core`. This gives Reaper's native core and its downstream consumers one shared implementation instead of a second registry or policy engine.

## Reaper grammar boundary

The workbook snippets using `поток`, `подчинить` and `выполнить_в_шине` are design notation, not current Reaper grammar. They are not copied into executable `.rpr` source. A future language-level surface must lower to this route contract and pass parser, semantic, runtime, negative and cross-backend conformance before it is advertised.

## Measurement and dashboard policy

The workbook's latency and memory columns are not measurement evidence. They are excluded from the executable profile. The dashboard remains planned until each value can be tied to a reproducible build, host target, adapter/runtime version, test or benchmark command, sample count and timestamp. Labels such as "В проде" are not treated as proof of production readiness.

## Verification

Run the focused native target and regression test:

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-polyglot-tests --config Release
ctest --test-dir build -R native-polyglot-runtime-bridge-v1 --output-on-failure
```

The native tests cover the route ABI, invalid tiers and transports, L0/L3 denial, L1 verification, L2 inspect-only behavior, unsupported transports and a successful host-authorized routed call.

Passing these tests proves the C17 routing/dispatch contract only. It does not prove that a third-party compiler/runtime is installed, that a language frontend exists, or that a foreign program is semantically equivalent to Reaper code.


## Local provider framed transport addendum

A bounded, synchronous request/result framing layer is now available for a host-supervised local provider channel. The additive API is `reaper/provider_transport.h`; implementation is `provider_transport.c`. It uses a four-byte big-endian payload length, capped UTF-8 JSON frames, non-blocking read/write callbacks, a readiness callback, a monotonic absolute deadline and a cancellation callback. `reaper_polyglot_provider_dispatch_v1` can be registered as an existing `ReaperPolyglotDispatchV1` callback.

This does **not** change the status of `async-ipc`: the OS process supervisor, process creation/teardown, hard CPU/RAM/IO enforcement and provenance binding remain host responsibilities. No sandbox or asynchronous IPC support is claimed. The new CTest target is `native-polyglot-provider-transport-v1`; it exercises partial I/O, deadline/cancellation, frame limits and three provider runtimes routed through the existing sealed Reaper registry.
