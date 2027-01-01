#include "hyr/hyr_animation.h"
#include "hyr/hyr_collision.h"
#include "hyr/hyr_scene.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define Q16 INT32_C(65536)

static HyrMat4 translation(int32_t x, int32_t y, int32_t z)
{
    HyrMat4 matrix;
    hyr_mat4_identity(&matrix);
    matrix.m[3] = x;
    matrix.m[7] = y;
    matrix.m[11] = z;
    return matrix;
}

static void test_matrix_and_projection(void)
{
    HyrMat4 parent = translation(10 * Q16, 2 * Q16, 0);
    HyrMat4 child = translation(2 * Q16, 3 * Q16, 4 * Q16);
    HyrMat4 composed;
    HyrVec3 point = {0, 0, 0};
    HyrVec3 result;

    assert(hyr_mat4_multiply(&parent, &child, &composed) == HYR_SCENE_OK);
    assert(hyr_mat4_transform_point(&composed, point, &result) == HYR_SCENE_OK);
    assert(result.x == 12 * Q16);
    assert(result.y == 5 * Q16);
    assert(result.z == 4 * Q16);

    {
        HyrMat4 projection;
        HyrVec3 projected;
        assert(hyr_projection_orthographic(
            -Q16, Q16, -Q16, Q16, Q16, 10 * Q16, &projection
        ) == HYR_SCENE_OK);
        assert(hyr_mat4_transform_point(&projection, (HyrVec3){Q16, Q16, Q16}, &projected)
            == HYR_SCENE_OK);
        assert(projected.x == Q16);
        assert(projected.y == Q16);
        assert(projected.z == 0);

        assert(hyr_projection_perspective(
            Q16, Q16, Q16, 10 * Q16, &projection
        ) == HYR_SCENE_OK);
        assert(hyr_mat4_transform_point(
            &projection, (HyrVec3){Q16 / 2, Q16 / 4, 2 * Q16}, &projected
        ) == HYR_SCENE_OK);
        assert(projected.x == Q16 / 4);
        assert(projected.y == Q16 / 8);
        assert(projected.z > 0 && projected.z < Q16);
        assert(hyr_projection_perspective(
            Q16, 2 * Q16, Q16, 10 * Q16, &projection
        ) == HYR_SCENE_OK);
        assert(projection.m[0] == Q16 / 2);
        assert(projection.m[5] == Q16);
        assert(hyr_projection_perspective(Q16, 0, Q16, 10 * Q16, &projection)
            == HYR_SCENE_INVALID);
    }

    {
        HyrMat4 huge = translation(INT32_MAX, 0, 0);
        HyrMat4 one = translation(Q16, 0, 0);
        HyrMat4 unchanged;
        memset(&unchanged, 0x5a, sizeof(unchanged));
        assert(hyr_mat4_multiply(&huge, &one, &unchanged) == HYR_SCENE_OVERFLOW);
    }
}

static void test_scene_graph(void)
{
    HyrScene scene;
    HyrSceneHandle root;
    HyrSceneHandle child;
    HyrSceneHandle grandchild;
    HyrMat4 local;
    HyrMat4 world;
    HyrVec3 point = {0, 0, 0};
    HyrVec3 result;

    assert(hyr_scene_init(&scene) == HYR_SCENE_OK);
    assert(hyr_scene_create(&scene, &root) == HYR_SCENE_OK);
    assert(hyr_scene_create(&scene, &child) == HYR_SCENE_OK);
    assert(hyr_scene_create(&scene, &grandchild) == HYR_SCENE_OK);

    local = translation(8 * Q16, 0, 0);
    assert(hyr_scene_set_local(&scene, root, &local) == HYR_SCENE_OK);
    local = translation(2 * Q16, 0, 0);
    assert(hyr_scene_set_local(&scene, child, &local) == HYR_SCENE_OK);
    local = translation(1 * Q16, 0, 0);
    assert(hyr_scene_set_local(&scene, grandchild, &local) == HYR_SCENE_OK);

    assert(hyr_scene_set_parent(&scene, child, &root) == HYR_SCENE_OK);
    assert(hyr_scene_set_parent(&scene, grandchild, &child) == HYR_SCENE_OK);
    assert(hyr_scene_set_parent(&scene, root, &grandchild) == HYR_SCENE_CYCLE);
    assert(hyr_scene_evaluate(&scene) == HYR_SCENE_OK);

    assert(hyr_scene_get_world(&scene, grandchild, &world) == HYR_SCENE_OK);
    assert(hyr_mat4_transform_point(&world, point, &result) == HYR_SCENE_OK);
    assert(result.x == 11 * Q16);

    assert(hyr_scene_destroy(&scene, child) == HYR_SCENE_HAS_CHILDREN);
    assert(hyr_scene_set_parent(&scene, grandchild, NULL) == HYR_SCENE_OK);
    assert(hyr_scene_destroy(&scene, child) == HYR_SCENE_OK);
    assert(hyr_scene_get_world(&scene, child, &world) == HYR_SCENE_STALE);

    /* Evaluation must not partially publish a parent if a descendant overflows. */
    {
        HyrScene overflow_scene;
        HyrSceneHandle parent;
        HyrSceneHandle leaf;
        HyrMat4 before;
        HyrMat4 huge = translation(INT32_MAX - 5, 0, 0);
        HyrMat4 step = translation(20, 0, 0);

        assert(hyr_scene_init(&overflow_scene) == HYR_SCENE_OK);
        assert(hyr_scene_create(&overflow_scene, &parent) == HYR_SCENE_OK);
        assert(hyr_scene_create(&overflow_scene, &leaf) == HYR_SCENE_OK);
        assert(hyr_scene_set_local(&overflow_scene, parent, &huge) == HYR_SCENE_OK);
        assert(hyr_scene_set_local(&overflow_scene, leaf, &step) == HYR_SCENE_OK);
        assert(hyr_scene_set_parent(&overflow_scene, leaf, &parent) == HYR_SCENE_OK);
        assert(hyr_scene_get_world(&overflow_scene, parent, &before) == HYR_SCENE_OK);
        assert(hyr_scene_evaluate(&overflow_scene) == HYR_SCENE_OVERFLOW);
        assert(hyr_scene_get_world(&overflow_scene, parent, &world) == HYR_SCENE_OK);
        assert(memcmp(&before, &world, sizeof(before)) == 0);
    }
}

