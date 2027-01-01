#ifndef REAPER_CONSTRUCTS_RUNTIME_H
#define REAPER_CONSTRUCTS_RUNTIME_H

/*
 * Reaper Constructs Runtime ABI v1.
 *
 * These are bounded, caller-owned runtime building blocks extracted from the
 * 15-construct UI/DSL proposal. They do not allocate memory implicitly and
 * do not read clocks, devices or host state. All time and storage are supplied
 * explicitly by the caller.
 */

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_CONSTRUCTS_RUNTIME_ABI 1U
#define REAPER_CONSTRUCTS_MAX_CAPACITY 1048576U

typedef enum ReaperConstructStatus {
    REAPER_CONSTRUCT_OK = 0,
    REAPER_CONSTRUCT_INVALID_ARGUMENT = 1,
    REAPER_CONSTRUCT_OUT_OF_RANGE = 2,
    REAPER_CONSTRUCT_FULL = 3,
    REAPER_CONSTRUCT_EMPTY = 4,
    REAPER_CONSTRUCT_STALE_GENERATION = 5,
    REAPER_CONSTRUCT_CORRUPT = 6,
    REAPER_CONSTRUCT_OVERFLOW = 7,
    REAPER_CONSTRUCT_VERSION_MISMATCH = 8
} ReaperConstructStatus;

/* 01 — Latch gate: edge-triggered threshold gate with an explicit cooldown. */
typedef struct ReaperLatchGate {
    uint64_t threshold;
    uint64_t cooldown_ticks;
    uint64_t last_fire_tick;
    uint8_t active;
    uint8_t has_fired;
    uint8_t reserved[6];
} ReaperLatchGate;

void reaper_latch_gate_init(ReaperLatchGate *gate, uint64_t threshold,
                            uint64_t cooldown_ticks);
ReaperConstructStatus reaper_latch_gate_step(ReaperLatchGate *gate,
                                               uint64_t value,
                                               uint64_t tick,
                                               int *out_fired);

/* 02 — Weave bus: bounded, allocation-free MPMC event queue. */
typedef struct ReaperWeaveEvent {
    uint64_t sequence; /* Assigned by the queue on successful publication. */
    uint64_t value;
    uint32_t kind;
    uint32_t flags;
} ReaperWeaveEvent;

typedef struct ReaperWeaveSlot {
    atomic_size_t sequence;
    ReaperWeaveEvent event;
} ReaperWeaveSlot;

typedef struct ReaperWeaveBus {
    ReaperWeaveSlot *slots;
    size_t capacity;
    atomic_size_t enqueue_position;
    atomic_size_t dequeue_position;
} ReaperWeaveBus;

ReaperConstructStatus reaper_weave_bus_init(ReaperWeaveBus *bus,
                                             ReaperWeaveSlot *storage,
                                             size_t capacity);
ReaperConstructStatus reaper_weave_bus_try_send(ReaperWeaveBus *bus,
                                                  const ReaperWeaveEvent *event);
ReaperConstructStatus reaper_weave_bus_try_receive(ReaperWeaveBus *bus,
                                                     ReaperWeaveEvent *out_event);

/* 03 — Shard ring: stable, deterministic key-to-shard assignment. */
ReaperConstructStatus reaper_shard_ring_select(uint32_t shard_count,
                                                uint64_t key,
                                                uint32_t *out_shard);

/* 04 — Pulse clock: caller-driven fixed-step accumulator, no hidden timer. */
typedef struct ReaperPulseClock {
    uint64_t fixed_step_ns;
    uint64_t accumulator_ns;
    uint64_t total_steps;
    uint64_t dropped_steps;
    uint32_t max_steps_per_advance;
} ReaperPulseClock;

ReaperConstructStatus reaper_pulse_clock_init(ReaperPulseClock *clock,
                                                uint64_t fixed_step_ns,
                                                uint32_t max_steps_per_advance);
ReaperConstructStatus reaper_pulse_clock_advance(ReaperPulseClock *clock,
                                                   uint64_t elapsed_ns,
                                                   uint32_t *out_steps,
                                                   uint64_t *out_dropped_steps);

/* 05 — Lens mask: integer rectangle intersection. */
typedef struct ReaperRectI64 {
    int64_t x;
    int64_t y;
    int64_t width;
    int64_t height;
} ReaperRectI64;

ReaperConstructStatus reaper_lens_mask_intersect(const ReaperRectI64 *source,
                                                    const ReaperRectI64 *clip,
                                                    ReaperRectI64 *out_rect);

/* 06 — Vault slot: caller-owned snapshot buffer with corruption detection. */
typedef struct ReaperVaultSlot {
    uint8_t *storage;
    size_t capacity;
    size_t length;
    uint64_t generation;
    uint64_t checksum;
} ReaperVaultSlot;

ReaperConstructStatus reaper_vault_slot_init(ReaperVaultSlot *slot,
                                               uint8_t *storage,
                                               size_t capacity);
ReaperConstructStatus reaper_vault_slot_save(ReaperVaultSlot *slot,
                                               const void *source,
                                               size_t length,
                                               uint64_t *out_generation);
ReaperConstructStatus reaper_vault_slot_restore(const ReaperVaultSlot *slot,
                                                  void *destination,
                                                  size_t capacity,
                                                  size_t *out_length);

/* 07 — Mesh grid: two-dimensional nearest-grid snapping. */
typedef struct ReaperPointI32 {
    int32_t x;
    int32_t y;
} ReaperPointI32;

ReaperConstructStatus reaper_mesh_grid_snap(ReaperPointI32 point,
                                              ReaperPointI32 origin,
                                              uint32_t step,
                                              ReaperPointI32 *out_point);

