# HopeYouRise Reaper-native runtime v3

**Canonical language:** Reaper `.rpr`  
**Native world owner:** HYR C17 runtime  
**Native conformance layer:** Zig 0.17.1  
**Task:** `2027-01-01-hyr-reaper-runtime-expansion-v2`

## Responsibility split

Reaper owns deterministic domain policy, command admission, graph validation, asset dependency ordering, AI decisions, input normalization, transform hierarchy, event ordering and replay-window policy. HYR C17 owns the authoritative mutable world, fixed-tick execution, collision resolution, renderer and native resource storage. Zig adds independent numerical/geometry conformance and may later implement narrow C ABI helpers. Duck owns host services and OS/device integration. VentuSample owns authored/generated audio assets and offline DSP; game-runtime playback remains a separately selected HYR provider.

Reaper modules are not a duplicate world runtime. They produce validated policy results and versioned commands that the native owner must validate again before mutation.

## Runtime modules

| Module | Responsibility | Bounded behavior |
|---|---|---|
| `world_runtime.rpr` | World descriptors, generation handles, create/destroy policy, command admission | 65,536 slots; generation rollover rejected |
| `spatial_partition.rpr` | Half-open AABB queries, negative floor cell mapping, stable candidate pairs | 4,096 cells per bounds; explicit pair capacity |
| `animation_graph.rpr` | State graphs, transition priorities, rational clip rates | 4,096 states; 16,384 transitions |
| `rollback_timeline.rpr` | Per-player input ordering, snapshot envelope, late-input disposition and replay plan | 16 players; 240 ticks; 64 MiB state envelope |
| `asset_catalog.rpr` | Digest/path validation, asset DAG and package budgets | 4,096 assets; dependency cycles rejected |
| `particle_runtime.rpr` | Fixed-step particle emission, deterministic seed progression and expiry | 65,536 particles; bounded emitter batches |
| `frame_graph.rpr` | Render resource declarations, producer/read hazards and pass ordering | 4,096 resources; 1,024 passes; cycles rejected |
| `ai_behavior.rpr` | Integer utility scoring and action eligibility | 256 actions; 65,536 decision work units |
| `input_router.rpr` | Dead-zone normalization, 9-way directions, focus suppression and motion buffer | 16 players; 16 buffered input events |
| `deterministic_rng.rpr` | Park–Miller deterministic streams, per-domain derivation and rejection-sampled bounded integers | 31-bit modulus; 16 rejection attempts; not cryptography |
| `transform_hierarchy.rpr` | Parent-before-child 2D affine matrix composition in Q16.16 | 4,096 nodes; cycles and overflow rejected |
| `navigation_graph.rpr` | Stable Dijkstra path selection over declared weighted links | 256 nodes; 64 edges per node; explicit work budget |
| `event_bus.rpr` | Immutable event envelopes and tick/priority/sequence dispatch order | 16,384 events; 64 payload items per event |
| `scene_streaming.rpr` | Chunk lifecycle, dependency-resident admission and unpinned LRU eviction choice | 4,096 chunks; explicit byte budget |
| `material_pipeline.rpr` | PBR material descriptors, texture references and alpha-sort class | 8,192 materials; bounded Q16.16 channels |

These are deterministic policy and validation modules. They do not claim GPU execution, filesystem streaming, physical device polling or host navigation providers.

## Integration and verification

`hyr/backend/hope_you_rise.rpr` imports the full module set and exposes `hyr_policy_runtime_valid()`. It returns true only when all module contract fixtures pass. The fighter/combat package remains the gameplay-domain consumer; Reaper does not mint native physics/contact receipts.

The Reaper regression pack `tests/hope_you_rise_runtime_v2.rpr` covers lifecycle reuse, spatial pairs, rational animation, rollback admission, asset cycles, particles, frame-graph cycles, AI scoring, focus-safe input, independent RNG derivation, affine composition, Dijkstra, event ordering, streaming budgets and material rules.

Run:

```sh
python -m reaper --check tests/hope_you_rise_runtime_v2.rpr
python -m reaper tests/hope_you_rise_runtime_v2.rpr
python -m reaper --engine vm tests/hope_you_rise_runtime_v2.rpr
```

The dedicated GitHub Actions workflow runs source checks and both execution engines on the same commit. A source commit is not verified until both markers pass on the exact head SHA.

## Native C17 and Zig build

The HYR C17 target includes animation, collision, fixed-step physics, rollback, scene serialization, rendering techniques and texture import. Optional SDL2 host, PNG/JPEG/WebP codecs and Zig conformance are explicit CMake options. The two overlapping audio APIs remain separate targets.

```sh
zig fmt --check hyr/zig/src/hyr.zig
zig test hyr/zig/src/hyr.zig
cmake -S hyr -B build/hyr -DBUILD_TESTING=ON -DHYR_ENABLE_ZIG_CONFORMANCE=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Python is used only to run the existing Reaper reference interpreter and VM in Reaper's current toolchain CI. It is not a dependency of the standalone HopeYouRise release bundle; that bundle remains C17/Zig and excludes Python artifacts.
