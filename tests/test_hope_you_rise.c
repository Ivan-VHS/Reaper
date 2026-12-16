#include "reaper/hope_you_rise.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

typedef struct TestStorage {
    ReaperHyrEntitySlot slots[4];
    ReaperHyrTransformQ16 transforms[4];
    ReaperHyrVec3Q16 velocities[4];
    ReaperHyrEvent events[16];
    ReaperHyrWorld world;
} TestStorage;

static ReaperHyrTransformQ16 identity_transform(int32_t x, int32_t y, int32_t z) {
    ReaperHyrTransformQ16 transform;
    memset(&transform, 0, sizeof transform);
    transform.position.x = x;
    transform.position.y = y;
    transform.position.z = z;
    transform.scale.x = REAPER_HYR_Q16_ONE;
    transform.scale.y = REAPER_HYR_Q16_ONE;
    transform.scale.z = REAPER_HYR_Q16_ONE;
    return transform;
}

static void init_world(TestStorage *storage, ReaperHyrMode mode,
                       size_t event_capacity) {
    ReaperHyrWorldConfig config = {
        mode, 17U, 60U, 4U, UINT64_C(50000000)
    };
    assert(reaper_hyr_world_init(&storage->world, &config,
        storage->slots, storage->transforms, storage->velocities, 4U,
        storage->events, event_capacity) == REAPER_HYR_OK);
}

static ReaperHyrEntityHandle create_one(TestStorage *storage,
                                        int32_t x, int32_t y, int32_t z) {
    ReaperHyrEntityHandle handle = { UINT32_MAX, 0U };
    ReaperHyrTransformQ16 transform = identity_transform(x, y, z);
    assert(reaper_hyr_entity_create(&storage->world, &transform, &handle) == REAPER_HYR_OK);
    return handle;
}

static void test_fixed_tick_and_2d_plane(void) {
    TestStorage storage = { 0 };
    init_world(&storage, REAPER_HYR_MODE_2D, 16U);
    ReaperHyrEntityHandle handle = create_one(&storage,
        REAPER_HYR_Q16_ONE, 2 * REAPER_HYR_Q16_ONE, 7 * REAPER_HYR_Q16_ONE);
    ReaperHyrVec3Q16 velocity = { REAPER_HYR_Q16_ONE, -REAPER_HYR_Q16_ONE / 2, 0 };
    assert(reaper_hyr_velocity_set(&storage.world, handle, velocity) == REAPER_HYR_OK);

    uint32_t steps = 0U;
    double alpha = 0.0;
    assert(reaper_hyr_advance(&storage.world, UINT64_C(8333333), &steps, &alpha) == REAPER_HYR_OK);
    assert(steps == 0U && alpha > 0.49 && alpha < 0.51);
    assert(reaper_hyr_advance(&storage.world, UINT64_C(8333334), &steps, &alpha) == REAPER_HYR_OK);
    assert(steps == 1U && storage.world.tick_index == 1U);

    ReaperHyrTransformQ16 transform;
    ReaperHyrVec3Q16 actual_velocity;
    assert(reaper_hyr_entity_read(&storage.world, handle, &transform, &actual_velocity) == REAPER_HYR_OK);
    assert(transform.position.x == 2 * REAPER_HYR_Q16_ONE);
    assert(transform.position.y == (3 * REAPER_HYR_Q16_ONE) / 2);
    assert(transform.position.z == 7 * REAPER_HYR_Q16_ONE);
    assert(reaper_hyr_velocity_set(&storage.world, handle,
        (ReaperHyrVec3Q16){ 0, 0, REAPER_HYR_Q16_ONE }) == REAPER_HYR_INVALID_ARGUMENT);
}

