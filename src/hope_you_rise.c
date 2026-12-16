#include "reaper/hope_you_rise.h"

#include <limits.h>
#include <string.h>

static int valid_mode(ReaperHyrMode mode) {
    return mode == REAPER_HYR_MODE_2D ||
           mode == REAPER_HYR_MODE_2_5D ||
           mode == REAPER_HYR_MODE_3D;
}

static int valid_transform(ReaperHyrMode mode,
                           const ReaperHyrTransformQ16 *transform) {
    if (transform == NULL || !valid_mode(mode)) return 0;
    if (mode != REAPER_HYR_MODE_3D &&
        (transform->rotation.x != 0 || transform->rotation.y != 0))
        return 0;
    if (transform->scale.x == 0 || transform->scale.y == 0 ||
        transform->scale.z == 0)
        return 0;
    return 1;
}

static int valid_velocity(ReaperHyrMode mode, ReaperHyrVec3Q16 velocity) {
    if (!valid_mode(mode)) return 0;
    return mode == REAPER_HYR_MODE_3D || velocity.z == 0;
}

static int world_ready(const ReaperHyrWorld *world) {
    return world != NULL && world->slots != NULL &&
           world->transforms != NULL && world->velocities != NULL &&
           world->events != NULL && world->entity_capacity > 0U &&
           world->event_capacity > 0U;
}

static ReaperHyrStatus entity_slot_for(
    const ReaperHyrWorld *world,
    ReaperHyrEntityHandle handle,
    size_t *out_index
) {
    if (!world_ready(world) || out_index == NULL)
        return REAPER_HYR_INVALID_ARGUMENT;
    if ((size_t)handle.index >= world->entity_capacity)
        return REAPER_HYR_STALE_HANDLE;

    const ReaperHyrEntitySlot *slot = &world->slots[handle.index];
    if (slot->alive == 0U || slot->generation != handle.generation ||
        handle.generation == 0U)
        return REAPER_HYR_STALE_HANDLE;

    *out_index = (size_t)handle.index;
    return REAPER_HYR_OK;
}

static int event_space_available(const ReaperHyrWorld *world, size_t count) {
    return count <= world->event_capacity - world->event_count;
}

static ReaperHyrStatus event_push(
    ReaperHyrWorld *world,
    ReaperHyrEventKind kind,
    ReaperHyrEntityHandle handle,
    const int32_t *values,
    size_t value_count,
    uint64_t tick
) {
    if (world->event_count >= world->event_capacity)
        return REAPER_HYR_QUEUE_FULL;
    if (world->next_event_sequence == UINT64_MAX)
        return REAPER_HYR_OVERFLOW;

    size_t offset = (world->event_head + world->event_count) % world->event_capacity;
    ReaperHyrEvent event;
    memset(&event, 0, sizeof event);
    event.sequence = world->next_event_sequence;
    event.tick = tick;
    event.world_generation = world->world_generation;
    event.entity_index = handle.index;
    event.entity_generation = handle.generation;
    event.kind = (uint32_t)kind;
    if (values != NULL) {
        size_t copy_count = value_count < 9U ? value_count : 9U;
        for (size_t i = 0U; i < copy_count; ++i) event.values[i] = values[i];
    }
    world->events[offset] = event;
    ++world->event_count;
    ++world->next_event_sequence;
    return REAPER_HYR_OK;
}

static void transform_values(const ReaperHyrTransformQ16 *transform,
                             int32_t values[9]) {
    values[0] = transform->position.x;
    values[1] = transform->position.y;
    values[2] = transform->position.z;
    values[3] = transform->rotation.x;
    values[4] = transform->rotation.y;
    values[5] = transform->rotation.z;
    values[6] = transform->scale.x;
    values[7] = transform->scale.y;
    values[8] = transform->scale.z;
}

