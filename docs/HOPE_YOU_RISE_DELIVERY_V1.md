# HopeYouRise Delivery, Procedural and Replay Contracts v1

**Owner:** Reaper / HopeYouRise  
**Contract family:** `hope-you-rise.* / v1`  
**Status:** source-level validation contracts and Tree-walk/VM fixtures; native package cooking, executable launchers, persistent replay files and platform store integration are future provider work.

## Scope

This increment complements the original graphics and pipeline contracts with the production-facing descriptions needed for compact releases:

- platform/architecture/API target descriptors for browser WebAssembly and native desktop/mobile;
- explicit offline-only build policy and byte budgets;
- optional feature packs with dependency closure and measured package size;
- release bundle manifests that account for runtime, assets and selected packs;
- deterministic world-generation seeds pinned to generator and rules revisions;
- bounded deterministic pseudo-random progression for procedural generation;
- compact replay headers and contiguous input records ordered by simulation tick.

The module validates intent. It does not invoke compilers, linkers, asset encoders, file systems, network services, payment processors, analytics endpoints or operating-system launch APIs.

## Target and release manifest

A target descriptor fixes platform, CPU architecture, graphics API, artifact kind, offline policy and package-size limit. The v1 browser profile uses `wasm32` with WebGPU or WebGL 2; desktop/mobile profiles are native binaries. The descriptor does not imply that WebGPU is present on every browser or device; actual feature queries and fallback selection belong to the qualified provider.

The release bundle records:
- a stable build ID and source revision;
- target descriptor;
- all known feature-pack descriptors and the selected subset;
- runtime bytes, cooked asset bytes and their content digest;
- total byte size and build digest;
- offline/local-only policy and stripped-release symbol policy.

The validator requires `total = runtime + assets + selected feature packs`, checks the target and external budgets, and rejects a release that introduces a hidden network runtime. The size budget is caller-supplied; no fixed “few megabytes” promise is made until a real sample game is measured on each target.

## Optional feature packs

A feature pack describes its ID, kind, dependencies, packaged byte size, content digest and link policy (`static`, `dynamic` or `data`). The selected set must:
- contain only declared packs;
- contain no duplicate IDs;
- include every dependency of every selected pack;
- remain within the selected-pack budget.

A 2D game can select only the base runtime and sprite-related codecs. Gaussian Splatting, neural visual passes, editor tools and other expensive features remain outside the player package until requested by the project. The contract describes dependency closure; the linker/packager must still prove dead-code elimination, strip unreferenced assets and report actual file sizes.

## Procedural world generation

A world seed record pins a 32-bit seed, generator revision and rules digest. `hyrd_lcg_next` exposes a deterministic LCG step as a pure tagged result. Given the same seed, generator revision, rule digest, call order and bounds, a procedural recipe can reproduce the same logical draws.

This generator is intentionally simple and portable. It is not cryptographic, is not suitable for secrets, anti-cheat trust or security tokens, and modulo reduction can have statistical bias for bounds that do not divide (2^{32}). Higher-quality game RNG algorithms can be added behind a separate versioned profile without changing the replay envelope.

## Deterministic replay envelope

The replay header binds the journal to:
- simulation world generation;
- game build digest and simulation revision;
- fixed tick rate and procedural seed;
- initial state digest, expected record count and final state digest.

Each input record contains a contiguous sequence number, non-decreasing simulation tick, event kind, input code, signed value and event digest. The validator rejects gaps, duplicates, tick regressions, unsupported event kinds, invalid integer widths, count mismatches and replay streams exceeding a caller-defined tick span.

The replay envelope describes authoritative input/state provenance. It does not claim that all render effects are deterministic. GPU timing, presentation scheduling, neural denoising/upscaling and other best-effort visual passes remain outside gameplay-state replay unless a provider explicitly qualifies repeatable output. DAK continues to own the live simulation and its native rollback/replay ring; HopeYouRise validates portable replay metadata and later consumes a versioned simulation snapshot.

## Optional platform integrations

The same module validates optional adapter descriptors for analytics, crash reports and payments. There is no mandatory SDK dependency in the player bundle.

- Analytics must be consent-gated and restricted to anonymous aggregate records.
- Crash reports must be consent-gated and restricted to diagnostic summaries.
- Payments must be explicitly user-initiated and carry transaction tokens, not raw payment credentials.
- A disabled integration cannot retain an outbound queue.
- Queue capacity and retention are caller-bounded in the descriptor.

These are admission rules only. A real platform adapter must still implement user consent, platform policy, secure token handling, idempotency, refunds/receipt validation and deletion/retention controls. The engine does not store card data or silently transmit telemetry.

## Verification

Run the focused HopeYouRise suites:

```sh
python -m unittest \
  tests.test_streaming_runtime \
  tests.test_hope_you_rise \
  tests.test_hope_you_rise_pipeline \
  tests.test_hope_you_rise_delivery -v
```

The new delivery suite executes the same Reaper source on Tree-walk and VM. It covers valid/invalid targets, feature dependency closure, byte budgets, offline release policy, deterministic RNG output, replay sequence continuity and tick-span bounds.

## Next implementation gates

1. A native package cooker that produces a real minimal sample build and a machine-readable size report.
2. A shader artifact cache/provider that records compiler/driver identity and atomically promotes only validated pipelines.
3. A CPU/reference renderer and deterministic render-packet hash fixtures.
4. A DAK-to-HopeYouRise snapshot adapter and a native provider using host-issued capabilities.
5. A persistent replay writer/reader with checksummed checkpoints and failure recovery.
6. Platform packaging adapters and opt-in, consent-gated monetization/analytics integrations with no mandatory heavyweight SDK.

A manifest, seed or replay policy is not promoted to an implemented runtime effect without source, tests and target evidence.
