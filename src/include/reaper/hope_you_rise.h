#ifndef REAPER_HOPE_YOU_RISE_H
#define REAPER_HOPE_YOU_RISE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_HYR_SCHEMA_V1 "reaper.hope-you-rise/v1"
#define REAPER_HYR_Q16_ONE INT32_C(65536)
#define REAPER_HYR_MAX_ENTITIES UINT32_C(1048576)
#define REAPER_HYR_MAX_TICK_RATE_HZ UINT32_C(1000)
#define REAPER_HYR_MAX_SUBSTEPS UINT32_C(16)
#define REAPER_HYR_MAX_FRAME_DELTA_NS UINT64_C(250000000)
#define REAPER_HYR_TICK_UNITS UINT64_C(1000000000)

typedef enum ReaperHyrMode {
    REAPER_HYR_MODE_2D = 1,
    REAPER_HYR_MODE_2_5D = 2,
    REAPER_HYR_MODE_3D = 3
} ReaperHyrMode;

typedef enum ReaperHyrStatus {
    REAPER_HYR_OK = 0,
    REAPER_HYR_INVALID_ARGUMENT,
    REAPER_HYR_INVALID_MODE,
    REAPER_HYR_OUT_OF_RANGE,
    REAPER_HYR_CAPACITY,
    REAPER_HYR_STALE_HANDLE,
    REAPER_HYR_QUEUE_EMPTY,
    REAPER_HYR_QUEUE_FULL,
    REAPER_HYR_BACKLOG_LIMIT,
    REAPER_HYR_OVERFLOW
} ReaperHyrStatus;

typedef enum ReaperHyrEventKind {
    REAPER_HYR_EVENT_ENTITY_CREATED = 1,
    REAPER_HYR_EVENT_ENTITY_DESTROYED,
    REAPER_HYR_EVENT_TRANSFORM_SET,
    REAPER_HYR_EVENT_VELOCITY_SET,
    REAPER_HYR_EVENT_TICK
} ReaperHyrEventKind;

typedef struct ReaperHyrVec3Q16 {
    int32_t x;
    int32_t y;
    int32_t z;
} ReaperHyrVec3Q16;

typedef struct ReaperHyrTransformQ16 {
    ReaperHyrVec3Q16 position;
    ReaperHyrVec3Q16 rotation;
    ReaperHyrVec3Q16 scale;
} ReaperHyrTransformQ16;

typedef struct ReaperHyrEntityHandle {
    uint32_t index;
    uint32_t generation;
} ReaperHyrEntityHandle;

typedef struct ReaperHyrEntitySlot {
    uint32_t generation;
    uint8_t alive;
    uint8_t retired;
    uint16_t reserved;
} ReaperHyrEntitySlot;

typedef struct ReaperHyrEvent {
    uint64_t sequence;
    uint64_t tick;
    uint32_t world_generation;
    uint32_t entity_index;
    uint32_t entity_generation;
    uint32_t kind;
    int32_t values[9];
} ReaperHyrEvent;

typedef struct ReaperHyrWorldConfig {
    ReaperHyrMode mode;
    uint32_t world_generation;
    uint32_t tick_rate_hz;
    uint32_t max_substeps;
    uint64_t max_frame_delta_ns;
} ReaperHyrWorldConfig;

typedef struct ReaperHyrWorld {
    ReaperHyrMode mode;
    uint32_t world_generation;
    uint32_t tick_rate_hz;
    uint32_t max_substeps;
    uint64_t max_frame_delta_ns;
    uint64_t accumulator_units;
    uint64_t tick_index;
    uint64_t next_event_sequence;
    size_t entity_capacity;
    size_t live_entities;
    size_t event_capacity;
    size_t event_head;
    size_t event_count;
    ReaperHyrEntitySlot *slots;
    ReaperHyrTransformQ16 *transforms;
    ReaperHyrVec3Q16 *velocities;
    ReaperHyrEvent *events;
} ReaperHyrWorld;

/* All storage is caller-owned; simulation operations do not allocate memory. */
ReaperHyrStatus reaper_hyr_world_init(
    ReaperHyrWorld *world,
    const ReaperHyrWorldConfig *config,
    ReaperHyrEntitySlot *slots,
    ReaperHyrTransformQ16 *transforms,
    ReaperHyrVec3Q16 *velocities,
    size_t entity_capacity,
    ReaperHyrEvent *events,
    size_t event_capacity
);

ReaperHyrStatus reaper_hyr_entity_create(
    ReaperHyrWorld *world,
    const ReaperHyrTransformQ16 *transform,
    ReaperHyrEntityHandle *out_handle
);
ReaperHyrStatus reaper_hyr_entity_destroy(
    ReaperHyrWorld *world,
    ReaperHyrEntityHandle handle
);
ReaperHyrStatus reaper_hyr_transform_set(
    ReaperHyrWorld *world,
    ReaperHyrEntityHandle handle,
    const ReaperHyrTransformQ16 *transform
);
ReaperHyrStatus reaper_hyr_velocity_set(
    ReaperHyrWorld *world,
    ReaperHyrEntityHandle handle,
    ReaperHyrVec3Q16 velocity_per_tick
);
ReaperHyrStatus reaper_hyr_entity_read(
    const ReaperHyrWorld *world,
    ReaperHyrEntityHandle handle,
    ReaperHyrTransformQ16 *out_transform,
    ReaperHyrVec3Q16 *out_velocity
);
ReaperHyrStatus reaper_hyr_advance(
    ReaperHyrWorld *world,
    uint64_t frame_delta_ns,
    uint32_t *out_steps,
    double *out_interpolation_alpha
);
ReaperHyrStatus reaper_hyr_event_pop(
    ReaperHyrWorld *world,
    ReaperHyrEvent *out_event
);
uint64_t reaper_hyr_state_hash(const ReaperHyrWorld *world);
const char *reaper_hyr_status_name(ReaperHyrStatus status);

#ifdef __cplusplus
}
#endif

#endif