static int position_fits_after_steps(
    const ReaperHyrWorld *world,
    size_t index,
    uint32_t steps
) {
    const ReaperHyrTransformQ16 *transform = &world->transforms[index];
    const ReaperHyrVec3Q16 *velocity = &world->velocities[index];
    int64_t x = (int64_t)transform->position.x +
                (int64_t)velocity->x * (int64_t)steps;
    int64_t y = (int64_t)transform->position.y +
                (int64_t)velocity->y * (int64_t)steps;
    if (x < INT32_MIN || x > INT32_MAX || y < INT32_MIN || y > INT32_MAX)
        return 0;
    if (world->mode == REAPER_HYR_MODE_3D) {
        int64_t z = (int64_t)transform->position.z +
                    (int64_t)velocity->z * (int64_t)steps;
        if (z < INT32_MIN || z > INT32_MAX) return 0;
    }
    return 1;
}

static void integrate_one_tick(ReaperHyrWorld *world) {
    for (size_t i = 0U; i < world->entity_capacity; ++i) {
        if (world->slots[i].alive == 0U) continue;
        ReaperHyrTransformQ16 *transform = &world->transforms[i];
        const ReaperHyrVec3Q16 velocity = world->velocities[i];
        transform->position.x = (int32_t)((int64_t)transform->position.x + velocity.x);
        transform->position.y = (int32_t)((int64_t)transform->position.y + velocity.y);
        if (world->mode == REAPER_HYR_MODE_3D) {
            transform->position.z = (int32_t)((int64_t)transform->position.z + velocity.z);
        }
    }
}

ReaperHyrStatus reaper_hyr_world_init(
    ReaperHyrWorld *world,
    const ReaperHyrWorldConfig *config,
    ReaperHyrEntitySlot *slots,
    ReaperHyrTransformQ16 *transforms,
    ReaperHyrVec3Q16 *velocities,
    size_t entity_capacity,
    ReaperHyrEvent *events,
    size_t event_capacity
) {
    if (world == NULL || config == NULL || slots == NULL || transforms == NULL ||
        velocities == NULL || events == NULL)
        return REAPER_HYR_INVALID_ARGUMENT;
    if (!valid_mode(config->mode)) return REAPER_HYR_INVALID_MODE;
    if (config->world_generation == 0U || config->tick_rate_hz == 0U ||
        config->tick_rate_hz > REAPER_HYR_MAX_TICK_RATE_HZ ||
        config->max_substeps == 0U || config->max_substeps > REAPER_HYR_MAX_SUBSTEPS ||
        config->max_frame_delta_ns == 0U ||
        config->max_frame_delta_ns > REAPER_HYR_MAX_FRAME_DELTA_NS ||
        config->max_frame_delta_ns > UINT64_MAX / (uint64_t)config->tick_rate_hz)
        return REAPER_HYR_OUT_OF_RANGE;
    if (entity_capacity == 0U || entity_capacity > (size_t)REAPER_HYR_MAX_ENTITIES ||
        event_capacity < 2U ||
        entity_capacity > SIZE_MAX / sizeof *slots ||
        entity_capacity > SIZE_MAX / sizeof *transforms ||
        entity_capacity > SIZE_MAX / sizeof *velocities ||
        event_capacity > SIZE_MAX / sizeof *events)
        return REAPER_HYR_CAPACITY;

    memset(slots, 0, entity_capacity * sizeof *slots);
    memset(transforms, 0, entity_capacity * sizeof *transforms);
    memset(velocities, 0, entity_capacity * sizeof *velocities);
    memset(events, 0, event_capacity * sizeof *events);
    memset(world, 0, sizeof *world);

    world->mode = config->mode;
    world->world_generation = config->world_generation;
    world->tick_rate_hz = config->tick_rate_hz;
    world->max_substeps = config->max_substeps;
    world->max_frame_delta_ns = config->max_frame_delta_ns;
    world->next_event_sequence = 1U;
    world->entity_capacity = entity_capacity;
    world->event_capacity = event_capacity;
    world->slots = slots;
    world->transforms = transforms;
    world->velocities = velocities;
    world->events = events;
    return REAPER_HYR_OK;
}

