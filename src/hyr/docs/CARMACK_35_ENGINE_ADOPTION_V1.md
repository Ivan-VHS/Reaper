# HYR Carmack-era technique adoption v1

**Engine:** HYR / HopeYouRise Engine  
**Implementation language:** C17  
**Contract:** `hyr.carmack-techniques/v1`  
**Runtime profile:** bounded, standalone, offline 2D  
**Public API:** `hyr/include/hyr/techniques.h`  
**Implementation:** `hyr/src/techniques.c`

## Engineering decision

The 35 techniques are not copied into a generic "engine" switch statement. Each item is adapted to the existing HYR ownership model and receives one of five outcomes: a working software-renderer/game-runtime primitive, a bounded descriptor/policy, a host/backend boundary, a deliberately disabled feature, or an engineering practice.

HYR remains a standalone C17 library with caller-owned buffers and no implicit I/O, network access, threads, heap allocation or device access in the new technique pack. Reaper remains the owner of higher-level game policy. The new APIs live under `hyr/techniques.h`; they do not require an application to load an editor or a GPU provider.

## All 35 decisions

| # | Technique | HYR adaptation | Status / boundary |
|---:|---|---|---|
| 01 | Adaptive tile refresh | `HyrDirtyTiles` tracks dirty tiles in a fixed bitset; clipped rectangles mark tiles and deterministic pop returns tile bounds. | **Implemented** |
| 02 | 2.5D ray casting | Bounded Q16.16 grid DDA returns hit cell, material, side, step count and distance. | **Implemented** for grid maps; not arbitrary polygonal 3D |
| 03 | BSP trees | Caller-owned BSP nodes are traversed front-to-back from the camera side; invalid child references, cycles and duplicate traversal are rejected. | **Implemented** traversal; caller supplies the tree |
| 04 | Visplanes | Compatible plane spans are sorted and merged by plane ID and scanline, with output-capacity preflight. | **Implemented** span preparation; no Doom-compatible sector/plane renderer |
| 05 | PVS bitsets | Bounded bitset transitive closure creates a conservative cluster visibility matrix. | **Implemented**; caller supplies conservative adjacency data |
| 06 | Surface caching | Fixed-capacity generation-aware LRU cache stores caller-owned surface/resource indices. | **Implemented** cache policy; decoding and pixel ownership remain external |
| 07 | Span buffering | Triangle scan conversion emits clipped half-open spans with pixel-center sampling and deterministic Q16.16 intersections. | **Implemented** CPU raster primitive |
| 08 | Bezier patches | Cubic Bezier curves are tessellated using fixed-point de Casteljau interpolation. | **Implemented** curve primitive; full patch grids and crack-free edge stitching remain future work |
| 09 | Shader scripts | Material pass descriptors validate pipeline identity, resource generation, stage order, blend mode and flags. | **Descriptor only**; no shader compiler or GPU execution |
| 10 | Stencil shadows / z-fail | Kept at the qualified graphics-host boundary. | **Host/backend only**; HYR software surfaces have no stencil/depth attachment |
| 11 | Fast inverse square root | Uses a checked integer Q16.16 square-root/reciprocal-square-root path rather than the historical IEEE bit-hack. | **Implemented** deterministic numeric helper; not a claim that it beats hardware sqrt |
| 12 | Fixed-point math | Checked Q16.16 add, multiply, divide and square root preserve overflow/error reporting. | **Implemented** |
| 13 | Unrolled draw loops | Span fill uses a four-pixel lane followed by a scalar tail. | **Implemented**; target-specific performance still needs benchmarking |
| 14 | Self-modifying assembly | Runtime code patching is prohibited; code remains immutable. | **Disabled** for W^X and platform-integrity reasons |
| 15 | Trigonometric lookup tables | Compact quarter-wave Q16.16 sine table with symmetry and linear interpolation for 16-bit turns. | **Implemented**; bounded interpolation error, not a general high-precision math library |
| 16 | Deterministic game state | Existing integer fixed-step simulation and canonical field-by-field FNV-1a state hash remain authoritative. | **Existing core**; render-only interpolation never changes simulation state |
| 17 | MegaTexture / virtual texturing | The resource LRU is generation-aware and can represent virtual-page residency without owning payload bytes. | **Adapted** page-cache policy; texture paging, decode, I/O and GPU upload remain providers |
| 18 | Unified per-pixel lighting | Additive saturating 16-bit 2D lightmap accumulation with deterministic radial falloff. | **Adapted** to 2D software rendering; not a 3D PBR/clustered-lighting pipeline |
| 19 | Client-side prediction | No client, server or transport is present in the offline profile. | **Disabled offline** |
| 20 | Delta compression | No remote snapshot transport is present. | **Disabled offline** |
| 21 | UDP unreliable channel | HYR performs no socket operations and exposes no transport dependency. | **Disabled offline** |
| 22 | Snapshot interpolation | No remote actor snapshots exist; local simulation remains fixed-step. | **Disabled offline** |
| 23 | Server authority | No server role exists; local state is not mislabeled as server-authoritative. | **Disabled offline** |
| 24 | Master server browser | Remote server discovery is outside the runtime. | **Disabled offline** |
| 25 | Pure functional slices | New algorithms take explicit inputs and caller-owned outputs; no mutable process-global state is introduced. | **Applied as code invariant** |
| 26 | Inlined linear code | Hot loops remain direct where the data path is simple; helpers remain where they define a contract or prevent duplication. | **Applied as code policy**; compiler inlining is not promised |
| 27 | Strict static analysis | New C17 technique source is built with the repository warning set and warnings-as-errors. | **Build gate added** |
| 28 | Assert invariants | Public functions validate nulls, dimensions, generations, ranges, graph topology, output capacity and overflow. | **Implemented** fail-closed validation |
| 29 | Data-driven assets | Versionable asset descriptors validate ID, generation, kind, dimensions, format and byte budget. | **Implemented** descriptor admission; no file loader or package decoder |
| 30 | Open-source legacy | The standalone source, public C API, CMake target and reproducible tests are part of the repository. | **Repository practice**; upstream code/assets are not copied |
| 31 | Asynchronous timewarp | Requires a VR compositor and late pose provider, neither of which exists in the offline 2D runtime. | **Not applicable** |
| 32 | Single-pass stereo | Requires a stereo display and per-eye submission backend. | **Not applicable** |
| 33 | Latency-first budget | Caller-supplied frame durations are accumulated into total/max/over-budget counters. HYR does not read a wall clock. | **Implemented** measurement contract |
| 34 | Fast tools iteration | Standalone HYR CMake build gains a dedicated regression executable and CTest entry. | **Implemented** build/test integration |
| 35 | Pragmatic engineering | Frame budget evidence and explicit bounded algorithms provide a basis for later workload benchmarks. | **Applied**; no performance victory is claimed without a target benchmark |

