#include "hyr/hyr_scene.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

#define HYR_SCENE_Q16_ONE INT32_C(65536)

static int32_t no_parent_generation(void)
{
    return 0;
}

static int scene_handle_valid(const HyrScene *scene, HyrSceneHandle handle)
{
    const HyrSceneNode *node;
    if (scene == NULL || handle.slot >= HYR_SCENE_MAX_NODES || handle.generation == 0u) {
        return 0;
    }
    node = &scene->nodes[handle.slot];
    return node->active == 1u && node->generation == handle.generation;
}

static HyrSceneStatus q16_ratio(int64_t numerator, int64_t denominator, int32_t *out)
{
    int64_t value;
    if (out == NULL || denominator == 0) {
        return HYR_SCENE_INVALID;
    }
    if (numerator > INT64_MAX / HYR_SCENE_Q16_ONE ||
        numerator < INT64_MIN / HYR_SCENE_Q16_ONE) {
        return HYR_SCENE_OVERFLOW;
    }
    value = (numerator * HYR_SCENE_Q16_ONE) / denominator;
    if (value < INT32_MIN || value > INT32_MAX) {
        return HYR_SCENE_OVERFLOW;
    }
    *out = (int32_t)value;
    return HYR_SCENE_OK;
}

void hyr_mat4_identity(HyrMat4 *out)
{
    size_t i;
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    for (i = 0u; i < 4u; ++i) {
        out->m[i * 5u] = HYR_SCENE_Q16_ONE;
    }
}