static void test_25d_depth_and_3d_volume(void) {
    TestStorage planar = { 0 };
    init_world(&planar, REAPER_HYR_MODE_2_5D, 16U);
    ReaperHyrEntityHandle planar_handle = create_one(&planar, 0, 0, 9 * REAPER_HYR_Q16_ONE);
    assert(reaper_hyr_velocity_set(&planar.world, planar_handle,
        (ReaperHyrVec3Q16){ 0, 0, 0 }) == REAPER_HYR_OK);
    uint32_t steps = 0U;
    double alpha = 0.0;
    assert(reaper_hyr_advance(&planar.world, UINT64_C(16666667), &steps, &alpha) == REAPER_HYR_OK);
    ReaperHyrTransformQ16 planar_transform;
    ReaperHyrVec3Q16 planar_velocity;
    assert(reaper_hyr_entity_read(&planar.world, planar_handle,
        &planar_transform, &planar_velocity) == REAPER_HYR_OK);
    assert(planar_transform.position.z == 9 * REAPER_HYR_Q16_ONE);

    TestStorage spatial = { 0 };
    init_world(&spatial, REAPER_HYR_MODE_3D, 16U);
    ReaperHyrEntityHandle spatial_handle = create_one(&spatial, 0, 0, 0);
    assert(reaper_hyr_velocity_set(&spatial.world, spatial_handle,
        (ReaperHyrVec3Q16){ 0, 0, REAPER_HYR_Q16_ONE }) == REAPER_HYR_OK);
    assert(reaper_hyr_advance(&spatial.world, UINT64_C(16666667), &steps, &alpha) == REAPER_HYR_OK);
    ReaperHyrTransformQ16 spatial_transform;
    ReaperHyrVec3Q16 spatial_velocity;
    assert(reaper_hyr_entity_read(&spatial.world, spatial_handle,
        &spatial_transform, &spatial_velocity) == REAPER_HYR_OK);
    assert(spatial_transform.position.z == REAPER_HYR_Q16_ONE);
}

static void test_generation_handles_and_event_order(void) {
    TestStorage storage = { 0 };
    init_world(&storage, REAPER_HYR_MODE_2D, 16U);
    ReaperHyrEntityHandle first = create_one(&storage, 0, 0, 0);
    assert(reaper_hyr_entity_destroy(&storage.world, first) == REAPER_HYR_OK);
    ReaperHyrTransformQ16 transform = identity_transform(1, 2, 3);
    assert(reaper_hyr_transform_set(&storage.world, first, &transform) == REAPER_HYR_STALE_HANDLE);
    ReaperHyrEntityHandle second = create_one(&storage, 0, 0, 0);
    assert(second.index == first.index);
    assert(second.generation > first.generation);

    ReaperHyrEvent event;
    assert(reaper_hyr_event_pop(&storage.world, &event) == REAPER_HYR_OK);
    assert(event.kind == REAPER_HYR_EVENT_ENTITY_CREATED && event.sequence == 1U);
    assert(reaper_hyr_event_pop(&storage.world, &event) == REAPER_HYR_OK);
    assert(event.kind == REAPER_HYR_EVENT_ENTITY_DESTROYED && event.sequence == 2U);
    assert(reaper_hyr_event_pop(&storage.world, &event) == REAPER_HYR_OK);
    assert(event.kind == REAPER_HYR_EVENT_ENTITY_CREATED && event.sequence == 3U);
    assert(reaper_hyr_event_pop(&storage.world, &event) == REAPER_HYR_QUEUE_EMPTY);
}

