# Reaper Local Provider Fabric v1

## Purpose

Reaper is the single admission, routing and request/result coordinator. Each project keeps its own domain functions and native execution boundary. A repository-local adapter exports stable operation identifiers and delegates to existing project functions; it does not copy their algorithms into Reaper.

The portfolio registry is `providers/federation.v1.json`. It enumerates the 12 local providers and their adapter contracts. Reaper itself owns the coordinator implementation.

## Request and result envelopes

Requests use `vhs.module-call.v1` from `language-fabric/v1/module-call.schema.json`. The request ID, function ID, argument types, argument values, ownership, declared effects and resource budget travel together. Each provider adapter checks the operation ID and exact argument count before delegating to the project-owned function.

Responses use `vhs.module-result.v1`, defined in `language-fabric/v1/module-result.schema.json`. A successful result contains `ok:true` and `result`; an error contains `ok:false` and a stable `error.code`, bounded message and retryability flag. The native provider dispatch validates both envelope schema identifiers, requires a non-empty request ID, checks exact request/result ID correlation, rejects duplicate top-level envelope fields and enforces the success/error result shape. A mismatched or malformed response fails closed and invokes the host cancellation hook.

## Local framed transport

The C17 transport is implemented in:

- `modules/polyglot/include/reaper/provider_transport.h`
- `modules/polyglot/src/provider_transport.c`

Each frame is a four-byte unsigned big-endian payload length followed by UTF-8 JSON bytes. The transport has no heap allocation, caps frames at 1 MiB, supports partial non-blocking reads/writes, waits through a host readiness callback, checks an absolute monotonic deadline, observes cancellation and calls the host cancel hook on failure. `reaper_polyglot_provider_dispatch_v1` is compatible with the existing `ReaperPolyglotDispatchV1` callback signature.

The OS host still owns process launch, pipe/socket handles, process teardown and enforcement of CPU, memory and I/O limits. The host's wait callback must return on readiness, cancellation or at/before the deadline. A C callback cannot safely pre-empt an arbitrary blocking provider by itself. This is a bounded framing and dispatch layer, not a completed OS sandbox or a claim that asynchronous IPC, shared memory or parallel streams are already available.

## Central policy

Reaper's existing `ReaperPolyglotRegistryV1` remains authoritative for exact provider/runtime lookup, sealed registry, ABI validation, JSON-object validation, request/response byte limits, capabilities, memory/step/wall-time ceilings, adapter verification and host authorization. The new transport adds frame bounds and monotonic deadline handling. Provider-specific argument arity is declared in each adapter contract; domain validators remain owned by the project.

Unknown providers and operations fail closed. `inspect` and `validate` are the default safe surfaces. `process.spawn`, filesystem writes, audio rendering and other side effects require explicit host-granted capabilities; Builder-UPT's build and package operations additionally require a confirmation argument.

## Multi-repository scenarios

Two dry-run scenarios are included:

- `providers/scenarios/game-engine-release-preflight.v1.json`: DAK + Pytyliki + HopeYouRise + VentuSample + OPlague + Builder-UPT + SAM.
- `providers/scenarios/offline-media-and-research-evidence-review.v1.json`: Noi + DIND + Potreby + Kaskad + Kungen + SAM.

They exercise cross-project dependencies and expected contract results. They are scenario fixtures, not native execution receipts. A local provider supervisor/registry loader must be installed in the target workspace before these fixtures can be run end-to-end.

## Qualification gate

An adapter stays `pending_native_execution` until the native Reaper runtime invokes every exposed operation in the provider's supported environment and records a correlated result receipt. Qualification also requires negative tests for invalid arguments, missing grants, resource excess, timeout and provider failure, plus a green repository CI run. Merely adding a manifest, compiling a C callback or passing a mock transport test never sets `qualified`.

## Verification

Configure and run the Reaper native suite:

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-polyglot-tests reaper-polyglot-provider-transport-tests --config Release
ctest --test-dir build -R 'native-polyglot-(runtime-bridge|provider-transport)-v1' --output-on-failure
```