The authoritative machine-readable-in-code catalogue is `hyr_technique_catalog()`. `hyr_technique_allowed_offline()` rejects unsafe self-modifying code, GPU-only stencil shadows without a backend, networking and VR-only stages.

## Public API groups

- **Visibility and draw preparation:** `hyr_dirty_tiles_*`, `hyr_raycast_grid`, `hyr_bsp_front_to_back`, `hyr_visplane_merge`, `hyr_pvs_*`, `hyr_triangle_spans`.
- **Resource and material policy:** `hyr_resource_cache_*`, `hyr_material_script_validate`, `hyr_asset_descriptor_validate`.
- **Geometry and lighting:** `hyr_bezier_cubic`, `hyr_lightmap_accumulate`, `hyr_fill_spans`.
- **Deterministic math and measurement:** `hyr_q16_*`, `hyr_sincos_turn`, `hyr_frame_budget_*`.
- **Capability policy:** `hyr_technique_catalog`, `hyr_technique_allowed_offline`.

All buffers are supplied by the caller. Algorithms use explicit upper bounds. The cache stores resource indices, not pointers into memory it does not own. The new code does not load assets, issue device commands or enable an effect simply because a descriptor mentions it.

## Verification

Run the standalone engine suite from the repository root:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

The new `hyr-carmack-techniques` test covers catalogue identity and offline gating; dirty-tile deduplication; DDA ray hits; BSP order/cycle rejection; visplane merging; PVS transitive closure; resource-generation caching; triangle spans and fill; Bezier endpoints; material descriptor rejection; fixed-point math and trig; 2D light accumulation; asset bounds; and frame budget counters.

Passing the C suite qualifies these CPU algorithms and validation policies only. It does not qualify shader compilation, GPU presentation, stencil shadows, asset decoding/streaming, network transport or VR.