static void test_atomic_capacity_and_overflow_guards(void) {
    TestStorage storage = { 0 };
    init_world(&storage, REAPER_HYR_MODE_3D, 2U);
    ReaperHyrEntityHandle handle = create_one(&storage, 0, 0, 0);
    assert(reaper_hyr_velocity_set(&storage.world, handle,
        (ReaperHyrVec3Q16){ REAPER_HYR_Q16_ONE, 0, 0 }) == REAPER_HYR_OK);
    uint32_t steps = 99U;
    double alpha = 99.0;
    assert(reaper_hyr_advance(&storage.world, UINT64_C(16666667), &steps, &alpha) == REAPER_HYR_QUEUE_FULL);
    assert(storage.world.tick_index == 0U);
    ReaperHyrTransformQ16 transform;
    ReaperHyrVec3Q16 velocity;
    assert(reaper_hyr_entity_read(&storage.world, handle, &transform, &velocity) == REAPER_HYR_OK);
    assert(transform.position.x == 0);

    TestStorage overflow = { 0 };
    init_world(&overflow, REAPER_HYR_MODE_3D, 16U);
    ReaperHyrEntityHandle edge = create_one(&overflow, INT32_MAX, 0, 0);
    assert(reaper_hyr_velocity_set(&overflow.world, edge,
        (ReaperHyrVec3Q16){ 1, 0, 0 }) == REAPER_HYR_OK);
    assert(reaper_hyr_advance(&overflow.world, UINT64_C(16666667), &steps, &alpha) == REAPER_HYR_OVERFLOW);
    assert(overflow.world.tick_index == 0U);
    assert(reaper_hyr_entity_read(&overflow.world, edge, &transform, &velocity) == REAPER_HYR_OK);
    assert(transform.position.x == INT32_MAX);
    assert(reaper_hyr_advance(&overflow.world, REAPER_HYR_MAX_FRAME_DELTA_NS + 1U,
        &steps, &alpha) == REAPER_HYR_OUT_OF_RANGE);
}

static void test_deterministic_state_hash(void) {
    TestStorage left = { 0 };
    TestStorage right = { 0 };
    init_world(&left, REAPER_HYR_MODE_2_5D, 16U);
    init_world(&right, REAPER_HYR_MODE_2_5D, 16U);
    ReaperHyrEntityHandle left_handle = create_one(&left, 3, 5, 8);
    ReaperHyrEntityHandle right_handle = create_one(&right, 3, 5, 8);
    ReaperHyrVec3Q16 velocity = { 100, -50, 0 };
    assert(reaper_hyr_velocity_set(&left.world, left_handle, velocity) == REAPER_HYR_OK);
    assert(reaper_hyr_velocity_set(&right.world, right_handle, velocity) == REAPER_HYR_OK);
    uint32_t steps = 0U;
    double alpha = 0.0;
    const uint64_t frames[] = { 1000000U, 9000000U, 16666667U, 33333333U };
    for (size_t i = 0U; i < sizeof frames / sizeof frames[0]; ++i) {
        assert(reaper_hyr_advance(&left.world, frames[i], &steps, &alpha) == REAPER_HYR_OK);
        assert(reaper_hyr_advance(&right.world, frames[i], &steps, &alpha) == REAPER_HYR_OK);
        assert(reaper_hyr_state_hash(&left.world) == reaper_hyr_state_hash(&right.world));
    }
}

static void test_invalid_configuration(void) {
    TestStorage storage = { 0 };
    ReaperHyrWorldConfig config = { (ReaperHyrMode)9, 1U, 60U, 4U, 50000000U };
    assert(reaper_hyr_world_init(&storage.world, &config,
        storage.slots, storage.transforms, storage.velocities, 4U,
        storage.events, 16U) == REAPER_HYR_INVALID_MODE);
    config.mode = REAPER_HYR_MODE_2D;
    config.tick_rate_hz = 0U;
    assert(reaper_hyr_world_init(&storage.world, &config,
        storage.slots, storage.transforms, storage.velocities, 4U,
        storage.events, 16U) == REAPER_HYR_OUT_OF_RANGE);
}

int main(void) {
    test_fixed_tick_and_2d_plane();
    test_25d_depth_and_3d_volume();
    test_generation_handles_and_event_order();
    test_atomic_capacity_and_overflow_guards();
    test_deterministic_state_hash();
    test_invalid_configuration();
    puts("HopeYouRise core tests passed.");
    return 0;
}