ReaperHyrStatus reaper_hyr_entity_create(
    ReaperHyrWorld *world,
    const ReaperHyrTransformQ16 *transform,
    ReaperHyrEntityHandle *out_handle
) {
    if (!world_ready(world) || out_handle == NULL ||
        !valid_transform(world->mode, transform))
        return REAPER_HYR_INVALID_ARGUMENT;
    if (!event_space_available(world, 1U)) return REAPER_HYR_QUEUE_FULL;

    size_t selected = world->entity_capacity;
    for (size_t i = 0U; i < world->entity_capacity; ++i) {
        ReaperHyrEntitySlot *slot = &world->slots[i];
        if (slot->alive != 0U || slot->retired != 0U) continue;
        if (slot->generation == UINT32_MAX) {
            slot->retired = 1U;
            continue;
        }
        selected = i;
        break;
    }
    if (selected == world->entity_capacity) return REAPER_HYR_CAPACITY;

    ReaperHyrEntityHandle handle;
    handle.index = (uint32_t)selected;
    handle.generation = world->slots[selected].generation + 1U;
    int32_t values[9];
    transform_values(transform, values);
    ReaperHyrStatus status = event_push(
        world, REAPER_HYR_EVENT_ENTITY_CREATED, handle, values, 9U,
        world->tick_index
    );
    if (status != REAPER_HYR_OK) return status;

    world->slots[selected].generation = handle.generation;
    world->slots[selected].alive = 1U;
    world->transforms[selected] = *transform;
    world->velocities[selected].x = 0;
    world->velocities[selected].y = 0;
    world->velocities[selected].z = 0;
    ++world->live_entities;
    *out_handle = handle;
    return REAPER_HYR_OK;
}

ReaperHyrStatus reaper_hyr_entity_destroy(
    ReaperHyrWorld *world,
    ReaperHyrEntityHandle handle
) {
    size_t index = 0U;
    ReaperHyrStatus status = entity_slot_for(world, handle, &index);
    if (status != REAPER_HYR_OK) return status;
    status = event_push(world, REAPER_HYR_EVENT_ENTITY_DESTROYED, handle,
                        NULL, 0U, world->tick_index);
    if (status != REAPER_HYR_OK) return status;
    world->slots[index].alive = 0U;
    --world->live_entities;
    return REAPER_HYR_OK;
}

ReaperHyrStatus reaper_hyr_transform_set(
    ReaperHyrWorld *world,
    ReaperHyrEntityHandle handle,
    const ReaperHyrTransformQ16 *transform
) {
    size_t index = 0U;
    if (world == NULL || !valid_transform(world->mode, transform))
        return REAPER_HYR_INVALID_ARGUMENT;
    ReaperHyrStatus status = entity_slot_for(world, handle, &index);
    if (status != REAPER_HYR_OK) return status;
    if (!event_space_available(world, 1U)) return REAPER_HYR_QUEUE_FULL;
    int32_t values[9];
    transform_values(transform, values);
    status = event_push(world, REAPER_HYR_EVENT_TRANSFORM_SET, handle,
                        values, 9U, world->tick_index);
    if (status != REAPER_HYR_OK) return status;
    world->transforms[index] = *transform;
    return REAPER_HYR_OK;
}

ReaperHyrStatus reaper_hyr_velocity_set(
    ReaperHyrWorld *world,
    ReaperHyrEntityHandle handle,
    ReaperHyrVec3Q16 velocity_per_tick
) {
    size_t index = 0U;
    if (world == NULL || !valid_velocity(world->mode, velocity_per_tick))
        return REAPER_HYR_INVALID_ARGUMENT;
    ReaperHyrStatus status = entity_slot_for(world, handle, &index);
    if (status != REAPER_HYR_OK) return status;
    if (!event_space_available(world, 1U)) return REAPER_HYR_QUEUE_FULL;
    int32_t values[3] = {
        velocity_per_tick.x, velocity_per_tick.y, velocity_per_tick.z
    };
    status = event_push(world, REAPER_HYR_EVENT_VELOCITY_SET, handle,
                        values, 3U, world->tick_index);
    if (status != REAPER_HYR_OK) return status;
    world->velocities[index] = velocity_per_tick;
    return REAPER_HYR_OK;
}

