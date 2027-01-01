#include "hyr/hyr_scene.h"

#include <limits.h>
#include <string.h>

static int add_i64_checked(int64_t left, int64_t right, int64_t *out)
{
    if (out == NULL || (right > 0 && left > INT64_MAX - right) ||
        (right < 0 && left < INT64_MIN - right)) return 0;
    *out = left + right;
    return 1;
}

static int q16_multiply(int32_t left, int32_t right, int32_t *out)
{
    int64_t value = ((int64_t)left * (int64_t)right) / HYR_Q16_ONE;
    if (out == NULL || value < INT32_MIN || value > INT32_MAX) return 0;
    *out = (int32_t)value;
    return 1;
}

static int q16_divide(int32_t numerator, int32_t denominator, int32_t *out)
{
    int64_t value;
    if (out == NULL || denominator == 0) return 0;
    value = ((int64_t)numerator * HYR_Q16_ONE) / denominator;
    if (value < INT32_MIN || value > INT32_MAX) return 0;
    *out = (int32_t)value;
    return 1;
}

static int q16_ratio(int64_t numerator, int64_t denominator, int32_t *out)
{
    int64_t scaled;
    if (denominator == 0 || out == NULL) return 0;
    if (numerator > INT64_MAX / HYR_Q16_ONE ||
        numerator < INT64_MIN / HYR_Q16_ONE) return 0;
    scaled = (numerator * HYR_Q16_ONE) / denominator;
    if (scaled < INT32_MIN || scaled > INT32_MAX) return 0;
    *out = (int32_t)scaled;
    return 1;
}

void hyr_mat4_identity(HyrMat4 *matrix)
{
    size_t index;
    if (matrix == NULL) return;
    memset(matrix, 0, sizeof(*matrix));
    for (index = 0u; index < 4u; ++index) {
        matrix->m[index * 4u + index] = HYR_Q16_ONE;
    }
}

HyrSceneStatus hyr_mat4_multiply(
    const HyrMat4 *left, const HyrMat4 *right, HyrMat4 *output)
{
    HyrMat4 staged;
    size_t row;
    size_t column;
    if (left == NULL || right == NULL || output == NULL) return HYR_SCENE_INVALID;
    for (row = 0u; row < 4u; ++row) {
        for (column = 0u; column < 4u; ++column) {
            int64_t sum = 0;
            size_t lane;
            for (lane = 0u; lane < 4u; ++lane) {
                int64_t product =
                    (int64_t)left->m[row * 4u + lane] *
                    (int64_t)right->m[lane * 4u + column];
                if (!add_i64_checked(sum, product, &sum)) return HYR_SCENE_OVERFLOW;
            }
            sum /= HYR_Q16_ONE;
            if (sum < INT32_MIN || sum > INT32_MAX) return HYR_SCENE_OVERFLOW;
            staged.m[row * 4u + column] = (int32_t)sum;
        }
    }
    *output = staged;
    return HYR_SCENE_OK;
}

