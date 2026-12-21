# HYR Engine v1 — Historical baseline

This document records the initial HYR runtime boundary. The current API and implementation are documented in [HYR Engine v2](HYR_ENGINE_V2.md).

## v1 baseline

The v1 standalone C17 runtime provided caller-owned world storage, generation-qualified entity handles, a bounded Q16.16 fixed-step simulation, layer-masked AABB candidate-pair enumeration, a software rectangle renderer and a field-by-field deterministic state hash.

## Superseded by v2

HYR v2 retains those features and adds:

- an immutable, host-owned ARGB8888 texture registry with generation-safe handles;
- a bounded 24/32-bit uncompressed BMP importer;
- textured sprite source rectangles, tinting and nearest-neighbour rasterization;
- all-or-nothing frame commit if a later fixed tick fails;
- texture identity in the canonical state hash schema v2.

See [HYR_ENGINE_V2.md](HYR_ENGINE_V2.md) for current ownership, API use, build instructions, tests and explicit unsupported capabilities.