ReaperHyrStatus reaper_hyr_entity_read(
    const ReaperHyrWorld *world,
    ReaperHyrEntityHandle handle,
    ReaperHyrTransformQ16 *out_transform,
    ReaperHyrVec3Q16 *out_velocity
) {
    size_t index = 0U;
    if (out_transform == NULL || out_velocity == NULL)
        return REAPER_HYR_INVALID_ARGUMENT;
    ReaperHyrStatus status = entity_slot_for(world, handle, &index);
    if (status != REAPER_HYR_OK) return status;
    *out_transform = world->transforms[index];
    *out_velocity = world->velocities[index];
    return REAPER_HYR_OK;
}

ReaperHyrStatus reaper_hyr_advance(
    ReaperHyrWorld *world,
    uint64_t frame_delta_ns,
    uint32_t *out_steps,
    double *out_interpolation_alpha
) {
    if (!world_ready(world) || out_steps == NULL || out_interpolation_alpha == NULL)
        return REAPER_HYR_INVALID_ARGUMENT;
    if (frame_delta_ns > world->max_frame_delta_ns)
        return REAPER_HYR_OUT_OF_RANGE;
    uint64_t tick_rate = (uint64_t)world->tick_rate_hz;
    if (frame_delta_ns > (UINT64_MAX - world->accumulator_units) / tick_rate)
        return REAPER_HYR_OVERFLOW;

    uint64_t total_units = world->accumulator_units + frame_delta_ns * tick_rate;
    uint64_t step_count_u64 = total_units / REAPER_HYR_TICK_UNITS;
    if (step_count_u64 > (uint64_t)world->max_substeps)
        return REAPER_HYR_BACKLOG_LIMIT;
    uint32_t steps = (uint32_t)step_count_u64;
    if (steps > UINT64_MAX - world->tick_index)
        return REAPER_HYR_OVERFLOW;
    if ((uint64_t)steps > UINT64_MAX - world->next_event_sequence)
        return REAPER_HYR_OVERFLOW;
    if (!event_space_available(world, (size_t)steps))
        return REAPER_HYR_QUEUE_FULL;

    if (steps > 0U) {
        for (size_t i = 0U; i < world->entity_capacity; ++i) {
            if (world->slots[i].alive != 0U &&
                !position_fits_after_steps(world, i, steps))
                return REAPER_HYR_OVERFLOW;
        }
    }

    for (uint32_t step = 0U; step < steps; ++step) {
        integrate_one_tick(world);
        ++world->tick_index;
        (void)event_push(world, REAPER_HYR_EVENT_TICK,
                         (ReaperHyrEntityHandle){ 0U, 0U }, NULL, 0U,
                         world->tick_index);
    }
    world->accumulator_units = total_units -
        (step_count_u64 * REAPER_HYR_TICK_UNITS);
    *out_steps = steps;
    *out_interpolation_alpha =
        (double)world->accumulator_units / (double)REAPER_HYR_TICK_UNITS;
    return REAPER_HYR_OK;
}

ReaperHyrStatus reaper_hyr_event_pop(
    ReaperHyrWorld *world,
    ReaperHyrEvent *out_event
) {
    if (!world_ready(world) || out_event == NULL)
        return REAPER_HYR_INVALID_ARGUMENT;
    if (world->event_count == 0U) return REAPER_HYR_QUEUE_EMPTY;
    *out_event = world->events[world->event_head];
    world->event_head = (world->event_head + 1U) % world->event_capacity;
    --world->event_count;
    return REAPER_HYR_OK;
}