HyrSceneStatus hyr_mat4_multiply(
    const HyrMat4 *left, const HyrMat4 *right, HyrMat4 *out)
{
    HyrMat4 result;
    size_t row;
    size_t column;
    size_t k;

    if (left == NULL || right == NULL || out == NULL) {
        return HYR_SCENE_INVALID;
    }

    for (row = 0u; row < 4u; ++row) {
        for (column = 0u; column < 4u; ++column) {
            int64_t sum = 0;
            for (k = 0u; k < 4u; ++k) {
                const int64_t product =
                    ((int64_t)left->m[row * 4u + k] *
                     (int64_t)right->m[k * 4u + column]) /
                    HYR_SCENE_Q16_ONE;
                sum += product;
            }
            if (sum < INT32_MIN || sum > INT32_MAX) {
                return HYR_SCENE_OVERFLOW;
            }
            result.m[row * 4u + column] = (int32_t)sum;
        }
    }

    *out = result;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_mat4_transform_point(
    const HyrMat4 *matrix, HyrVec3 point, HyrVec3 *out)
{
    const int32_t input[4] = {
        point.x, point.y, point.z, HYR_SCENE_Q16_ONE
    };
    int32_t projected[4];
    size_t row;
    size_t column;

    if (matrix == NULL || out == NULL) {
        return HYR_SCENE_INVALID;
    }

    for (row = 0u; row < 4u; ++row) {
        int64_t sum = 0;
        for (column = 0u; column < 4u; ++column) {
            sum += ((int64_t)matrix->m[row * 4u + column] *
                    (int64_t)input[column]) / HYR_SCENE_Q16_ONE;
        }
        if (sum < INT32_MIN || sum > INT32_MAX) {
            return HYR_SCENE_OVERFLOW;
        }
        projected[row] = (int32_t)sum;
    }

    if (projected[3] <= 0) {
        return HYR_SCENE_INVALID;
    }

    {
        const int64_t x = ((int64_t)projected[0] * HYR_SCENE_Q16_ONE) / projected[3];
        const int64_t y = ((int64_t)projected[1] * HYR_SCENE_Q16_ONE) / projected[3];
        const int64_t z = ((int64_t)projected[2] * HYR_SCENE_Q16_ONE) / projected[3];
        if (x < INT32_MIN || x > INT32_MAX ||
            y < INT32_MIN || y > INT32_MAX ||
            z < INT32_MIN || z > INT32_MAX) {
            return HYR_SCENE_OVERFLOW;
        }
        out->x = (int32_t)x;
        out->y = (int32_t)y;
        out->z = (int32_t)z;
    }

    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_projection_orthographic(
    int32_t left, int32_t right, int32_t bottom, int32_t top,
    int32_t near_plane, int32_t far_plane, HyrMat4 *out)
{
    HyrMat4 result;
    HyrSceneStatus status;

    if (out == NULL || right <= left || top <= bottom || far_plane <= near_plane) {
        return HYR_SCENE_INVALID;
    }

    hyr_mat4_identity(&result);
    status = q16_ratio((int64_t)2 * HYR_SCENE_Q16_ONE, (int64_t)right - left, &result.m[0]);
    if (status != HYR_SCENE_OK) return status;
    status = q16_ratio((int64_t)2 * HYR_SCENE_Q16_ONE, (int64_t)top - bottom, &result.m[5]);
    if (status != HYR_SCENE_OK) return status;
    status = q16_ratio(HYR_SCENE_Q16_ONE, (int64_t)far_plane - near_plane, &result.m[10]);
    if (status != HYR_SCENE_OK) return status;
    status = q16_ratio(-((int64_t)right + left), (int64_t)right - left, &result.m[3]);
    if (status != HYR_SCENE_OK) return status;
    status = q16_ratio(-((int64_t)top + bottom), (int64_t)top - bottom, &result.m[7]);
    if (status != HYR_SCENE_OK) return status;
    status = q16_ratio(-(int64_t)near_plane, (int64_t)far_plane - near_plane, &result.m[11]);
    if (status != HYR_SCENE_OK) return status;

    *out = result;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_projection_perspective(
    int32_t focal_length, int32_t aspect, int32_t near_plane,
    int32_t far_plane, HyrMat4 *out)
{
    HyrMat4 result;
    HyrSceneStatus status;

    if (out == NULL || focal_length <= 0 || aspect <= 0 ||
        near_plane <= 0 || far_plane <= near_plane) {
        return HYR_SCENE_INVALID;
    }

    memset(&result, 0, sizeof(result));
    status = q16_ratio((int64_t)focal_length, aspect, &result.m[0]);
    if (status != HYR_SCENE_OK) return status;
    result.m[5] = focal_length;
    status = q16_ratio((int64_t)far_plane, (int64_t)far_plane - near_plane, &result.m[10]);
    if (status != HYR_SCENE_OK) return status;
    status = q16_ratio(
        -((int64_t)near_plane * far_plane) / HYR_SCENE_Q16_ONE,
        (int64_t)far_plane - near_plane, &result.m[11]
    );
    if (status != HYR_SCENE_OK) return status;
    result.m[14] = HYR_SCENE_Q16_ONE;
    *out = result;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_init(HyrScene *scene)
{
    size_t i;
    if (scene == NULL) {
        return HYR_SCENE_INVALID;
    }
    memset(scene, 0, sizeof(*scene));
    for (i = 0u; i < HYR_SCENE_MAX_NODES; ++i) {
        scene->nodes[i].generation = 1u;
        scene->nodes[i].parent.slot = HYR_SCENE_NO_PARENT;
        scene->nodes[i].parent.generation = no_parent_generation();
        hyr_mat4_identity(&scene->nodes[i].local);
        hyr_mat4_identity(&scene->nodes[i].world);
    }
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_create(HyrScene *scene, HyrSceneHandle *out)
{
    uint32_t i;
    if (scene == NULL || out == NULL || scene->count > HYR_SCENE_MAX_NODES) {
        return HYR_SCENE_INVALID;
    }

    for (i = 0u; i < HYR_SCENE_MAX_NODES; ++i) {
        HyrSceneNode *node = &scene->nodes[i];
        if (node->active == 0u && node->generation != UINT32_MAX) {
            node->active = 1u;
            node->parent.slot = HYR_SCENE_NO_PARENT;
            node->parent.generation = 0u;
            hyr_mat4_identity(&node->local);
            hyr_mat4_identity(&node->world);
            ++scene->count;
            out->slot = i;
            out->generation = node->generation;
            return HYR_SCENE_OK;
        }
    }
    return HYR_SCENE_CAPACITY;
}

HyrSceneStatus hyr_scene_destroy(HyrScene *scene, HyrSceneHandle handle)
{
    uint32_t i;
    HyrSceneNode *node;

    if (!scene_handle_valid(scene, handle)) {
        return HYR_SCENE_STALE;
    }
    node = &scene->nodes[handle.slot];

    for (i = 0u; i < HYR_SCENE_MAX_NODES; ++i) {
        const HyrSceneNode *candidate = &scene->nodes[i];
        if (candidate->active == 1u && candidate->parent.slot == handle.slot &&
            candidate->parent.generation == handle.generation) {
            return HYR_SCENE_HAS_CHILDREN;
        }
    }

    memset(&node->local, 0, sizeof(node->local));
    memset(&node->world, 0, sizeof(node->world));
    node->parent.slot = HYR_SCENE_NO_PARENT;
    node->parent.generation = 0u;
    if (node->generation == UINT32_MAX - 1u) {
        node->generation = UINT32_MAX;
        node->active = 2u;
    } else {
        ++node->generation;
        node->active = 0u;
    }
    --scene->count;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_set_local(
    HyrScene *scene, HyrSceneHandle handle, const HyrMat4 *local)
{
    if (local == NULL) {
        return HYR_SCENE_INVALID;
    }
    if (!scene_handle_valid(scene, handle)) {
        return HYR_SCENE_STALE;
    }
    scene->nodes[handle.slot].local = *local;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_set_parent(
    HyrScene *scene, HyrSceneHandle child, const HyrSceneHandle *parent)
{
    HyrSceneHandle cursor;
    uint32_t visited = 0u;

    if (!scene_handle_valid(scene, child)) {
        return HYR_SCENE_STALE;
    }
    if (parent == NULL) {
        scene->nodes[child.slot].parent.slot = HYR_SCENE_NO_PARENT;
        scene->nodes[child.slot].parent.generation = 0u;
        return HYR_SCENE_OK;
    }
    if (!scene_handle_valid(scene, *parent)) {
        return HYR_SCENE_STALE;
    }
    if (parent->slot == child.slot && parent->generation == child.generation) {
        return HYR_SCENE_CYCLE;
    }

    cursor = *parent;
    while (cursor.slot != HYR_SCENE_NO_PARENT) {
        const HyrSceneNode *node;
        if (++visited > HYR_SCENE_MAX_NODES) {
            return HYR_SCENE_CYCLE;
        }
        if (!scene_handle_valid(scene, cursor)) {
            return HYR_SCENE_STALE;
        }
        if (cursor.slot == child.slot && cursor.generation == child.generation) {
            return HYR_SCENE_CYCLE;
        }
        node = &scene->nodes[cursor.slot];
        cursor = node->parent;
    }

    scene->nodes[child.slot].parent = *parent;
    return HYR_SCENE_OK;
}

static HyrSceneStatus evaluate_node(
    const HyrScene *scene, uint32_t slot, uint8_t *state, HyrMat4 *worlds)
{
    const HyrSceneNode *node = &scene->nodes[slot];
    HyrSceneStatus status;

    if (state[slot] == 2u) {
        return HYR_SCENE_OK;
    }
    if (state[slot] == 1u) {
        return HYR_SCENE_CYCLE;
    }
    if (node->active != 1u) {
        return HYR_SCENE_STALE;
    }

    state[slot] = 1u;
    if (node->parent.slot == HYR_SCENE_NO_PARENT) {
        worlds[slot] = node->local;
    } else {
        if (!scene_handle_valid(scene, node->parent)) {
            return HYR_SCENE_STALE;
        }
        status = evaluate_node(scene, node->parent.slot, state, worlds);
        if (status != HYR_SCENE_OK) {
            return status;
        }
        status = hyr_mat4_multiply(&worlds[node->parent.slot], &node->local, &worlds[slot]);
        if (status != HYR_SCENE_OK) {
            return status;
        }
    }
    state[slot] = 2u;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_evaluate(HyrScene *scene)
{
    HyrMat4 worlds[HYR_SCENE_MAX_NODES];
    uint8_t state[HYR_SCENE_MAX_NODES];
    uint32_t i;
    uint32_t active_count = 0u;

    if (scene == NULL || scene->count > HYR_SCENE_MAX_NODES) {
        return HYR_SCENE_INVALID;
    }
    memset(state, 0, sizeof(state));

    for (i = 0u; i < HYR_SCENE_MAX_NODES; ++i) {
        if (scene->nodes[i].active == 1u) {
            HyrSceneStatus status = evaluate_node(scene, i, state, worlds);
            if (status != HYR_SCENE_OK) {
                return status;
            }
            ++active_count;
        } else if (scene->nodes[i].active > 2u) {
            return HYR_SCENE_INVALID;
        }
    }
    if (active_count != scene->count) {
        return HYR_SCENE_INVALID;
    }

    for (i = 0u; i < HYR_SCENE_MAX_NODES; ++i) {
        if (scene->nodes[i].active == 1u) {
            scene->nodes[i].world = worlds[i];
        }
    }
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_get_world(
    const HyrScene *scene, HyrSceneHandle handle, HyrMat4 *out)
{
    if (out == NULL) {
        return HYR_SCENE_INVALID;
    }
    if (!scene_handle_valid(scene, handle)) {
        return HYR_SCENE_STALE;
    }
    *out = scene->nodes[handle.slot].world;
    return HYR_SCENE_OK;
}
