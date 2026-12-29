#ifdef NDEBUG
#undef NDEBUG
#endif
#include "reaper/constructs_runtime.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static void test_latch_gate_edges_and_cooldown(void) {
    ReaperLatchGate gate;
    int fired = -1;
    reaper_latch_gate_init(&gate, 10U, 3U);
    assert(reaper_latch_gate_step(&gate, 9U, 1U, &fired) == REAPER_CONSTRUCT_OK);
    assert(fired == 0);
    assert(reaper_latch_gate_step(&gate, 10U, 2U, &fired) == REAPER_CONSTRUCT_OK);
    assert(fired == 1);
    assert(reaper_latch_gate_step(&gate, 11U, 3U, &fired) == REAPER_CONSTRUCT_OK);
    assert(fired == 0);
    assert(reaper_latch_gate_step(&gate, 0U, 4U, &fired) == REAPER_CONSTRUCT_OK);
    assert(reaper_latch_gate_step(&gate, 10U, 4U, &fired) == REAPER_CONSTRUCT_OK);
    assert(fired == 0);
    assert(reaper_latch_gate_step(&gate, 0U, 5U, &fired) == REAPER_CONSTRUCT_OK);
    assert(reaper_latch_gate_step(&gate, 10U, 5U, &fired) == REAPER_CONSTRUCT_OK);
    assert(fired == 1);
    assert(reaper_latch_gate_step(&gate, 10U, 4U, &fired) == REAPER_CONSTRUCT_OK);
    assert(fired == 0);
    assert(reaper_latch_gate_step(&gate, 0U, 6U, &fired) == REAPER_CONSTRUCT_OK);
    assert(reaper_latch_gate_step(&gate, 10U, 4U, &fired) == REAPER_CONSTRUCT_STALE_GENERATION);
    assert(reaper_latch_gate_step(NULL, 0U, 0U, &fired) == REAPER_CONSTRUCT_INVALID_ARGUMENT);
}

static void test_weave_bus_capacity_and_wraparound(void) {
    ReaperWeaveBus bus;
    ReaperWeaveSlot slots[4];
    ReaperWeaveEvent event = { 99U, 100U, 1U, 0U };
    ReaperWeaveEvent received;
    size_t index;
    assert(reaper_weave_bus_init(&bus, slots, 4U) == REAPER_CONSTRUCT_OK);
    assert(reaper_weave_bus_try_receive(&bus, &received) == REAPER_CONSTRUCT_EMPTY);
    for (index = 0U; index < 4U; ++index) {
        event.value = (uint64_t)index;
        assert(reaper_weave_bus_try_send(&bus, &event) == REAPER_CONSTRUCT_OK);
    }
    assert(reaper_weave_bus_try_send(&bus, &event) == REAPER_CONSTRUCT_FULL);
    for (index = 0U; index < 4U; ++index) {
        assert(reaper_weave_bus_try_receive(&bus, &received) == REAPER_CONSTRUCT_OK);
        assert(received.value == (uint64_t)index);
        assert(received.sequence == (uint64_t)index);
    }
    event.value = 42U;
    assert(reaper_weave_bus_try_send(&bus, &event) == REAPER_CONSTRUCT_OK);
    assert(reaper_weave_bus_try_receive(&bus, &received) == REAPER_CONSTRUCT_OK);
    assert(received.value == 42U && received.sequence == 4U);
    event.kind = 0U;
    assert(reaper_weave_bus_try_send(&bus, &event) == REAPER_CONSTRUCT_INVALID_ARGUMENT);
    assert(reaper_weave_bus_init(&bus, slots, 3U) == REAPER_CONSTRUCT_INVALID_ARGUMENT);
}

static void test_shard_ring_is_stable(void) {
    uint32_t shard = UINT32_MAX;
    assert(reaper_shard_ring_select(7U, UINT64_C(123456), &shard) == REAPER_CONSTRUCT_OK);
    assert(shard == 4U);
    assert(reaper_shard_ring_select(7U, UINT64_C(123456), &shard) == REAPER_CONSTRUCT_OK);
    assert(shard == 4U);
    assert(reaper_shard_ring_select(0U, 1U, &shard) == REAPER_CONSTRUCT_INVALID_ARGUMENT);
}

