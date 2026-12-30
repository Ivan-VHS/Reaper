# Carmack-era rendering and engine patterns v1

**Reaper contract:** reaper.carmack-rendering-catalog/v1  
**Owner:** Reaper policy catalogue; native rendering remains split across Seadlow and qualified backends  
**Status:** 35 Reaper-native reference records; one bounded C17 scanline-span primitive implemented

## Purpose and attribution

This catalogue translates the supplied 35-item engineering list into the currently implemented Reaper source grammar. It groups techniques associated with id Software and Carmack-era engine engineering; it does not claim that John Carmack individually invented or implemented every technique listed here.

The catalogue is deliberately honest about maturity. A record is a description and routing contract unless its status says otherwise. It does not install a GPU renderer, texture streamer, network stack, VR compositor, WAD/PK3 loader or engine runtime.

## Engine implementation

The offline C17 engine adoption is tracked separately in [HYR Carmack-era technique adoption v1](../hyr/docs/CARMACK_35_ENGINE_ADOPTION_V1.md). The Reaper module remains the policy/reference catalogue; HYR owns its standalone software-rendering and game-runtime mechanisms.

## Reaper source integration

The source of truth is backend/carmack_35_solutions.rpr. It uses export make, export craft, lists, when, each and the established function-call model. The module keyword, let, pipeline declarations and |> composition from the supplied sketch are not part of the implemented .rpr grammar and are therefore not used. The canonical composition operator remains ::.

The module exposes:

- carmack35_catalog() — all 35 stable records;
- carmack35_validate(rows) — shape, uniqueness, status and implementation-anchor validation;
- carmack35_find(rows, key) and profile/status filters;
- carmack35_chain_valid(rows, chain) — validates the supplied reference chain;
- carmack35_offline_chain_valid(rows, chain) — rejects network-only, VR-only and unsafe legacy stages;
- carmack35_reference_chain() — preserves the sequence from the supplied sketch;
- carmack35_offline_chain() — supplies a separate offline-capable subset.

## Ownership and maturity

| Area | Records | Reaper responsibility | Native/host boundary |
|---|---:|---|---|
| Visibility, rasterization and geometry | 01–08 | Policy, ordering, validated geometry intent | CPU renderer / GPU backend |
| Materials and lighting | 09–10, 18 | Material and render-state descriptions | Shader compiler, GPU and depth/stencil execution |
| Math, optimization and simulation | 11–16 | Numeric and deterministic-state contracts | Target-specific implementation and profiling |
| Resources | 17, 29 | Resource identity, manifests and lifetime policy | Asset decoder, page streaming and storage provider |
| Networking | 19–24 | Optional game policy only | Explicit network host and server authority |
| Code quality and engineering | 25–30, 33–35 | Language, diagnostics, invariants and workflow policy | Compiler, build and project governance |
| VR | 31–32 | Optional presentation intent | Qualified VR runtime, pose provider and compositor |

### Implemented native primitive: C35-07

reaper_seadlow_triangle_spans converts one triangle into a bounded sequence of horizontal spans. It samples pixel centers at (x + 0.5, y + 0.5), applies a top-inclusive/bottom-exclusive edge rule, clips to the target dimensions, uses deterministic Q16.16 intersection arithmetic, and emits half-open spans [x_begin, x_end).

The function is allocation-free, supports dimensions up to 32768, rejects out-of-range coordinates, and reports the required output capacity without partially writing on failure. It is a scanline rasterization primitive only; it does not perform texture mapping, depth testing, material shading, blending or presentation.

### Explicit exclusions

- C35-14 — self-modifying assembly: retained for historical context and marked legacy-do-not-adopt. New code must preserve W^X and prefer immutable generated code or explicit dispatch.
- C35-19 through C35-24 — networking: marked networked-only. These are not to be enabled in an offline-only game.
- C35-31 and C35-32 — VR: marked vr-only; they need a real VR compositor and device pose provider.
- C35-11 — reciprocal square root: catalogue-only. The bit-hack is approximate and must be benchmarked and error-bounded before use.
- C35-13 — loop unrolling: catalogue-only. It is a measured optimization, not a universal speedup.
- C35-33 — latency budget: target-specific; 16 ms is not a universal frame deadline.

## Verification

- Reaper policy source: python -m unittest tests.test_carmack_35_solutions -v checks the tree-walk and bytecode VM, record count, unique IDs, profile separation, stage validation and offline exclusions.
- Native span kernel: reaper-seadlow-span-tests checks deterministic output, reversed winding, clipping, empty/degenerate triangles, insufficient capacity and invalid input.

Passing these tests qualifies only the tested catalogue and span primitive. It does not qualify the other catalogue entries as implemented renderer capabilities.