static void test_collision_contacts(void)
{
    const HyrAabb3 left = {
        {-Q16, -Q16, -Q16},
        {Q16, Q16, Q16}
    };
    const HyrAabb3 right = {
        {Q16 / 2, -Q16 / 2, -Q16 / 2},
        {2 * Q16, Q16 / 2, Q16 / 2}
    };
    const HyrAabb3 apart = {
        {3 * Q16, 0, 0},
        {4 * Q16, Q16, Q16}
    };
    HyrContact3 contact;
    int intersects = 0;

    assert(hyr_aabb3_validate(&left) == HYR_COLLISION_OK);
    assert(hyr_aabb3_intersects(&left, &right, &intersects) == HYR_COLLISION_OK);
    assert(intersects == 1);
    assert(hyr_aabb3_contact(&left, &right, &contact) == HYR_COLLISION_OK);
    assert(contact.axis == 0u);
    assert(contact.normal.x == Q16);
    assert(contact.penetration == Q16 / 2);

    assert(hyr_aabb3_intersects(&left, &apart, &intersects) == HYR_COLLISION_OK);
    assert(intersects == 0);
    assert(hyr_aabb3_contact(&left, &apart, &contact) == HYR_COLLISION_NO_CONTACT);

    {
        const HyrAabb3 invalid = {{2, 0, 0}, {1, 1, 1}};
        assert(hyr_aabb3_validate(&invalid) == HYR_COLLISION_INVALID);
    }
    {
        const HyrAabb3 huge_left = {{INT32_MIN, INT32_MIN, INT32_MIN}, {INT32_MAX, INT32_MAX, INT32_MAX}};
        const HyrAabb3 huge_right = {{INT32_MIN, INT32_MIN, INT32_MIN}, {INT32_MAX, INT32_MAX, INT32_MAX}};
        assert(hyr_aabb3_contact(&huge_left, &huge_right, &contact)
            == HYR_COLLISION_OVERFLOW);
    }
}

static void test_animation_clock(void)
{
    const uint32_t frames[] = {10u, 20u, 30u};
    const uint32_t events[] = {0u, 1u, 2u};
    const HyrAnimClip once = {
        frames, events, 3u, 1u, (uint8_t)HYR_ANIM_ONCE, 0u
    };
    HyrAnimPlayer player;
    HyrAnimEvent output[4];
    size_t count = 0u;

    assert(hyr_anim_clip_validate(&once) == HYR_ANIM_OK);
    assert(hyr_anim_player_init(&once, &player) == HYR_ANIM_OK);
    assert(hyr_anim_current_frame_id(&once, &player) == 10u);

    {
        const HyrAnimPlayer before = player;
        memset(output, 0x5a, sizeof(output));
        assert(hyr_anim_advance(&once, &player, 2u, output, 1u, &count)
            == HYR_ANIM_BUFFER_SMALL);
        assert(count == 2u);
        assert(memcmp(&before, &player, sizeof(before)) == 0);
        assert(output[0].frame_index == UINT32_C(0x5a5a5a5a));
    }

    assert(hyr_anim_advance(&once, &player, 2u, output, 4u, &count) == HYR_ANIM_OK);
    assert(count == 2u);
    assert(output[0].frame_index == 1u && output[0].event_mask == 1u);
    assert(output[1].frame_index == 2u && output[1].event_mask == 2u);
    assert(hyr_anim_current_frame_id(&once, &player) == 30u);
    assert(hyr_anim_advance(&once, &player, 1u, output, 4u, &count) == HYR_ANIM_FINISHED);
    assert(player.finished == 1u && player.frame_index == 2u);

    {
        const HyrAnimClip loop = {
            frames, events, 3u, 1u, (uint8_t)HYR_ANIM_LOOP, 0u
        };
        assert(hyr_anim_player_init(&loop, &player) == HYR_ANIM_OK);
        assert(hyr_anim_advance(&loop, &player, 3u, output, 4u, &count) == HYR_ANIM_OK);
        assert(player.frame_index == 0u);
        assert(count == 2u);
    }

    {
        const HyrAnimClip ping_pong = {
            frames, events, 3u, 1u, (uint8_t)HYR_ANIM_PING_PONG, 0u
        };
        assert(hyr_anim_player_init(&ping_pong, &player) == HYR_ANIM_OK);
        assert(hyr_anim_advance(&ping_pong, &player, 3u, output, 4u, &count) == HYR_ANIM_OK);
        assert(player.frame_index == 1u);
        assert(player.direction == -1);
        assert(count == 3u);
    }

    assert(hyr_anim_advance(&once, &player, HYR_ANIM_MAX_ADVANCE_TICKS + 1u,
        output, 4u, &count) == HYR_ANIM_INVALID);
}

int main(void)
{
    test_matrix_and_projection();
    test_scene_graph();
    test_collision_contacts();
    test_animation_clock();
    puts("HYR extended systems tests: PASS");
    return 0;
}