static void test_pulse_clock_bounds_and_dropped_steps(void) {
    ReaperPulseClock clock;
    uint32_t steps = 99U;
    uint64_t dropped = 99U;
    assert(reaper_pulse_clock_init(&clock, 10U, 3U) == REAPER_CONSTRUCT_OK);
    assert(reaper_pulse_clock_advance(&clock, 9U, &steps, &dropped) == REAPER_CONSTRUCT_OK);
    assert(steps == 0U && dropped == 0U && clock.accumulator_ns == 9U);
    assert(reaper_pulse_clock_advance(&clock, 41U, &steps, &dropped) == REAPER_CONSTRUCT_OK);
    assert(steps == 3U && dropped == 2U);
    assert(clock.accumulator_ns == 0U && clock.total_steps == 3U && clock.dropped_steps == 2U);
    clock.accumulator_ns = UINT64_MAX - 5U;
    assert(reaper_pulse_clock_advance(&clock, 10U, &steps, &dropped) == REAPER_CONSTRUCT_OVERFLOW);
    assert(clock.total_steps == 3U && clock.dropped_steps == 2U);
    assert(clock.accumulator_ns == UINT64_MAX - 5U);
    assert(reaper_pulse_clock_init(&clock, 0U, 1U) == REAPER_CONSTRUCT_INVALID_ARGUMENT);
}

static void test_lens_mask_intersection_and_overflow(void) {
    ReaperRectI64 source = { -5, 4, 20, 10 };
    ReaperRectI64 clip = { 0, 0, 8, 8 };
    ReaperRectI64 result = { 77, 77, 77, 77 };
    assert(reaper_lens_mask_intersect(&source, &clip, &result) == REAPER_CONSTRUCT_OK);
    assert(result.x == 0 && result.y == 4 && result.width == 8 && result.height == 4);
    clip.x = 100;
    assert(reaper_lens_mask_intersect(&source, &clip, &result) == REAPER_CONSTRUCT_OK);
    assert(result.width == 0 && result.height == 4);
    source.x = INT64_MAX - 1;
    source.width = 8;
    assert(reaper_lens_mask_intersect(&source, &clip, &result) == REAPER_CONSTRUCT_OVERFLOW);
    assert(result.x == 100);
}

static void test_vault_slot_snapshot_and_corruption(void) {
    ReaperVaultSlot slot;
    uint8_t storage[16];
    const char initial[] = "checkpoint";
    char restored[16] = {0};
    size_t length = 0U;
    uint64_t generation = 0U;
    assert(reaper_vault_slot_init(&slot, storage, sizeof storage) == REAPER_CONSTRUCT_OK);
    assert(reaper_vault_slot_save(&slot, initial, sizeof initial, &generation) == REAPER_CONSTRUCT_OK);
    assert(generation == 1U);
    assert(reaper_vault_slot_restore(&slot, restored, sizeof restored, &length) == REAPER_CONSTRUCT_OK);
    assert(length == sizeof initial && memcmp(restored, initial, sizeof initial) == 0);
    assert(reaper_vault_slot_restore(&slot, restored, 2U, &length) == REAPER_CONSTRUCT_OUT_OF_RANGE);
    storage[0] ^= UINT8_C(1);
    memset(restored, 0x5A, sizeof restored);
    assert(reaper_vault_slot_restore(&slot, restored, sizeof restored, &length) == REAPER_CONSTRUCT_CORRUPT);
    assert((unsigned char)restored[0] == 0x5A);
}

static void test_mesh_grid_rounding_is_atomic(void) {
    const ReaperPointI32 point = { 13, -13 };
    const ReaperPointI32 origin = { 1, -1 };
    ReaperPointI32 result = { 99, 99 };
    assert(reaper_mesh_grid_snap(point, origin, 8U, &result) == REAPER_CONSTRUCT_OK);
    assert(result.x == 17 && result.y == -17);
    assert(reaper_mesh_grid_snap(point, origin, 0U, &result) == REAPER_CONSTRUCT_INVALID_ARGUMENT);
    assert(result.x == 17 && result.y == -17);
    result.x = 7;
    result.y = 9;
    assert(reaper_mesh_grid_snap((ReaperPointI32){ INT32_MAX, 0 },
                                 (ReaperPointI32){ 0, 0 }, 2U,
                                 &result) == REAPER_CONSTRUCT_OUT_OF_RANGE);
    assert(result.x == 7 && result.y == 9);
}

