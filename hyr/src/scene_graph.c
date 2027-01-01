#include "hyr/hyr_scene.h"

#include <limits.h>
#include <string.h>

#define HYR_SCENE_Q16_ONE INT32_C(65536)

static int32_t clamp_checked_q16(int64_t value, int *overflow) {
    if (value > INT32_MAX || value < INT32_MIN) {
        *overflow = 1;
        return 0;
    }
    return (int32_t)value;
}

static int64_t q16_multiply(int32_t left, int32_t right) {
    return ((int64_t)left * (int64_t)right) / HYR_SCENE_Q16_ONE;
}

static int64_t q16_divide(int64_t numerator, int64_t denominator) {
    return (numerator * HYR_SCENE_Q16_ONE) / denominator;
}

static int valid_handle(const HyrScene *scene, HyrSceneHandle handle) {
    const HyrSceneNode *node;
    if (scene == NULL || handle.index >= HYR_SCENE_MAX_NODES ||
        handle.generation == 0u) return 0;
    node = &scene->nodes[handle.index];
    return node->active == 1u && node->generation == handle.generation;
}

HyrSceneStatus hyr_mat4_identity(HyrMat4 *out_matrix) {
    uint32_t index;
    if (out_matrix == NULL) return HYR_SCENE_INVALID;
    memset(out_matrix, 0, sizeof(*out_matrix));
    for (index = 0u; index < 4u; ++index) {
        out_matrix->m[index * 4u + index] = HYR_SCENE_Q16_ONE;
    }
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_mat4_multiply(
    const HyrMat4 *left, const HyrMat4 *right, HyrMat4 *out_matrix) {
    HyrMat4 result;
    uint32_t row;
    uint32_t column;
    if (left == NULL || right == NULL || out_matrix == NULL) {
        return HYR_SCENE_INVALID;
    }
    for (row = 0u; row < 4u; ++row) {
        for (column = 0u; column < 4u; ++column) {
            int64_t sum = 0;
            uint32_t inner;
            for (inner = 0u; inner < 4u; ++inner) {
                sum += q16_multiply(
                    left->m[row * 4u + inner],
                    right->m[inner * 4u + column]);
            }
            if (sum > INT32_MAX || sum < INT32_MIN) return HYR_SCENE_OVERFLOW;
            result.m[row * 4u + column] = (int32_t)sum;
        }
    }
    *out_matrix = result;
    return HYR_SCENE_OK;
}

static HyrSceneStatus transform_component(
    const HyrMat4 *matrix,
    uint32_t row,
    HyrVec3 point,
    int32_t *out_value) {
    const int32_t values[4] = {point.x, point.y, point.z, HYR_SCENE_Q16_ONE};
    int64_t transformed = 0;
    uint32_t column;
    for (column = 0u; column < 4u; ++column) {
        transformed += q16_multiply(matrix->m[row * 4u + column], values[column]);
    }
    if (transformed > INT32_MAX || transformed < INT32_MIN) {
        return HYR_SCENE_OVERFLOW;
    }
    *out_value = (int32_t)transformed;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_mat4_transform_point(
    const HyrMat4 *matrix, HyrVec3 point, HyrVec3 *out_point) {
    HyrVec3 result;
    int32_t homogeneous_w;
    int64_t numerator;
    if (matrix == NULL || out_point == NULL) return HYR_SCENE_INVALID;
    if (transform_component(matrix, 0u, point, &result.x) != HYR_SCENE_OK ||
        transform_component(matrix, 1u, point, &result.y) != HYR_SCENE_OK ||
        transform_component(matrix, 2u, point, &result.z) != HYR_SCENE_OK ||
        transform_component(matrix, 3u, point, &homogeneous_w) != HYR_SCENE_OK) {
        return HYR_SCENE_OVERFLOW;
    }
    if (homogeneous_w == 0) return HYR_SCENE_INVALID;
    if (homogeneous_w != HYR_SCENE_Q16_ONE) {
        if ((int64_t)result.x > INT64_MAX / HYR_SCENE_Q16_ONE ||
            (int64_t)result.x < INT64_MIN / HYR_SCENE_Q16_ONE ||
            (int64_t)result.y > INT64_MAX / HYR_SCENE_Q16_ONE ||
            (int64_t)result.y < INT64_MIN / HYR_SCENE_Q16_ONE ||
            (int64_t)result.z > INT64_MAX / HYR_SCENE_Q16_ONE ||
            (int64_t)result.z < INT64_MIN / HYR_SCENE_Q16_ONE) {
            return HYR_SCENE_OVERFLOW;
        }
        numerator = (int64_t)result.x * HYR_SCENE_Q16_ONE;
        result.x = clamp_checked_q16(numerator / homogeneous_w, &(int){0});
        numerator = (int64_t)result.y * HYR_SCENE_Q16_ONE;
        result.y = clamp_checked_q16(numerator / homogeneous_w, &(int){0});
        numerator = (int64_t)result.z * HYR_SCENE_Q16_ONE;
        result.z = clamp_checked_q16(numerator / homogeneous_w, &(int){0});
    }
    *out_point = result;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_projection_orthographic(
    int32_t left, int32_t right, int32_t bottom, int32_t top,
    int32_t near_plane, int32_t far_plane, HyrMat4 *out_matrix) {
    HyrMat4 result;
    int64_t horizontal_range = (int64_t)right - left;
    int64_t vertical_range = (int64_t)top - bottom;
    int64_t depth_range = (int64_t)far_plane - near_plane;
    int overflow = 0;
    if (out_matrix == NULL || horizontal_range <= 0 || vertical_range <= 0 ||
        near_plane < 0 || depth_range <= 0) return HYR_SCENE_INVALID;

    (void)hyr_mat4_identity(&result);
    result.m[0] = clamp_checked_q16(q16_divide(2LL * HYR_SCENE_Q16_ONE,
                                               horizontal_range), &overflow);
    result.m[3] = clamp_checked_q16(
        q16_divide(-((int64_t)right + left), horizontal_range), &overflow);
    result.m[5] = clamp_checked_q16(q16_divide(2LL * HYR_SCENE_Q16_ONE,
                                               vertical_range), &overflow);
    result.m[7] = clamp_checked_q16(
        q16_divide(-((int64_t)top + bottom), vertical_range), &overflow);
    result.m[10] = clamp_checked_q16(q16_divide(HYR_SCENE_Q16_ONE,
                                                 depth_range), &overflow);
    result.m[11] = clamp_checked_q16(-q16_divide(near_plane, depth_range), &overflow);
    if (overflow != 0) return HYR_SCENE_OVERFLOW;
    *out_matrix = result;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_projection_perspective(
    int32_t vertical_scale, int32_t aspect,
    int32_t near_plane, int32_t far_plane, HyrMat4 *out_matrix) {
    HyrMat4 result;
    int64_t depth_range = (int64_t)far_plane - near_plane;
    int64_t depth_offset;
    if (out_matrix == NULL || vertical_scale <= 0 || aspect <= 0 ||
        near_plane <= 0 || depth_range <= 0) return HYR_SCENE_INVALID;
    (void)hyr_mat4_identity(&result);
    result.m[0] = (int32_t)q16_divide(vertical_scale, aspect);
    if (q16_divide(vertical_scale, aspect) > INT32_MAX ||
        q16_divide(vertical_scale, aspect) < INT32_MIN) return HYR_SCENE_OVERFLOW;
    result.m[5] = vertical_scale;
    result.m[10] = (int32_t)q16_divide(far_plane, depth_range);
    if (q16_divide(far_plane, depth_range) > INT32_MAX ||
        q16_divide(far_plane, depth_range) < INT32_MIN) return HYR_SCENE_OVERFLOW;
    depth_offset = ((int64_t)far_plane * near_plane) / depth_range;
    if (depth_offset > INT32_MAX || depth_offset < INT32_MIN) return HYR_SCENE_OVERFLOW;
    result.m[11] = -(int32_t)depth_offset;
    result.m[14] = HYR_SCENE_Q16_ONE;
    result.m[15] = 0;
    *out_matrix = result;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_init(HyrScene *scene) {
    uint32_t index;
    if (scene == NULL) return HYR_SCENE_INVALID;
    memset(scene, 0, sizeof(*scene));
    for (index = 0u; index < HYR_SCENE_MAX_NODES; ++index) {
        scene->nodes[index].generation = 1u;
        (void)hyr_mat4_identity(&scene->nodes[index].local);
        (void)hyr_mat4_identity(&scene->nodes[index].world);
    }
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_create(HyrScene *scene, HyrSceneHandle *out_handle) {
    uint32_t index;
    if (scene == NULL || out_handle == NULL) return HYR_SCENE_INVALID;
    for (index = 0u; index < HYR_SCENE_MAX_NODES; ++index) {
        HyrSceneNode *node = &scene->nodes[index];
        if (node->active != 1u) {
            uint32_t generation = node->generation == 0u ? 1u : node->generation;
            memset(node, 0, sizeof(*node));
            node->generation = generation;
            node->active = 1u;
            (void)hyr_mat4_identity(&node->local);
            (void)hyr_mat4_identity(&node->world);
            ++scene->active_count;
            out_handle->index = index;
            out_handle->generation = generation;
            return HYR_SCENE_OK;
        }
    }
    return HYR_SCENE_CAPACITY;
}

HyrSceneStatus hyr_scene_destroy(HyrScene *scene, HyrSceneHandle handle) {
    uint32_t index;
    HyrSceneNode *node;
    if (scene == NULL) return HYR_SCENE_INVALID;
    if (!valid_handle(scene, handle)) return HYR_SCENE_STALE;
    node = &scene->nodes[handle.index];
    for (index = 0u; index < HYR_SCENE_MAX_NODES; ++index) {
        const HyrSceneNode *candidate = &scene->nodes[index];
        if (candidate->active == 1u && candidate->has_parent == 1u &&
            candidate->parent.index == handle.index &&
            candidate->parent.generation == handle.generation) {
            return HYR_SCENE_HAS_CHILDREN;
        }
    }
    node->active = 0u;
    node->has_parent = 0u;
    node->generation = node->generation == UINT32_MAX ? 1u : node->generation + 1u;
    if (scene->active_count > 0u) --scene->active_count;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_set_local(
    HyrScene *scene, HyrSceneHandle handle, const HyrMat4 *local) {
    if (scene == NULL || local == NULL) return HYR_SCENE_INVALID;
    if (!valid_handle(scene, handle)) return HYR_SCENE_STALE;
    scene->nodes[handle.index].local = *local;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_set_parent(
    HyrScene *scene, HyrSceneHandle child, const HyrSceneHandle *parent) {
    HyrSceneHandle cursor;
    uint32_t depth = 0u;
    if (scene == NULL) return HYR_SCENE_INVALID;
    if (!valid_handle(scene, child)) return HYR_SCENE_STALE;
    if (parent == NULL) {
        scene->nodes[child.index].has_parent = 0u;
        return HYR_SCENE_OK;
    }
    if (!valid_handle(scene, *parent)) return HYR_SCENE_STALE;
    cursor = *parent;
    for (;;) {
        if (cursor.index == child.index && cursor.generation == child.generation) {
            return HYR_SCENE_CYCLE;
        }
        if (!valid_handle(scene, cursor)) return HYR_SCENE_STALE;
        if (scene->nodes[cursor.index].has_parent != 1u) break;
        cursor = scene->nodes[cursor.index].parent;
        ++depth;
        if (depth >= HYR_SCENE_MAX_NODES) return HYR_SCENE_CYCLE;
    }
    scene->nodes[child.index].parent = *parent;
    scene->nodes[child.index].has_parent = 1u;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_evaluate(HyrScene *scene) {
    HyrMat4 staged[HYR_SCENE_MAX_NODES];
    uint8_t computed[HYR_SCENE_MAX_NODES];
    uint32_t start;
    if (scene == NULL) return HYR_SCENE_INVALID;
    memset(computed, 0, sizeof(computed));

    for (start = 0u; start < HYR_SCENE_MAX_NODES; ++start) {
        uint32_t chain[HYR_SCENE_MAX_NODES];
        uint32_t chain_count = 0u;
        uint32_t cursor = start;
        if (scene->nodes[start].active != 1u || computed[start] != 0u) continue;

        while (computed[cursor] == 0u) {
            const HyrSceneNode *node = &scene->nodes[cursor];
            if (node->active != 1u || chain_count >= HYR_SCENE_MAX_NODES) {
                return HYR_SCENE_CYCLE;
            }
            chain[chain_count++] = cursor;
            if (node->has_parent != 1u) break;
            if (!valid_handle(scene, node->parent)) return HYR_SCENE_STALE;
            cursor = node->parent.index;
        }

        while (chain_count > 0u) {
            uint32_t node_index = chain[--chain_count];
            const HyrSceneNode *node = &scene->nodes[node_index];
            if (node->has_parent == 1u) {
                HyrSceneStatus status;
                if (computed[node->parent.index] == 0u) return HYR_SCENE_CYCLE;
                status = hyr_mat4_multiply(
                    &staged[node->parent.index], &node->local, &staged[node_index]);
                if (status != HYR_SCENE_OK) return status;
            } else {
                staged[node_index] = node->local;
            }
            computed[node_index] = 1u;
        }
    }

    for (start = 0u; start < HYR_SCENE_MAX_NODES; ++start) {
        if (scene->nodes[start].active == 1u) scene->nodes[start].world = staged[start];
    }
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_get_world(
    const HyrScene *scene, HyrSceneHandle handle, HyrMat4 *out_world) {
    if (scene == NULL || out_world == NULL) return HYR_SCENE_INVALID;
    if (!valid_handle(scene, handle)) return HYR_SCENE_STALE;
    *out_world = scene->nodes[handle.index].world;
    return HYR_SCENE_OK;
}