/* 08 — Coil queue: fixed-capacity stable max-priority queue. */
typedef struct ReaperCoilItem {
    int32_t priority;
    uint32_t flags;
    uint64_t value;
    uint64_t order;
} ReaperCoilItem;

typedef struct ReaperCoilQueue {
    ReaperCoilItem *storage;
    size_t capacity;
    size_t count;
    uint64_t next_order;
} ReaperCoilQueue;

ReaperConstructStatus reaper_coil_queue_init(ReaperCoilQueue *queue,
                                               ReaperCoilItem *storage,
                                               size_t capacity);
ReaperConstructStatus reaper_coil_queue_push(ReaperCoilQueue *queue,
                                               int32_t priority,
                                               uint32_t flags,
                                               uint64_t value);
ReaperConstructStatus reaper_coil_queue_pop(ReaperCoilQueue *queue,
                                              ReaperCoilItem *out_item);

/* 09 — Prism token: bounded, typed theme token (gradients are not supported). */
typedef enum ReaperPrismTokenKind {
    REAPER_PRISM_COLOR_RGB = 1,
    REAPER_PRISM_SPACING_PX = 2,
    REAPER_PRISM_RADIUS_PX = 3,
    REAPER_PRISM_OPACITY_PERMILLE = 4,
    REAPER_PRISM_DURATION_MS = 5
} ReaperPrismTokenKind;

typedef struct ReaperPrismToken {
    uint32_t kind;
    uint32_t value;
} ReaperPrismToken;

ReaperConstructStatus reaper_prism_token_make(ReaperPrismTokenKind kind,
                                                 uint32_t value,
                                                 ReaperPrismToken *out_token);
ReaperConstructStatus reaper_prism_token_validate(const ReaperPrismToken *token);

/* 10 — Fork guard: reusable non-blocking generation barrier. */
typedef struct ReaperForkGuard {
    atomic_bool locked;
    uint32_t expected;
    uint32_t arrived;
    uint64_t generation;
} ReaperForkGuard;

ReaperConstructStatus reaper_fork_guard_init(ReaperForkGuard *guard,
                                               uint32_t participants);
ReaperConstructStatus reaper_fork_guard_arrive(ReaperForkGuard *guard,
                                                 uint64_t expected_generation,
                                                 int *out_released,
                                                 uint64_t *out_generation);

/* 11 — Drift clamp: clamp a scalar to an explicit closed interval. */
ReaperConstructStatus reaper_drift_clamp_i64(int64_t value,
                                               int64_t minimum,
                                               int64_t maximum,
                                               int64_t *out_value);

/* 12 — Tape frame: bounded fixed-size frame recorder/player. */
typedef struct ReaperTapeFrame {
    uint8_t *bytes;
    uint64_t *sequences;
    size_t capacity;
    size_t frame_size;
    size_t head;
    size_t count;
    size_t read_offset;
    uint64_t next_sequence;
} ReaperTapeFrame;

ReaperConstructStatus reaper_tape_frame_init(ReaperTapeFrame *tape,
                                               uint8_t *frame_storage,
                                               uint64_t *sequence_storage,
                                               size_t capacity,
                                               size_t frame_size);
ReaperConstructStatus reaper_tape_frame_record(ReaperTapeFrame *tape,
                                                  const void *frame,
                                                  uint64_t *out_sequence);
ReaperConstructStatus reaper_tape_frame_rewind(ReaperTapeFrame *tape);
ReaperConstructStatus reaper_tape_frame_read(ReaperTapeFrame *tape,
                                               void *destination,
                                               size_t capacity,
                                               uint64_t *out_sequence);

/* 13 — Flux bridge: validate and normalize a small typed IR-to-C17 operation set. */
typedef enum ReaperFluxOpcode {
    REAPER_FLUX_ADD_I64 = 1,
    REAPER_FLUX_SUB_I64 = 2,
    REAPER_FLUX_MUL_I64 = 3,
    REAPER_FLUX_DIV_I64 = 4,
    REAPER_FLUX_RETURN_I64 = 5
} ReaperFluxOpcode;

typedef struct ReaperFluxInstruction {
    uint32_t abi_version;
    uint32_t opcode;
    uint32_t destination_register;
    uint32_t left_register;
    uint32_t right_register;
    uint32_t operand_count;
} ReaperFluxInstruction;

typedef struct ReaperFluxC17Operation {
    uint32_t abi_version;
    uint32_t opcode;
    uint32_t destination_register;
    uint32_t left_register;
    uint32_t right_register;
} ReaperFluxC17Operation;

ReaperConstructStatus reaper_flux_bridge_lower(const ReaperFluxInstruction *source,
                                                 ReaperFluxC17Operation *out_operation);
ReaperConstructStatus reaper_flux_bridge_eval_i64(const ReaperFluxC17Operation *operation,
                                                    int64_t left,
                                                    int64_t right,
                                                    int64_t *out_value);

/* 14 — Snap ruler: one-dimensional nearest-step snapping, ties away from origin. */
ReaperConstructStatus reaper_snap_ruler_snap(int64_t value,
                                               int64_t origin,
                                               uint32_t step,
                                               int64_t *out_value);

/* 15 — Void sink: deterministic severity/noise filter with saturating counters. */
typedef struct ReaperVoidSink {
    uint8_t minimum_level;
    uint64_t accepted_count;
    uint64_t dropped_count;
} ReaperVoidSink;

ReaperConstructStatus reaper_void_sink_init(ReaperVoidSink *sink,
                                              uint8_t minimum_level);
ReaperConstructStatus reaper_void_sink_accept(ReaperVoidSink *sink,
                                                uint8_t level,
                                                int *out_accepted);

const char *reaper_construct_status_name(ReaperConstructStatus status);

#ifdef __cplusplus
}
#endif

#endif