static void test_coil_queue_priority_fifo_and_capacity(void) {
    ReaperCoilQueue queue;
    ReaperCoilItem storage[3];
    ReaperCoilItem item;
    assert(reaper_coil_queue_init(&queue, storage, 3U) == REAPER_CONSTRUCT_OK);
    assert(reaper_coil_queue_pop(&queue, &item) == REAPER_CONSTRUCT_EMPTY);
    assert(reaper_coil_queue_push(&queue, 2, 0U, 10U) == REAPER_CONSTRUCT_OK);
    assert(reaper_coil_queue_push(&queue, 9, 0U, 20U) == REAPER_CONSTRUCT_OK);
    assert(reaper_coil_queue_push(&queue, 2, 0U, 30U) == REAPER_CONSTRUCT_OK);
    assert(reaper_coil_queue_push(&queue, 1, 0U, 40U) == REAPER_CONSTRUCT_FULL);
    assert(reaper_coil_queue_pop(&queue, &item) == REAPER_CONSTRUCT_OK);
    assert(item.value == 20U);
    assert(reaper_coil_queue_pop(&queue, &item) == REAPER_CONSTRUCT_OK);
    assert(item.value == 10U);
    assert(reaper_coil_queue_pop(&queue, &item) == REAPER_CONSTRUCT_OK);
    assert(item.value == 30U);
}

static void test_prism_tokens_reject_invalid_values(void) {
    ReaperPrismToken token = {0U, 0U};
    assert(reaper_prism_token_make(REAPER_PRISM_COLOR_RGB, UINT32_C(0x00AABBCC), &token) == REAPER_CONSTRUCT_OK);
    assert(reaper_prism_token_validate(&token) == REAPER_CONSTRUCT_OK);
    assert(reaper_prism_token_make(REAPER_PRISM_OPACITY_PERMILLE, 1001U, &token) == REAPER_CONSTRUCT_OUT_OF_RANGE);
    assert(reaper_prism_token_make((ReaperPrismTokenKind)99, 1U, &token) == REAPER_CONSTRUCT_INVALID_ARGUMENT);
}

static void test_fork_guard_generation_barrier(void) {
    ReaperForkGuard guard;
    int released = -1;
    uint64_t generation = 0U;
    assert(reaper_fork_guard_init(&guard, 2U) == REAPER_CONSTRUCT_OK);
    assert(reaper_fork_guard_arrive(&guard, 1U, &released, &generation) == REAPER_CONSTRUCT_OK);
    assert(released == 0 && generation == 1U);
    assert(reaper_fork_guard_arrive(&guard, 1U, &released, &generation) == REAPER_CONSTRUCT_OK);
    assert(released == 1 && generation == 2U);
    assert(reaper_fork_guard_arrive(&guard, 1U, &released, &generation) == REAPER_CONSTRUCT_STALE_GENERATION);
    assert(reaper_fork_guard_arrive(&guard, 2U, &released, &generation) == REAPER_CONSTRUCT_OK);
    assert(released == 0 && generation == 2U);
}

static void test_drift_clamp_edges(void) {
    int64_t result = 99;
    assert(reaper_drift_clamp_i64(-10, 0, 50, &result) == REAPER_CONSTRUCT_OK && result == 0);
    assert(reaper_drift_clamp_i64(80, 0, 50, &result) == REAPER_CONSTRUCT_OK && result == 50);
    assert(reaper_drift_clamp_i64(17, 0, 50, &result) == REAPER_CONSTRUCT_OK && result == 17);
    assert(reaper_drift_clamp_i64(17, 51, 50, &result) == REAPER_CONSTRUCT_INVALID_ARGUMENT);
    assert(result == 17);
}

static void test_tape_frame_overwrite_and_replay(void) {
    ReaperTapeFrame tape;
    uint8_t bytes[3U * 4U];
    uint64_t sequences[3U];
    const uint8_t a[4] = {1U, 1U, 1U, 1U};
    const uint8_t b[4] = {2U, 2U, 2U, 2U};
    const uint8_t c[4] = {3U, 3U, 3U, 3U};
    const uint8_t d[4] = {4U, 4U, 4U, 4U};
    uint8_t output[4] = {0U};
    uint64_t sequence = 0U;
    assert(reaper_tape_frame_init(&tape, bytes, sequences, 3U, 4U) == REAPER_CONSTRUCT_OK);
    assert(reaper_tape_frame_record(&tape, a, &sequence) == REAPER_CONSTRUCT_OK && sequence == 1U);
    assert(reaper_tape_frame_record(&tape, b, &sequence) == REAPER_CONSTRUCT_OK && sequence == 2U);
    assert(reaper_tape_frame_record(&tape, c, &sequence) == REAPER_CONSTRUCT_OK && sequence == 3U);
    assert(reaper_tape_frame_record(&tape, d, &sequence) == REAPER_CONSTRUCT_OK && sequence == 4U);
    assert(reaper_tape_frame_rewind(&tape) == REAPER_CONSTRUCT_OK);
    assert(reaper_tape_frame_read(&tape, output, sizeof output, &sequence) == REAPER_CONSTRUCT_OK);
    assert(sequence == 2U && output[0] == 2U);
    assert(reaper_tape_frame_read(&tape, output, sizeof output, &sequence) == REAPER_CONSTRUCT_OK);
    assert(sequence == 3U && output[0] == 3U);
    assert(reaper_tape_frame_read(&tape, output, sizeof output, &sequence) == REAPER_CONSTRUCT_OK);
    assert(sequence == 4U && output[0] == 4U);
    assert(reaper_tape_frame_read(&tape, output, sizeof output, &sequence) == REAPER_CONSTRUCT_EMPTY);
}

