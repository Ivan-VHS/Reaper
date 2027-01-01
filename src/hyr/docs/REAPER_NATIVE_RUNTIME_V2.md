# HopeYouRise Reaper-native runtime v2

**Canonical language:** Reaper `.rpr`  
**Native world owner:** HYR C17 runtime  
**Native conformance layer:** Zig 0.17.1  
**Task:** `2027-01-01-hyr-reaper-runtime-expansion-v2`

## Responsibility split

Reaper owns deterministic domain policy, command admission, graph validation, asset dependency ordering, AI decision rules and replay-window policy. HYR C17 owns the authoritative mutable world, fixed-tick execution, collision resolution, renderer and native resource storage. Zig adds independent numerical/geometry conformance and may later implement narrow C ABI helpers. Duck owns host services and OS/device integration. VentuSample owns authored/generated audio assets and offline DSP; game-runtime playback remains a separately selected HYR provider.

The Reaper modules are not a duplicate world runtime. They produce validated policy results and versioned commands that the native owner must validate again before mutation.

## Runtime modules

| Module | Responsibility | Bounded behavior |
|---|---|---|
| `world_runtime.rpr` | World descriptors, generation handles, create/destroy policy, command admission | 65,536 slots; explicit generation rollover rejection |
| `spatial_partition.rpr` | Half-open AABB queries, negative floor cell mapping, stable candidate pairs | 4,096 cells per bounds; bounded pair output |
| `animation_graph.rpr` | State graphs, transition priorities, rational clip rates | 4,096 states; 16,384 transitions |
| `rollback_timeline.rpr` | Input sequence validation, snapshot envelope, late-input disposition and replay plan | 16 players; 240 ticks; 64 MiB state envelope |
| `asset_catalog.rpr` | Digest/path validation, asset DAG and package budgets | 4,096 assets; dependency cycles rejected |
| `particle_runtime.rpr` | Fixed-step particle emission, deterministic seed progression and expiry | 65,536 particles; bounded emitter batches |
| `frame_graph.rpr` | Render resource declarations, producer/read hazards and pass ordering | 4,096 resources; 1,024 passes; dependency cycles rejected |
| `ai_behavior.rpr` | Integer utility scoring and action eligibility | 256 actions; 65,536 decision work units |

## Integration

`hyr/backend/hope_you_rise.rpr` imports the module set and exposes `hyr_policy_runtime_valid()`. The adapter reports a valid policy contract only when every subsystem's contract fixture passes. The existing fighter/combat package remains the gameplay-domain consumer; it does not gain authority over native collision receipts.

## Verification

Run:

```sh
python -m reaper --check tests/hope_you_rise_runtime_v2.rpr
python -m reaper tests/hope_you_rise_runtime_v2.rpr
python -m reaper --engine vm tests/hope_you_rise_runtime_v2.rpr
```

The dedicated GitHub Actions workflow runs all three commands on pushes and pull requests that touch the Reaper runtime sources. A source commit is not considered verified until both reference and VM runs pass on the same head SHA.

## Native build gates

The HYR C17 target now includes animation, collision, fixed-step physics, rollback, scene serialization, rendering techniques and texture import in its target graph. Optional SDL2 host, PNG/JPEG/WebP codecs and Zig conformance are explicit CMake options. Two overlapping audio API families remain separate targets so a final application cannot accidentally link conflicting entry points.

Example:

```sh
cmake -S hyr -B build/hyr -DBUILD_TESTING=ON -DHYR_ENABLE_ZIG_CONFORMANCE=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Python is used here only to run the existing Reaper reference interpreter and VM in its current toolchain. It is not a dependency of the standalone HYR release bundle; that bundle remains C17/Zig and excludes Python artifacts.
