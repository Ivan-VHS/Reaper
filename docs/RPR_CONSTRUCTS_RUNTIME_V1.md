# Reaper Constructs Runtime v1

**Status:** implemented C17 runtime and intrinsic-catalogue routes; source-language parser/lowering integration remains a separate gated stage.  
**ABI:** `REAPER_CONSTRUCTS_RUNTIME_ABI == 1`  
**Ownership:** Reaper language/runtime.  
**Native implementation:** C17 in `src/constructs_runtime.c`.

## Purpose and boundary

The `rpr-15-new-constructs-200l.zip` proposal supplied 15 UI/DSL sketches. The files repeat the same panel stages, integer snapping, policy assertions and mount declarations; they do not provide 15 independently executable runtime implementations. Reaper therefore adopts their useful mechanisms as one bounded native runtime instead of copying the repeated scaffolding into the standard library.

Every function uses caller-owned state and storage. The runtime does not allocate implicitly, poll a clock, open devices, or acquire ambient host authority. Time values, buffers and capacities are provided explicitly. The intrinsic catalogue gives each construct a stable ID, signature, effect/capability contract, backend and lowering name.

**Important:** catalogue resolution creates a checked backend plan; it does not prove that the current `.rpr` source parser emits calls to these functions. The 15 constructs are available through the C17 runtime ABI and registered as native-runtime intrinsic routes. Direct source syntax, type-checking and automatic lowering are not claimed by this increment.

## Construct catalogue

| Construct | Runtime API | Behaviour and bounds |
|---|---|---|
| `latch_gate` | `reaper_latch_gate_init`, `reaper_latch_gate_step` | Edge-triggered threshold gate; explicit ticks and cooldown; stale time is rejected. |
| `weave_bus` | `reaper_weave_bus_init`, `reaper_weave_bus_try_send`, `reaper_weave_bus_try_receive` | Bounded allocation-free MPMC event queue using C17 atomics; capacity must be a power of two and at least 2. |
| `shard_ring` | `reaper_shard_ring_select` | Deterministic key-to-shard selection using modulo; zero shards are rejected. |
| `pulse_clock` | `reaper_pulse_clock_init`, `reaper_pulse_clock_advance` | Caller-driven fixed-step accumulator; caps catch-up work and reports dropped whole steps. No timer is read. |
| `lens_mask` | `reaper_lens_mask_intersect` | Overflow-checked integer rectangle clipping. |
| `vault_slot` | `reaper_vault_slot_init`, `reaper_vault_slot_save`, `reaper_vault_slot_restore` | Caller-owned bounded snapshot storage with generation and FNV-1a corruption check. FNV-1a detects accidental corruption; it is not a cryptographic integrity or authenticity mechanism. |
| `mesh_grid` | `reaper_mesh_grid_snap` | Two-dimensional integer grid snapping; ties round away from the origin; output is unchanged on failure. |
| `coil_queue` | `reaper_coil_queue_init`, `reaper_coil_queue_push`, `reaper_coil_queue_pop` | Fixed-capacity max-priority heap with FIFO ordering among equal priorities. Single-owner; not a concurrent queue. |
| `prism_token` | `reaper_prism_token_make`, `reaper_prism_token_validate` | Typed, range-checked colour/spacing/radius/opacity/duration tokens. Gradients are deliberately not represented. |
| `fork_guard` | `reaper_fork_guard_init`, `reaper_fork_guard_arrive` | Thread-safe, non-blocking reusable generation barrier; callers observe release/generation and decide when to proceed. |
| `drift_clamp` | `reaper_drift_clamp_i64` | Pure clamp to an explicit closed interval. |
| `tape_frame` | `reaper_tape_frame_init`, `reaper_tape_frame_record`, `reaper_tape_frame_rewind`, `reaper_tape_frame_read` | Caller-owned fixed-size frame ring with sequence numbers; overwrites the oldest frame when full. |
| `flux_bridge` | `reaper_flux_bridge_lower`, `reaper_flux_bridge_eval_i64` | Versioned bridge for a small checked scalar IR subset: add/subtract/multiply/floor-divide/return. Not a general HIR/MIR/LIR code generator. |
| `snap_ruler` | `reaper_snap_ruler_snap` | Overflow-checked one-dimensional snapping; ties round away from the origin. |
| `void_sink` | `reaper_void_sink_init`, `reaper_void_sink_accept` | Deterministic level threshold filter with saturating accepted/dropped counters. |

## Backend routing

The 15 entries are appended to the v1 `ReaperIntrinsicId` catalogue (IDs 52–66). Existing IDs 1–51 remain unchanged. Each entry resolves to `REAPER_INTRINSIC_BACKEND_RUNTIME`, `REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME`, and a stable `runtime.reaper_*_v1` lowering name. Stateful functions declare memory effects and the memory capability; the queue/barrier declare their concurrency effects/capabilities. Pure calculations do not request host capabilities.

These entries do not use `ReaperSystemHost`: they are in-process runtime mechanisms, not OS calls. `reaper_intrinsic_invoke_host` therefore remains reserved for entries with a real SystemHost operation.

## Error and mutation rules

- Null pointers, invalid enum values, zero capacities/steps and invalid ranges return an explicit status.
- Full/empty queues are reported; no dynamic growth is attempted.
- Checked arithmetic and capacity validation happen before state is committed where possible.
- Snapshot restore verifies capacity and checksum before writing destination bytes.
- The MPMC queue and barrier use atomics; other stateful structures are single-owner unless documented otherwise.
- The bridge preserves Reaper's floor-division semantics and leaves result storage unchanged on failure.

## Verification

`tests/test_constructs_runtime.c` contains 15 focused groups covering normal, empty/full, invalid, overflow, stale-generation, corruption, replay and deterministic behaviour. `tests/test_intrinsics.c` verifies that each new intrinsic resolves to its matching native runtime route and rejects missing effects/capabilities.

## Follow-up gate: `.rpr` syntax and lowering

A future compiler increment may expose selected APIs as first-class `.rpr` calls. It must add grammar/type/effect rules, typed IR nodes, backend lowering and end-to-end differential fixtures together. Until then, the C ABI and intrinsic-catalogue metadata are the supported integration surface; no pseudo-keywords or uncompiled declarations are added to the standard library.