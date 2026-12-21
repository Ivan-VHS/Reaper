# NEXT-10 — Reaper Unified Sprite Forge v1

**Task:** `reaper-unified-sprite-forge-v1`  
**Repository:** `Ivan-VHS/Reaper`  
**Working branch:** `feat/unified-sprite-forge-v1`  
**Outcome:** deterministic, bounded shared-style sprite normalization with Reaper request policy and the existing game-engine asset assignment contract.

## Known / Inferred / Unknown

### Known
- The existing game command contract already admits `sprite.set` with `[asset_id, tint_argb, layer]`.
- Reaper owns game-domain policy and orchestration; DAK/host owns actual game-runtime and presentation mechanisms.
- The repository declares C17 and requires a native implementation anchor for executable-code work.
- No codec-independent decoded-RGBA image normalization API was present in the inspected game-policy slice.

### Inferred
- A shared palette plus bounded resize/fit controls is a useful deterministic first step toward a cohesive sprite library.
- A host-side decoder and texture registrar are required to turn files into assets accepted by `sprite.set`.

### Unknown
- Which concrete DAK renderer/asset-host ABI will consume the new RGBA buffers.
- Whether a future art-direction model will be available to perform semantic redraw rather than palette and layout harmonization.
- Cross-platform runtime performance and visual fidelity on real game assets.

## Forecast horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect Reaper game contracts and ownership | Read game policy, Game Forge, language profile and CMake entry points | Existing renderer may be absent; keep renderer out of scope | High | Verified |
| 2 | Freeze sprite request and pixel-buffer contracts | Public C API, RPR request shape and JSON schema agree on limits and formats | Host image representations may vary; normalize to decoded RGBA8 | High | In progress |
| 3 | Implement deterministic reference palette analysis | C17 library selects a stable palette from decoded reference images | Histogram quantization can lose subtle gradients; expose bounded strength | High | In progress |
| 4 | Implement common-canvas transform and style application | Contain/cover, nearest/bilinear, alpha preservation and bounded allocation tested | Resampling edge cases; add boundary fixtures | Medium | Predicted |
| 5 | Add native build target and focused C tests | CMake build and native test pass with repository warnings enabled | Compiler-specific warning failures; fix without relaxing warnings | High | In progress |
| 6 | Add Reaper policy and tree-walk/VM conformance | Request validation and sprite.set command construction match both interpreters | Runtime grammar limits; stay within established .rpr forms | Medium | In progress |
| 7 | Validate malformed input, determinism and batch atomicity | Negative, limit, alias and replay tests pass | Partially overlapping host buffers need explicit ownership contract | Medium | Predicted |
| 8 | Wire a real image decoder and asset registrar | Host adapter feeds decoded buffers and publishes registered asset IDs | No renderer/host source identified yet; hand off to DAK when ABI is known | Low | Blocked |
| 9 | Connect runtime rendering / atlas / animation UI | Qualified host ABI and rendering evidence demonstrate visible sprites in a running game | Beyond current Reaper policy slice; do not claim this commit provides it | Low | Blocked |
| 10 | Review PR, run focused suite and record exact evidence | Review full diff, run CMake/CTest and Reaper conformance, open reviewable PR | CI or external host integration may remain pending | High | Predicted |

## Execution notes

- The first increment keeps existing `sprite.set` payload and command schema unchanged.
- The processing library accepts decoded straight-alpha RGBA8 only; it does not perform file decoding or GPU work.
- No neural semantic redraw or full engine integration is claimed.
- Update this horizon after build/test results and before delivery; only evidence-backed stages may be marked Verified.