static HyrSceneStatus transform_row(
    const HyrMat4 *matrix, size_t row, HyrVec3 point, int32_t *out_value)
{
    const int32_t values[4] = {point.x, point.y, point.z, HYR_Q16_ONE};
    int64_t sum = 0;
    size_t lane;
    for (lane = 0u; lane < 4u; ++lane) {
        int64_t product = (int64_t)matrix->m[row * 4u + lane] * values[lane];
        if (!add_i64_checked(sum, product, &sum)) return HYR_SCENE_OVERFLOW;
    }
    sum /= HYR_Q16_ONE;
    if (sum < INT32_MIN || sum > INT32_MAX) return HYR_SCENE_OVERFLOW;
    *out_value = (int32_t)sum;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_mat4_transform_point(
    const HyrMat4 *matrix, HyrVec3 point, HyrVec3 *output)
{
    HyrVec3 staged;
    int32_t homogeneous_w;
    HyrSceneStatus status;
    if (matrix == NULL || output == NULL) return HYR_SCENE_INVALID;
    status = transform_row(matrix, 0u, point, &staged.x);
    if (status != HYR_SCENE_OK) return status;
    status = transform_row(matrix, 1u, point, &staged.y);
    if (status != HYR_SCENE_OK) return status;
    status = transform_row(matrix, 2u, point, &staged.z);
    if (status != HYR_SCENE_OK) return status;
    status = transform_row(matrix, 3u, point, &homogeneous_w);
    if (status != HYR_SCENE_OK) return status;
    if (homogeneous_w == 0) return HYR_SCENE_INVALID;
    if (homogeneous_w != HYR_Q16_ONE) {
        if (!q16_divide(staged.x, homogeneous_w, &staged.x) ||
            !q16_divide(staged.y, homogeneous_w, &staged.y) ||
            !q16_divide(staged.z, homogeneous_w, &staged.z)) {
            return HYR_SCENE_OVERFLOW;
        }
    }
    *output = staged;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_projection_orthographic(
    int32_t left, int32_t right, int32_t bottom, int32_t top,
    int32_t near_plane, int32_t far_plane, HyrMat4 *output)
{
    HyrMat4 staged;
    int64_t width = (int64_t)right - left;
    int64_t height = (int64_t)top - bottom;
    int64_t depth = (int64_t)far_plane - near_plane;
    if (output == NULL || width <= 0 || height <= 0 || depth <= 0) {
        return HYR_SCENE_INVALID;
    }
    memset(&staged, 0, sizeof(staged));
    if (!q16_ratio(INT64_C(2) * HYR_Q16_ONE, width, &staged.m[0]) ||
        !q16_ratio(INT64_C(2) * HYR_Q16_ONE, height, &staged.m[5]) ||
        !q16_ratio(HYR_Q16_ONE, depth, &staged.m[10]) ||
        !q16_ratio(-((int64_t)right + left), width, &staged.m[3]) ||
        !q16_ratio(-((int64_t)top + bottom), height, &staged.m[7]) ||
        !q16_ratio(-(int64_t)near_plane, depth, &staged.m[11])) {
        return HYR_SCENE_OVERFLOW;
    }
    staged.m[15] = HYR_Q16_ONE;
    *output = staged;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_projection_perspective(
    int32_t vertical_scale, int32_t aspect, int32_t near_plane,
    int32_t far_plane, HyrMat4 *output)
{
    HyrMat4 staged;
    int32_t horizontal_scale;
    int32_t depth_q16;
    int32_t depth_scale;
    int32_t near_far_product;
    int32_t depth_offset;
    int64_t depth = (int64_t)far_plane - near_plane;
    if (output == NULL || vertical_scale <= 0 || aspect <= 0 ||
        near_plane <= 0 || depth <= 0 || depth > INT32_MAX) return HYR_SCENE_INVALID;
    depth_q16 = (int32_t)depth;
    if (!q16_divide(vertical_scale, aspect, &horizontal_scale) ||
        !q16_divide(far_plane, depth_q16, &depth_scale) ||
        !q16_multiply(near_plane, far_plane, &near_far_product) ||
        !q16_divide(near_far_product, depth_q16, &depth_offset) ||
        depth_offset == INT32_MIN) {
        return HYR_SCENE_OVERFLOW;
    }
    memset(&staged, 0, sizeof(staged));
    staged.m[0] = horizontal_scale;
    staged.m[5] = vertical_scale;
    staged.m[10] = depth_scale;
    staged.m[11] = -depth_offset;
    staged.m[14] = HYR_Q16_ONE;
    *output = staged;
    return HYR_SCENE_OK;
}

static HyrSceneStatus scene_resolve(
    const HyrScene *scene, HyrSceneHandle handle, const HyrSceneNode **out_node)
{
    const HyrSceneNode *node;
    if (scene == NULL || out_node == NULL) return HYR_SCENE_INVALID;
    if (handle.index >= HYR_SCENE_MAX_NODES || handle.generation == 0u) return HYR_SCENE_STALE;
    node = &scene->nodes[handle.index];
    if (node->active != 1u || node->generation != handle.generation) return HYR_SCENE_STALE;
    *out_node = node;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_init(HyrScene *scene)
{
    if (scene == NULL) return HYR_SCENE_INVALID;
    memset(scene, 0, sizeof(*scene));
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_create(HyrScene *scene, HyrSceneHandle *out_handle)
{
    uint32_t index;
    if (scene == NULL || out_handle == NULL) return HYR_SCENE_INVALID;
    for (index = 0u; index < HYR_SCENE_MAX_NODES; ++index) {
        HyrSceneNode *node = &scene->nodes[index];
        if (node->active == 0u && node->generation != UINT32_MAX) {
            uint32_t generation = node->generation == 0u ? 1u : node->generation;
            memset(node, 0, sizeof(*node));
            node->generation = generation;
            node->active = 1u;
            node->parent_index = HYR_SCENE_NO_PARENT;
            hyr_mat4_identity(&node->local);
            hyr_mat4_identity(&node->world);
            out_handle->index = index;
            out_handle->generation = generation;
            return HYR_SCENE_OK;
        }
    }
    return HYR_SCENE_CAPACITY;
}

HyrSceneStatus hyr_scene_destroy(HyrScene *scene, HyrSceneHandle handle)
{
    const HyrSceneNode *resolved;
    HyrSceneStatus status = scene_resolve(scene, handle, &resolved);
    uint32_t index;
    HyrSceneNode *node;
    (void)resolved;
    if (status != HYR_SCENE_OK) return status;
    for (index = 0u; index < HYR_SCENE_MAX_NODES; ++index) {
        const HyrSceneNode *candidate = &scene->nodes[index];
        if (candidate->active == 1u && candidate->parent_index == handle.index &&
            candidate->parent_generation == handle.generation) return HYR_SCENE_HAS_CHILDREN;
    }
    node = &scene->nodes[handle.index];
    node->active = 0u;
    node->parent_index = HYR_SCENE_NO_PARENT;
    node->parent_generation = 0u;
    if (node->generation < UINT32_MAX) ++node->generation;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_set_local(
    HyrScene *scene, HyrSceneHandle handle, const HyrMat4 *local)
{
    const HyrSceneNode *resolved;
    HyrSceneStatus status;
    if (local == NULL) return HYR_SCENE_INVALID;
    status = scene_resolve(scene, handle, &resolved);
    if (status != HYR_SCENE_OK) return status;
    scene->nodes[handle.index].local = *local;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_set_parent(
    HyrScene *scene, HyrSceneHandle child, const HyrSceneHandle *parent)
{
    const HyrSceneNode *child_node;
    const HyrSceneNode *parent_node;
    HyrSceneStatus status = scene_resolve(scene, child, &child_node);
    uint32_t parent_index = HYR_SCENE_NO_PARENT;
    uint32_t parent_generation = 0u;
    size_t steps = 0u;
    (void)child_node;
    if (status != HYR_SCENE_OK) return status;
    if (parent != NULL) {
        status = scene_resolve(scene, *parent, &parent_node);
        if (status != HYR_SCENE_OK) return status;
        parent_index = parent->index;
        parent_generation = parent->generation;
        while (parent_index != HYR_SCENE_NO_PARENT) {
            const HyrSceneNode *cursor;
            if (parent_index == child.index) return HYR_SCENE_CYCLE;
            if (parent_index >= HYR_SCENE_MAX_NODES || ++steps > HYR_SCENE_MAX_NODES) {
                return HYR_SCENE_CYCLE;
            }
            cursor = &scene->nodes[parent_index];
            if (cursor->active != 1u || cursor->generation != parent_generation) {
                return HYR_SCENE_STALE;
            }
            parent_index = cursor->parent_index;
            parent_generation = cursor->parent_generation;
        }
        parent_index = parent->index;
        parent_generation = parent->generation;
    }
    scene->nodes[child.index].parent_index = parent_index;
    scene->nodes[child.index].parent_generation = parent_generation;
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_evaluate(HyrScene *scene)
{
    HyrMat4 staged[HYR_SCENE_MAX_NODES];
    uint8_t resolved[HYR_SCENE_MAX_NODES] = {0u};
    size_t active_count = 0u;
    size_t resolved_count = 0u;
    uint32_t index;
    size_t pass;
    if (scene == NULL) return HYR_SCENE_INVALID;
    for (index = 0u; index < HYR_SCENE_MAX_NODES; ++index) {
        const HyrSceneNode *node = &scene->nodes[index];
        if (node->active != 1u) continue;
        ++active_count;
        if (node->parent_index == HYR_SCENE_NO_PARENT) {
            staged[index] = node->local;
            resolved[index] = 1u;
            ++resolved_count;
        }
    }
    for (pass = 0u; pass < HYR_SCENE_MAX_NODES && resolved_count < active_count; ++pass) {
        int made_progress = 0;
        for (index = 0u; index < HYR_SCENE_MAX_NODES; ++index) {
            const HyrSceneNode *node = &scene->nodes[index];
            const HyrSceneNode *parent_node;
            HyrSceneStatus status;
            if (node->active != 1u || resolved[index] != 0u) continue;
            if (node->parent_index >= HYR_SCENE_MAX_NODES) return HYR_SCENE_STALE;
            parent_node = &scene->nodes[node->parent_index];
            if (parent_node->active != 1u ||
                parent_node->generation != node->parent_generation) return HYR_SCENE_STALE;
            if (resolved[node->parent_index] == 0u) continue;
            status = hyr_mat4_multiply(&staged[node->parent_index], &node->local, &staged[index]);
            if (status != HYR_SCENE_OK) return status;
            resolved[index] = 1u;
            ++resolved_count;
            made_progress = 1;
        }
        if (made_progress == 0) break;
    }
    if (resolved_count != active_count) return HYR_SCENE_CYCLE;
    for (index = 0u; index < HYR_SCENE_MAX_NODES; ++index) {
        if (scene->nodes[index].active == 1u) scene->nodes[index].world = staged[index];
    }
    return HYR_SCENE_OK;
}

HyrSceneStatus hyr_scene_get_world(
    const HyrScene *scene, HyrSceneHandle handle, HyrMat4 *out_world)
{
    const HyrSceneNode *node;
    HyrSceneStatus status;
    if (out_world == NULL) return HYR_SCENE_INVALID;
    status = scene_resolve(scene, handle, &node);
    if (status != HYR_SCENE_OK) return status;
    *out_world = node->world;
    return HYR_SCENE_OK;
}