static void test_flux_bridge_validates_and_executes_checked_i64(void) {
    ReaperFluxInstruction source = { REAPER_CONSTRUCTS_RUNTIME_ABI, REAPER_FLUX_ADD_I64, 2U, 0U, 1U, 2U };
    ReaperFluxC17Operation operation;
    int64_t result = 77;
    assert(reaper_flux_bridge_lower(&source, &operation) == REAPER_CONSTRUCT_OK);
    assert(reaper_flux_bridge_eval_i64(&operation, 20, 22, &result) == REAPER_CONSTRUCT_OK);
    assert(result == 42);
    source.opcode = REAPER_FLUX_DIV_I64;
    source.operand_count = 2U;
    assert(reaper_flux_bridge_lower(&source, &operation) == REAPER_CONSTRUCT_OK);
    assert(reaper_flux_bridge_eval_i64(&operation, -7, 3, &result) == REAPER_CONSTRUCT_OK);
    assert(result == -3);
    source.opcode = REAPER_FLUX_ADD_I64;
    source.operand_count = 2U;
    assert(reaper_flux_bridge_lower(&source, &operation) == REAPER_CONSTRUCT_OK);
    source.operand_count = 1U;
    assert(reaper_flux_bridge_lower(&source, &operation) == REAPER_CONSTRUCT_INVALID_ARGUMENT);
    assert(reaper_flux_bridge_eval_i64(&operation, INT64_MAX, 1, &result) == REAPER_CONSTRUCT_OVERFLOW);
    assert(result == -3);
    source.abi_version = 99U;
    assert(reaper_flux_bridge_lower(&source, &operation) == REAPER_CONSTRUCT_VERSION_MISMATCH);
}

static void test_snap_ruler_negative_ties_and_overflow(void) {
    int64_t result = 77;
    assert(reaper_snap_ruler_snap(12, 0, 8U, &result) == REAPER_CONSTRUCT_OK && result == 16);
    assert(reaper_snap_ruler_snap(-12, 0, 8U, &result) == REAPER_CONSTRUCT_OK && result == -16);
    assert(reaper_snap_ruler_snap(INT64_MAX, 0, 8U, &result) == REAPER_CONSTRUCT_OVERFLOW);
    assert(result == -16);
    assert(reaper_snap_ruler_snap(INT64_MIN, INT64_MAX, 8U, &result) == REAPER_CONSTRUCT_OVERFLOW);
    assert(result == -16);
}

static void test_void_sink_threshold_and_counter_saturation(void) {
    ReaperVoidSink sink;
    int accepted = -1;
    assert(reaper_void_sink_init(&sink, 3U) == REAPER_CONSTRUCT_OK);
    assert(reaper_void_sink_accept(&sink, 2U, &accepted) == REAPER_CONSTRUCT_OK && accepted == 0);
    assert(reaper_void_sink_accept(&sink, 3U, &accepted) == REAPER_CONSTRUCT_OK && accepted == 1);
    assert(sink.accepted_count == 1U && sink.dropped_count == 1U);
    sink.dropped_count = UINT64_MAX;
    accepted = 9;
    assert(reaper_void_sink_accept(&sink, 0U, &accepted) == REAPER_CONSTRUCT_OVERFLOW);
    assert(accepted == 9);
    assert(strcmp(reaper_construct_status_name(REAPER_CONSTRUCT_CORRUPT), "corrupt") == 0);
}

int main(void) {
    test_latch_gate_edges_and_cooldown();
    test_weave_bus_capacity_and_wraparound();
    test_shard_ring_is_stable();
    test_pulse_clock_bounds_and_dropped_steps();
    test_lens_mask_intersection_and_overflow();
    test_vault_slot_snapshot_and_corruption();
    test_mesh_grid_rounding_is_atomic();
    test_coil_queue_priority_fifo_and_capacity();
    test_prism_tokens_reject_invalid_values();
    test_fork_guard_generation_barrier();
    test_drift_clamp_edges();
    test_tape_frame_overwrite_and_replay();
    test_flux_bridge_validates_and_executes_checked_i64();
    test_snap_ruler_negative_ties_and_overflow();
    test_void_sink_threshold_and_counter_saturation();
    puts("Reaper constructs runtime: 15 test groups passed");
    return 0;
}