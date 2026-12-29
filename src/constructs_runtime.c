#include "reaper/constructs_runtime.h"

#include <limits.h>
#include <string.h>

static int is_power_of_two(size_t value) {
    return value >= 2U && (value & (value - 1U)) == 0U;
}

static ReaperConstructStatus checked_add_i64(int64_t left, int64_t right,
                                              int64_t *out_value) {
    if (out_value == NULL) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    if ((right > 0 && left > INT64_MAX - right) ||
        (right < 0 && left < INT64_MIN - right)) {
        return REAPER_CONSTRUCT_OVERFLOW;
    }
    *out_value = left + right;
    return REAPER_CONSTRUCT_OK;
}

static ReaperConstructStatus checked_sub_i64(int64_t left, int64_t right,
                                              int64_t *out_value) {
    if (out_value == NULL) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    if ((right < 0 && left > INT64_MAX + right) ||
        (right > 0 && left < INT64_MIN + right)) {
        return REAPER_CONSTRUCT_OVERFLOW;
    }
    *out_value = left - right;
    return REAPER_CONSTRUCT_OK;
}

static ReaperConstructStatus checked_mul_i64(int64_t left, int64_t right,
                                              int64_t *out_value) {
    if (out_value == NULL) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    if (left == 0 || right == 0) {
        *out_value = 0;
        return REAPER_CONSTRUCT_OK;
    }
    if (left > 0) {
        if ((right > 0 && left > INT64_MAX / right) ||
            (right < 0 && right < INT64_MIN / left)) {
            return REAPER_CONSTRUCT_OVERFLOW;
        }
    } else if (right > 0) {
        if (left < INT64_MIN / right) return REAPER_CONSTRUCT_OVERFLOW;
    } else if (left < INT64_MAX / right) {
        return REAPER_CONSTRUCT_OVERFLOW;
    }
    *out_value = left * right;
    return REAPER_CONSTRUCT_OK;
}