static uint64_t hash_byte(uint64_t hash, uint8_t value) {
    return (hash ^ (uint64_t)value) * UINT64_C(1099511628211);
}

static uint64_t hash_u32(uint64_t hash, uint32_t value) {
    for (unsigned shift = 0U; shift < 32U; shift += 8U)
        hash = hash_byte(hash, (uint8_t)(value >> shift));
    return hash;
}

static uint64_t hash_u64(uint64_t hash, uint64_t value) {
    for (unsigned shift = 0U; shift < 64U; shift += 8U)
        hash = hash_byte(hash, (uint8_t)(value >> shift));
    return hash;
}

static uint64_t hash_i32(uint64_t hash, int32_t value) {
    return hash_u32(hash, (uint32_t)value);
}

uint64_t reaper_hyr_state_hash(const ReaperHyrWorld *world) {
    if (!world_ready(world)) return 0U;
    uint64_t hash = UINT64_C(14695981039346656037);
    hash = hash_u32(hash, (uint32_t)world->mode);
    hash = hash_u32(hash, world->world_generation);
    hash = hash_u32(hash, world->tick_rate_hz);
    hash = hash_u64(hash, world->tick_index);
    hash = hash_u64(hash, world->accumulator_units);
    hash = hash_u64(hash, world->next_event_sequence);
    hash = hash_u64(hash, (uint64_t)world->entity_capacity);
    hash = hash_u64(hash, (uint64_t)world->event_count);

    for (size_t i = 0U; i < world->entity_capacity; ++i) {
        const ReaperHyrEntitySlot *slot = &world->slots[i];
        hash = hash_u32(hash, slot->generation);
        hash = hash_byte(hash, slot->alive);
        hash = hash_byte(hash, slot->retired);
        if (slot->alive == 0U) continue;
        const ReaperHyrTransformQ16 *transform = &world->transforms[i];
        const ReaperHyrVec3Q16 *velocity = &world->velocities[i];
        hash = hash_i32(hash, transform->position.x);
        hash = hash_i32(hash, transform->position.y);
        hash = hash_i32(hash, transform->position.z);
        hash = hash_i32(hash, transform->rotation.x);
        hash = hash_i32(hash, transform->rotation.y);
        hash = hash_i32(hash, transform->rotation.z);
        hash = hash_i32(hash, transform->scale.x);
        hash = hash_i32(hash, transform->scale.y);
        hash = hash_i32(hash, transform->scale.z);
        hash = hash_i32(hash, velocity->x);
        hash = hash_i32(hash, velocity->y);
        hash = hash_i32(hash, velocity->z);
    }

    for (size_t i = 0U; i < world->event_count; ++i) {
        size_t index = (world->event_head + i) % world->event_capacity;
        const ReaperHyrEvent *event = &world->events[index];
        hash = hash_u64(hash, event->sequence);
        hash = hash_u64(hash, event->tick);
        hash = hash_u32(hash, event->world_generation);
        hash = hash_u32(hash, event->entity_index);
        hash = hash_u32(hash, event->entity_generation);
        hash = hash_u32(hash, event->kind);
        for (size_t value = 0U; value < 9U; ++value)
            hash = hash_i32(hash, event->values[value]);
    }
    return hash;
}

const char *reaper_hyr_status_name(ReaperHyrStatus status) {
    switch (status) {
    case REAPER_HYR_OK: return "ok";
    case REAPER_HYR_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_HYR_INVALID_MODE: return "invalid_mode";
    case REAPER_HYR_OUT_OF_RANGE: return "out_of_range";
    case REAPER_HYR_CAPACITY: return "capacity";
    case REAPER_HYR_STALE_HANDLE: return "stale_handle";
    case REAPER_HYR_QUEUE_EMPTY: return "queue_empty";
    case REAPER_HYR_QUEUE_FULL: return "queue_full";
    case REAPER_HYR_BACKLOG_LIMIT: return "backlog_limit";
    case REAPER_HYR_OVERFLOW: return "overflow";
    default: return "unknown";
    }
}
