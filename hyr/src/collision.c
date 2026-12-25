#include "hyr/hyr_collision.h"

#include <limits.h>
#include <stddef.h>

#define HYR_COLLISION_Q16_ONE INT32_C(65536)

static void copy_axis_values(
    const HyrAabb3 *bounds, int32_t minimum[3], int32_t maximum[3])
{
    minimum[0] = bounds->min.x;
    minimum[1] = bounds->min.y;
    minimum[2] = bounds->min.z;
    maximum[0] = bounds->max.x;
    maximum[1] = bounds->max.y;
    maximum[2] = bounds->max.z;
}

HyrCollisionStatus hyr_aabb3_validate(const HyrAabb3 *bounds)
{
    if (bounds == NULL ||
        bounds->min.x > bounds->max.x ||
        bounds->min.y > bounds->max.y ||
        bounds->min.z > bounds->max.z) {
        return HYR_COLLISION_INVALID;
    }
    return HYR_COLLISION_OK;
}

HyrCollisionStatus hyr_aabb3_intersects(
    const HyrAabb3 *left, const HyrAabb3 *right, int *out_intersects)
{
    if (out_intersects == NULL ||
        hyr_aabb3_validate(left) != HYR_COLLISION_OK ||
        hyr_aabb3_validate(right) != HYR_COLLISION_OK) {
        return HYR_COLLISION_INVALID;
    }

    *out_intersects =
        left->min.x < right->max.x && left->max.x > right->min.x &&
        left->min.y < right->max.y && left->max.y > right->min.y &&
        left->min.z < right->max.z && left->max.z > right->min.z;
    return HYR_COLLISION_OK;
}

HyrCollisionStatus hyr_aabb3_contact(
    const HyrAabb3 *left, const HyrAabb3 *right, HyrContact3 *out_contact)
{
    int32_t left_min[3];
    int32_t left_max[3];
    int32_t right_min[3];
    int32_t right_max[3];
    int64_t overlap[3];
    int64_t center_left;
    int64_t center_right;
    uint32_t axis = 0u;
    int intersects = 0;
    HyrContact3 contact;

    if (out_contact == NULL ||
        hyr_aabb3_validate(left) != HYR_COLLISION_OK ||
        hyr_aabb3_validate(right) != HYR_COLLISION_OK) {
        return HYR_COLLISION_INVALID;
    }

    if (hyr_aabb3_intersects(left, right, &intersects) != HYR_COLLISION_OK) {
        return HYR_COLLISION_INVALID;
    }
    if (!intersects) {
        return HYR_COLLISION_NO_CONTACT;
    }

    copy_axis_values(left, left_min, left_max);
    copy_axis_values(right, right_min, right_max);
    overlap[0] =
        (int64_t)(left_max[0] < right_max[0] ? left_max[0] : right_max[0]) -
        (int64_t)(left_min[0] > right_min[0] ? left_min[0] : right_min[0]);
    overlap[1] =
        (int64_t)(left_max[1] < right_max[1] ? left_max[1] : right_max[1]) -
        (int64_t)(left_min[1] > right_min[1] ? left_min[1] : right_min[1]);
    overlap[2] =
        (int64_t)(left_max[2] < right_max[2] ? left_max[2] : right_max[2]) -
        (int64_t)(left_min[2] > right_min[2] ? left_min[2] : right_min[2]);

    if (overlap[1] < overlap[axis]) axis = 1u;
    if (overlap[2] < overlap[axis]) axis = 2u;
    if (overlap[axis] > INT32_MAX) {
        return HYR_COLLISION_OVERFLOW;
    }

    contact.normal.x = 0;
    contact.normal.y = 0;
    contact.normal.z = 0;
    center_left = (int64_t)left_min[axis] + left_max[axis];
    center_right = (int64_t)right_min[axis] + right_max[axis];
    if (axis == 0u) {
        contact.normal.x = center_left <= center_right
            ? HYR_COLLISION_Q16_ONE : -HYR_COLLISION_Q16_ONE;
    } else if (axis == 1u) {
        contact.normal.y = center_left <= center_right
            ? HYR_COLLISION_Q16_ONE : -HYR_COLLISION_Q16_ONE;
    } else {
        contact.normal.z = center_left <= center_right
            ? HYR_COLLISION_Q16_ONE : -HYR_COLLISION_Q16_ONE;
    }
    contact.penetration = (int32_t)overlap[axis];
    contact.axis = axis;
    *out_contact = contact;
    return HYR_COLLISION_OK;
}