static uint64_t checksum_bytes(const uint8_t *bytes, size_t length) {
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t index;
    for (index = 0U; index < length; ++index) {
        hash ^= (uint64_t)bytes[index];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

void reaper_latch_gate_init(ReaperLatchGate *gate, uint64_t threshold,
                            uint64_t cooldown_ticks) {
    if (gate == NULL) return;
    (void)memset(gate, 0, sizeof(*gate));
    gate->threshold = threshold;
    gate->cooldown_ticks = cooldown_ticks;
}

ReaperConstructStatus reaper_latch_gate_step(ReaperLatchGate *gate,
                                               uint64_t value,
                                               uint64_t tick,
                                               int *out_fired) {
    if (gate == NULL || out_fired == NULL) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    *out_fired = 0;
    if (value < gate->threshold) {
        gate->active = 0U;
        return REAPER_CONSTRUCT_OK;
    }
    if (gate->active != 0U) return REAPER_CONSTRUCT_OK;
    if (gate->has_fired != 0U) {
        if (tick < gate->last_fire_tick) return REAPER_CONSTRUCT_STALE_GENERATION;
        if (tick - gate->last_fire_tick < gate->cooldown_ticks) {
            gate->active = 1U;
            return REAPER_CONSTRUCT_OK;
        }
    }
    gate->active = 1U;
    gate->has_fired = 1U;
    gate->last_fire_tick = tick;
    *out_fired = 1;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_weave_bus_init(ReaperWeaveBus *bus,
                                             ReaperWeaveSlot *storage,
                                             size_t capacity) {
    size_t index;
    if (bus == NULL || storage == NULL || !is_power_of_two(capacity) ||
        capacity > (size_t)REAPER_CONSTRUCTS_MAX_CAPACITY ||
        capacity > SIZE_MAX / sizeof(*storage)) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    bus->slots = storage;
    bus->capacity = capacity;
    atomic_init(&bus->enqueue_position, 0U);
    atomic_init(&bus->dequeue_position, 0U);
    for (index = 0U; index < capacity; ++index) {
        atomic_init(&storage[index].sequence, index);
        (void)memset(&storage[index].event, 0, sizeof(storage[index].event));
    }
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_weave_bus_try_send(ReaperWeaveBus *bus,
                                                  const ReaperWeaveEvent *event) {
    size_t position;
    ReaperWeaveSlot *slot;
    size_t sequence;
    if (bus == NULL || bus->slots == NULL || event == NULL || event->kind == 0U ||
        !is_power_of_two(bus->capacity)) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    position = atomic_load_explicit(&bus->enqueue_position, memory_order_relaxed);
    for (;;) {
        if (position > SIZE_MAX - bus->capacity - 1U) return REAPER_CONSTRUCT_OVERFLOW;
        slot = &bus->slots[position & (bus->capacity - 1U)];
        sequence = atomic_load_explicit(&slot->sequence, memory_order_acquire);
        if (sequence == position) {
            if (atomic_compare_exchange_weak_explicit(
                    &bus->enqueue_position, &position, position + 1U,
                    memory_order_relaxed, memory_order_relaxed)) {
                slot->event = *event;
                slot->event.sequence = (uint64_t)position;
                atomic_store_explicit(&slot->sequence, position + 1U, memory_order_release);
                return REAPER_CONSTRUCT_OK;
            }
        } else if (sequence < position) {
            return REAPER_CONSTRUCT_FULL;
        } else {
            position = atomic_load_explicit(&bus->enqueue_position, memory_order_relaxed);
        }
    }
}

ReaperConstructStatus reaper_weave_bus_try_receive(ReaperWeaveBus *bus,
                                                     ReaperWeaveEvent *out_event) {
    size_t position;
    ReaperWeaveSlot *slot;
    size_t sequence;
    size_t expected;
    if (bus == NULL || bus->slots == NULL || out_event == NULL ||
        !is_power_of_two(bus->capacity)) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    position = atomic_load_explicit(&bus->dequeue_position, memory_order_relaxed);
    for (;;) {
        if (position == SIZE_MAX) return REAPER_CONSTRUCT_OVERFLOW;
        expected = position + 1U;
        slot = &bus->slots[position & (bus->capacity - 1U)];
        sequence = atomic_load_explicit(&slot->sequence, memory_order_acquire);
        if (sequence == expected) {
            if (atomic_compare_exchange_weak_explicit(
                    &bus->dequeue_position, &position, expected,
                    memory_order_relaxed, memory_order_relaxed)) {
                *out_event = slot->event;
                atomic_store_explicit(&slot->sequence, position + bus->capacity,
                                      memory_order_release);
                return REAPER_CONSTRUCT_OK;
            }
        } else if (sequence < expected) {
            return REAPER_CONSTRUCT_EMPTY;
        } else {
            position = atomic_load_explicit(&bus->dequeue_position, memory_order_relaxed);
        }
    }
}

ReaperConstructStatus reaper_shard_ring_select(uint32_t shard_count,
                                                uint64_t key,
                                                uint32_t *out_shard) {
    if (shard_count == 0U || out_shard == NULL) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    *out_shard = (uint32_t)(key % (uint64_t)shard_count);
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_pulse_clock_init(ReaperPulseClock *clock,
                                                uint64_t fixed_step_ns,
                                                uint32_t max_steps_per_advance) {
    if (clock == NULL || fixed_step_ns == 0U || max_steps_per_advance == 0U) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    (void)memset(clock, 0, sizeof(*clock));
    clock->fixed_step_ns = fixed_step_ns;
    clock->max_steps_per_advance = max_steps_per_advance;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_pulse_clock_advance(ReaperPulseClock *clock,
                                                   uint64_t elapsed_ns,
                                                   uint32_t *out_steps,
                                                   uint64_t *out_dropped_steps) {
    uint64_t total;
    uint64_t available;
    uint64_t dropped;
    uint32_t steps;
    if (clock == NULL || out_steps == NULL || out_dropped_steps == NULL ||
        clock->fixed_step_ns == 0U || clock->max_steps_per_advance == 0U) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    if (elapsed_ns > UINT64_MAX - clock->accumulator_ns) return REAPER_CONSTRUCT_OVERFLOW;
    total = clock->accumulator_ns + elapsed_ns;
    available = total / clock->fixed_step_ns;
    steps = available > (uint64_t)clock->max_steps_per_advance
        ? clock->max_steps_per_advance : (uint32_t)available;
    dropped = available - (uint64_t)steps;
    if ((uint64_t)steps > UINT64_MAX - clock->total_steps ||
        dropped > UINT64_MAX - clock->dropped_steps) {
        return REAPER_CONSTRUCT_OVERFLOW;
    }
    clock->total_steps += (uint64_t)steps;
    clock->dropped_steps += dropped;
    clock->accumulator_ns = total % clock->fixed_step_ns;
    *out_steps = steps;
    *out_dropped_steps = dropped;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_lens_mask_intersect(const ReaperRectI64 *source,
                                                    const ReaperRectI64 *clip,
                                                    ReaperRectI64 *out_rect) {
    int64_t source_right;
    int64_t source_bottom;
    int64_t clip_right;
    int64_t clip_bottom;
    int64_t left;
    int64_t top;
    int64_t right;
    int64_t bottom;
    if (source == NULL || clip == NULL || out_rect == NULL ||
        source->width < 0 || source->height < 0 || clip->width < 0 || clip->height < 0) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    if (source->x > INT64_MAX - source->width ||
        source->y > INT64_MAX - source->height ||
        clip->x > INT64_MAX - clip->width ||
        clip->y > INT64_MAX - clip->height) {
        return REAPER_CONSTRUCT_OVERFLOW;
    }
    source_right = source->x + source->width;
    source_bottom = source->y + source->height;
    clip_right = clip->x + clip->width;
    clip_bottom = clip->y + clip->height;
    left = source->x > clip->x ? source->x : clip->x;
    top = source->y > clip->y ? source->y : clip->y;
    right = source_right < clip_right ? source_right : clip_right;
    bottom = source_bottom < clip_bottom ? source_bottom : clip_bottom;
    if (right < left) right = left;
    if (bottom < top) bottom = top;
    out_rect->x = left;
    out_rect->y = top;
    out_rect->width = right - left;
    out_rect->height = bottom - top;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_vault_slot_init(ReaperVaultSlot *slot,
                                               uint8_t *storage,
                                               size_t capacity) {
    if (slot == NULL || storage == NULL || capacity == 0U ||
        capacity > (size_t)REAPER_CONSTRUCTS_MAX_CAPACITY) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    (void)memset(slot, 0, sizeof(*slot));
    slot->storage = storage;
    slot->capacity = capacity;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_vault_slot_save(ReaperVaultSlot *slot,
                                               const void *source,
                                               size_t length,
                                               uint64_t *out_generation) {
    uint64_t checksum;
    if (slot == NULL || slot->storage == NULL || source == NULL || out_generation == NULL ||
        length == 0U || length > slot->capacity) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    if (slot->generation == UINT64_MAX) return REAPER_CONSTRUCT_OVERFLOW;
    (void)memcpy(slot->storage, source, length);
    checksum = checksum_bytes(slot->storage, length);
    slot->length = length;
    slot->checksum = checksum;
    ++slot->generation;
    *out_generation = slot->generation;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_vault_slot_restore(const ReaperVaultSlot *slot,
                                                  void *destination,
                                                  size_t capacity,
                                                  size_t *out_length) {
    if (slot == NULL || slot->storage == NULL || destination == NULL || out_length == NULL ||
        slot->length == 0U || slot->length > slot->capacity) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    if (capacity < slot->length) return REAPER_CONSTRUCT_OUT_OF_RANGE;
    if (checksum_bytes(slot->storage, slot->length) != slot->checksum) {
        return REAPER_CONSTRUCT_CORRUPT;
    }
    (void)memcpy(destination, slot->storage, slot->length);
    *out_length = slot->length;
    return REAPER_CONSTRUCT_OK;
}

static ReaperConstructStatus snap_i32_coordinate(int32_t value, int32_t origin,
                                                   uint32_t step, int32_t *out_value) {
    int64_t delta;
    int64_t quotient;
    int64_t remainder;
    int64_t snapped_delta;
    int64_t snapped;
    int64_t step_i64;
    ReaperConstructStatus status;
    if (out_value == NULL || step == 0U) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    delta = (int64_t)value - (int64_t)origin;
    step_i64 = (int64_t)step;
    quotient = delta / step_i64;
    remainder = delta % step_i64;
    if (remainder >= 0) {
        if ((uint64_t)remainder >= ((uint64_t)step + 1U) / 2U) ++quotient;
    } else {
        const uint64_t magnitude = (uint64_t)(-remainder);
        if (magnitude >= ((uint64_t)step + 1U) / 2U) --quotient;
    }
    status = checked_mul_i64(quotient, step_i64, &snapped_delta);
    if (status != REAPER_CONSTRUCT_OK) return status;
    status = checked_add_i64((int64_t)origin, snapped_delta, &snapped);
    if (status != REAPER_CONSTRUCT_OK) return status;
    if (snapped < (int64_t)INT32_MIN || snapped > (int64_t)INT32_MAX) {
        return REAPER_CONSTRUCT_OUT_OF_RANGE;
    }
    *out_value = (int32_t)snapped;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_mesh_grid_snap(ReaperPointI32 point,
                                              ReaperPointI32 origin,
                                              uint32_t step,
                                              ReaperPointI32 *out_point) {
    ReaperPointI32 result;
    ReaperConstructStatus status;
    if (out_point == NULL || step == 0U) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    status = snap_i32_coordinate(point.x, origin.x, step, &result.x);
    if (status != REAPER_CONSTRUCT_OK) return status;
    status = snap_i32_coordinate(point.y, origin.y, step, &result.y);
    if (status != REAPER_CONSTRUCT_OK) return status;
    *out_point = result;
    return REAPER_CONSTRUCT_OK;
}

static int coil_precedes(const ReaperCoilItem *left, const ReaperCoilItem *right) {
    if (left->priority != right->priority) return left->priority > right->priority;
    return left->order < right->order;
}

ReaperConstructStatus reaper_coil_queue_init(ReaperCoilQueue *queue,
                                               ReaperCoilItem *storage,
                                               size_t capacity) {
    if (queue == NULL || storage == NULL || capacity == 0U ||
        capacity > (size_t)REAPER_CONSTRUCTS_MAX_CAPACITY ||
        capacity > SIZE_MAX / sizeof(*storage)) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    queue->storage = storage;
    queue->capacity = capacity;
    queue->count = 0U;
    queue->next_order = 0U;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_coil_queue_push(ReaperCoilQueue *queue,
                                               int32_t priority,
                                               uint32_t flags,
                                               uint64_t value) {
    size_t index;
    ReaperCoilItem item;
    if (queue == NULL || queue->storage == NULL || queue->capacity == 0U) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    if (queue->count >= queue->capacity) return REAPER_CONSTRUCT_FULL;
    if (queue->next_order == UINT64_MAX) return REAPER_CONSTRUCT_OVERFLOW;
    item.priority = priority;
    item.flags = flags;
    item.value = value;
    item.order = queue->next_order++;
    index = queue->count++;
    while (index > 0U) {
        const size_t parent = (index - 1U) / 2U;
        if (!coil_precedes(&item, &queue->storage[parent])) break;
        queue->storage[index] = queue->storage[parent];
        index = parent;
    }
    queue->storage[index] = item;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_coil_queue_pop(ReaperCoilQueue *queue,
                                              ReaperCoilItem *out_item) {
    ReaperCoilItem tail;
    size_t index;
    if (queue == NULL || queue->storage == NULL || out_item == NULL || queue->capacity == 0U) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    if (queue->count == 0U) return REAPER_CONSTRUCT_EMPTY;
    *out_item = queue->storage[0];
    --queue->count;
    if (queue->count == 0U) return REAPER_CONSTRUCT_OK;
    tail = queue->storage[queue->count];
    index = 0U;
    for (;;) {
        const size_t left = index * 2U + 1U;
        const size_t right = left + 1U;
        size_t best;
        if (left >= queue->count) break;
        best = left;
        if (right < queue->count && coil_precedes(&queue->storage[right], &queue->storage[left])) {
            best = right;
        }
        if (!coil_precedes(&queue->storage[best], &tail)) break;
        queue->storage[index] = queue->storage[best];
        index = best;
    }
    queue->storage[index] = tail;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_prism_token_make(ReaperPrismTokenKind kind,
                                                 uint32_t value,
                                                 ReaperPrismToken *out_token) {
    const ReaperPrismToken candidate = { (uint32_t)kind, value };
    if (out_token == NULL) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    {
        const ReaperConstructStatus status = reaper_prism_token_validate(&candidate);
        if (status != REAPER_CONSTRUCT_OK) return status;
    }
    *out_token = candidate;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_prism_token_validate(const ReaperPrismToken *token) {
    if (token == NULL) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    switch ((ReaperPrismTokenKind)token->kind) {
    case REAPER_PRISM_COLOR_RGB:
        return token->value <= UINT32_C(0x00FFFFFF)
            ? REAPER_CONSTRUCT_OK : REAPER_CONSTRUCT_OUT_OF_RANGE;
    case REAPER_PRISM_SPACING_PX:
        return token->value <= 4096U ? REAPER_CONSTRUCT_OK : REAPER_CONSTRUCT_OUT_OF_RANGE;
    case REAPER_PRISM_RADIUS_PX:
        return token->value <= 512U ? REAPER_CONSTRUCT_OK : REAPER_CONSTRUCT_OUT_OF_RANGE;
    case REAPER_PRISM_OPACITY_PERMILLE:
        return token->value <= 1000U ? REAPER_CONSTRUCT_OK : REAPER_CONSTRUCT_OUT_OF_RANGE;
    case REAPER_PRISM_DURATION_MS:
        return token->value <= 60000U ? REAPER_CONSTRUCT_OK : REAPER_CONSTRUCT_OUT_OF_RANGE;
    default:
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
}

static void fork_guard_lock(ReaperForkGuard *guard) {
    while (atomic_exchange_explicit(&guard->locked, 1, memory_order_acquire) != 0) {
        /* The protected section only updates three scalar fields. */
    }
}

static void fork_guard_unlock(ReaperForkGuard *guard) {
    atomic_store_explicit(&guard->locked, 0, memory_order_release);
}

ReaperConstructStatus reaper_fork_guard_init(ReaperForkGuard *guard,
                                               uint32_t participants) {
    if (guard == NULL || participants == 0U || participants > 65536U) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    atomic_init(&guard->locked, 0);
    guard->expected = participants;
    guard->arrived = 0U;
    guard->generation = 1U;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_fork_guard_arrive(ReaperForkGuard *guard,
                                                 uint64_t expected_generation,
                                                 int *out_released,
                                                 uint64_t *out_generation) {
    if (guard == NULL || out_released == NULL || out_generation == NULL ||
        guard->expected == 0U) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    fork_guard_lock(guard);
    if (expected_generation != guard->generation) {
        fork_guard_unlock(guard);
        return REAPER_CONSTRUCT_STALE_GENERATION;
    }
    if (guard->arrived >= guard->expected) {
        fork_guard_unlock(guard);
        return REAPER_CONSTRUCT_OUT_OF_RANGE;
    }
    if (guard->arrived + 1U == guard->expected && guard->generation == UINT64_MAX) {
        fork_guard_unlock(guard);
        return REAPER_CONSTRUCT_OVERFLOW;
    }
    ++guard->arrived;
    *out_released = 0;
    if (guard->arrived == guard->expected) {
        guard->arrived = 0U;
        ++guard->generation;
        *out_released = 1;
    }
    *out_generation = guard->generation;
    fork_guard_unlock(guard);
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_drift_clamp_i64(int64_t value,
                                               int64_t minimum,
                                               int64_t maximum,
                                               int64_t *out_value) {
    if (out_value == NULL || minimum > maximum) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    *out_value = value < minimum ? minimum : (value > maximum ? maximum : value);
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_tape_frame_init(ReaperTapeFrame *tape,
                                               uint8_t *frame_storage,
                                               uint64_t *sequence_storage,
                                               size_t capacity,
                                               size_t frame_size) {
    if (tape == NULL || frame_storage == NULL || sequence_storage == NULL ||
        capacity == 0U || capacity > (size_t)REAPER_CONSTRUCTS_MAX_CAPACITY ||
        frame_size == 0U || frame_size > (size_t)REAPER_CONSTRUCTS_MAX_CAPACITY ||
        capacity > SIZE_MAX / frame_size) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    (void)memset(tape, 0, sizeof(*tape));
    tape->bytes = frame_storage;
    tape->sequences = sequence_storage;
    tape->capacity = capacity;
    tape->frame_size = frame_size;
    tape->next_sequence = 1U;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_tape_frame_record(ReaperTapeFrame *tape,
                                                  const void *frame,
                                                  uint64_t *out_sequence) {
    size_t write_index;
    if (tape == NULL || tape->bytes == NULL || tape->sequences == NULL || frame == NULL ||
        out_sequence == NULL || tape->capacity == 0U || tape->frame_size == 0U) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    if (tape->next_sequence == UINT64_MAX) return REAPER_CONSTRUCT_OVERFLOW;
    write_index = (tape->head + tape->count) % tape->capacity;
    (void)memcpy(tape->bytes + (write_index * tape->frame_size), frame, tape->frame_size);
    tape->sequences[write_index] = tape->next_sequence;
    *out_sequence = tape->next_sequence;
    ++tape->next_sequence;
    if (tape->count == tape->capacity) {
        tape->head = (tape->head + 1U) % tape->capacity;
    } else {
        ++tape->count;
    }
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_tape_frame_rewind(ReaperTapeFrame *tape) {
    if (tape == NULL || tape->capacity == 0U || tape->bytes == NULL || tape->sequences == NULL) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    tape->read_offset = 0U;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_tape_frame_read(ReaperTapeFrame *tape,
                                               void *destination,
                                               size_t capacity,
                                               uint64_t *out_sequence) {
    size_t index;
    if (tape == NULL || destination == NULL || out_sequence == NULL ||
        tape->capacity == 0U || tape->frame_size == 0U || tape->bytes == NULL ||
        tape->sequences == NULL) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    if (capacity < tape->frame_size) return REAPER_CONSTRUCT_OUT_OF_RANGE;
    if (tape->read_offset >= tape->count) return REAPER_CONSTRUCT_EMPTY;
    index = (tape->head + tape->read_offset) % tape->capacity;
    (void)memcpy(destination, tape->bytes + (index * tape->frame_size), tape->frame_size);
    *out_sequence = tape->sequences[index];
    ++tape->read_offset;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_flux_bridge_lower(const ReaperFluxInstruction *source,
                                                 ReaperFluxC17Operation *out_operation) {
    uint32_t expected_operands;
    if (source == NULL || out_operation == NULL) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    if (source->abi_version != REAPER_CONSTRUCTS_RUNTIME_ABI) return REAPER_CONSTRUCT_VERSION_MISMATCH;
    switch ((ReaperFluxOpcode)source->opcode) {
    case REAPER_FLUX_ADD_I64:
    case REAPER_FLUX_SUB_I64:
    case REAPER_FLUX_MUL_I64:
    case REAPER_FLUX_DIV_I64:
        expected_operands = 2U;
        break;
    case REAPER_FLUX_RETURN_I64:
        expected_operands = 1U;
        break;
    default:
        return REAPER_CONSTRUCT_OUT_OF_RANGE;
    }
    if (source->operand_count != expected_operands ||
        (expected_operands == 1U && source->right_register != 0U)) {
        return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    }
    out_operation->abi_version = REAPER_CONSTRUCTS_RUNTIME_ABI;
    out_operation->opcode = source->opcode;
    out_operation->destination_register = source->destination_register;
    out_operation->left_register = source->left_register;
    out_operation->right_register = source->right_register;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_flux_bridge_eval_i64(const ReaperFluxC17Operation *operation,
                                                    int64_t left,
                                                    int64_t right,
                                                    int64_t *out_value) {
    int64_t result;
    ReaperConstructStatus status;
    if (operation == NULL || out_value == NULL) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    if (operation->abi_version != REAPER_CONSTRUCTS_RUNTIME_ABI) return REAPER_CONSTRUCT_VERSION_MISMATCH;
    switch ((ReaperFluxOpcode)operation->opcode) {
    case REAPER_FLUX_ADD_I64:
        status = checked_add_i64(left, right, &result);
        break;
    case REAPER_FLUX_SUB_I64:
        status = checked_sub_i64(left, right, &result);
        break;
    case REAPER_FLUX_MUL_I64:
        status = checked_mul_i64(left, right, &result);
        break;
    case REAPER_FLUX_DIV_I64:
        if (right == 0 || (left == INT64_MIN && right == -1)) return REAPER_CONSTRUCT_OUT_OF_RANGE;
        result = left / right;
        if (left % right != 0 && ((left % right < 0) != (right < 0))) --result;
        status = REAPER_CONSTRUCT_OK;
        break;
    case REAPER_FLUX_RETURN_I64:
        result = left;
        status = REAPER_CONSTRUCT_OK;
        break;
    default:
        return REAPER_CONSTRUCT_OUT_OF_RANGE;
    }
    if (status == REAPER_CONSTRUCT_OK) *out_value = result;
    return status;
}

ReaperConstructStatus reaper_snap_ruler_snap(int64_t value,
                                               int64_t origin,
                                               uint32_t step,
                                               int64_t *out_value) {
    int64_t delta;
    int64_t quotient;
    int64_t remainder;
    int64_t snapped_delta;
    int64_t snapped;
    int64_t step_i64;
    ReaperConstructStatus status;
    if (out_value == NULL || step == 0U) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    status = checked_sub_i64(value, origin, &delta);
    if (status != REAPER_CONSTRUCT_OK) return status;
    step_i64 = (int64_t)step;
    quotient = delta / step_i64;
    remainder = delta % step_i64;
    if (remainder >= 0) {
        if ((uint64_t)remainder >= ((uint64_t)step + 1U) / 2U) ++quotient;
    } else {
        const uint64_t magnitude = (uint64_t)(-remainder);
        if (magnitude >= ((uint64_t)step + 1U) / 2U) --quotient;
    }
    status = checked_mul_i64(quotient, step_i64, &snapped_delta);
    if (status != REAPER_CONSTRUCT_OK) return status;
    status = checked_add_i64(origin, snapped_delta, &snapped);
    if (status == REAPER_CONSTRUCT_OK) *out_value = snapped;
    return status;
}

ReaperConstructStatus reaper_void_sink_init(ReaperVoidSink *sink,
                                              uint8_t minimum_level) {
    if (sink == NULL) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    (void)memset(sink, 0, sizeof(*sink));
    sink->minimum_level = minimum_level;
    return REAPER_CONSTRUCT_OK;
}

ReaperConstructStatus reaper_void_sink_accept(ReaperVoidSink *sink,
                                                uint8_t level,
                                                int *out_accepted) {
    if (sink == NULL || out_accepted == NULL) return REAPER_CONSTRUCT_INVALID_ARGUMENT;
    if (level >= sink->minimum_level) {
        if (sink->accepted_count == UINT64_MAX) return REAPER_CONSTRUCT_OVERFLOW;
        ++sink->accepted_count;
        *out_accepted = 1;
    } else {
        if (sink->dropped_count == UINT64_MAX) return REAPER_CONSTRUCT_OVERFLOW;
        ++sink->dropped_count;
        *out_accepted = 0;
    }
    return REAPER_CONSTRUCT_OK;
}

const char *reaper_construct_status_name(ReaperConstructStatus status) {
    switch (status) {
    case REAPER_CONSTRUCT_OK: return "ok";
    case REAPER_CONSTRUCT_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_CONSTRUCT_OUT_OF_RANGE: return "out-of-range";
    case REAPER_CONSTRUCT_FULL: return "full";
    case REAPER_CONSTRUCT_EMPTY: return "empty";
    case REAPER_CONSTRUCT_STALE_GENERATION: return "stale-generation";
    case REAPER_CONSTRUCT_CORRUPT: return "corrupt";
    case REAPER_CONSTRUCT_OVERFLOW: return "overflow";
    case REAPER_CONSTRUCT_VERSION_MISMATCH: return "version-mismatch";
    default: return "unknown";
    }
}