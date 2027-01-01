# HopeYouRise runtime contract adoption — Reaper v1

**Owners:** Reaper language/runtime and policy contracts  
**Consumer:** HopeYouRise (HYR)  
**Status:** integration map; no new IDE or engine implementation is claimed here.

## Script runtime and developer tooling

Reaper remains the sole language-facing runtime and policy owner for HYR projects: parsing, semantic validation, script execution, effects, quotas, diagnostics, project metadata, LSP/DAP and Studio. HYR keeps its existing C17 runtime and native editor bridge. Do not embed a second script language or duplicate Reaper Studio inside the engine.

A script request is a policy-checked command, not a host capability. Runtime calls require explicit effect declarations and host-issued grants. The reference runtime/native backend parity gate remains required before a feature is labelled native-supported.

## Plugin ABI and reload

Reuse the existing IVHS Polyglot Native ABI v1 instead of creating a competing HYR plugin ABI.

HYR-specific plugin manifests should bind:
- ABI major/minor and descriptor size;
- engine interface/version range;
- target triple and platform ABI;
- required/provided capability IDs;
- module identity, build provenance and generation;
- initialization/shutdown callbacks and declared state migration support.

The current native module host loads trusted libraries in-process. It is not a sandbox. Never auto-load untrusted modules or claim isolation merely because a manifest validates.

Safe reload protocol:
1. Stop new dispatch to the old generation.
2. Reach a host-approved safe point and drain active calls/callbacks.
3. Snapshot only versioned, plugin-owned state through bounded callbacks.
4. Initialize and validate the candidate generation.
5. Migrate state and run compatibility checks.
6. Atomically publish the new generation; otherwise restore the last-known-good module.
7. Unload the old library only after references, callbacks and resources are quiescent.

A failed candidate must not strand the live engine in a half-swapped state.

## RHI and render graph contracts

Reaper owns API-neutral policy descriptors: resource identity, format/usage intent, pass dependencies, access mode, shader/material metadata and capability requirements. DAK owns device-specific validation and execution. A syntactically valid render graph does not prove that barriers, resource allocation, shader compilation or GPU submission exist.

## Online and multiplayer

Reuse Reaper Engine Online v1 for identity, lobby, matchmaking, secure transport, RPC and authoritative replication policy. HYR should expose versioned state snapshot, event and replay envelopes, not sockets, keys, auth tokens or matchmaking state. A host/provider must demonstrate verified transport and service integration before a deployment claims online multiplayer.

## Contract versioning and evidence

Any change in authority, sequence ordering, capability requirements, reload lifecycle, packet schema or resource lifetime is a breaking contract change and requires a new version plus positive, negative and boundary conformance cases. Policy fixtures prove policy behavior only; they do not prove a live host, GPU, online service or plugin sandbox.
