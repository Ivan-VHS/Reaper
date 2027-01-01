#ifndef HYR_COLLISION_H
#define HYR_COLLISION_H

#include "hyr/hyr_scene.h"

/* Fixed-point three-dimensional vector. Components use signed Q16.16. */
typedef struct HyrVec3 {
    int32_t x;
    int32_t y;
    int32_t z;
} HyrVec3;

#ifdef __cplusplus
extern "C" {
#endif

typedef enum HyrCollisionStatus {
    HYR_COLLISION_OK = 0,
    HYR_COLLISION_INVALID,
    HYR_COLLISION_NO_CONTACT,
    HYR_COLLISION_OVERFLOW
} HyrCollisionStatus;

typedef struct HyrAabb3 {
    HyrVec3 min;
    HyrVec3 max;
} HyrAabb3;

typedef struct HyrContact3 {
    HyrVec3 normal;       /* One axis is +1 or -1 in Q16.16. */
    int32_t penetration;  /* Minimum translation distance in Q16.16. */
    uint32_t axis;        /* 0 = X, 1 = Y, 2 = Z; ties choose the lower axis. */
} HyrContact3;

HyrCollisionStatus hyr_aabb3_validate(const HyrAabb3 *bounds);
HyrCollisionStatus hyr_aabb3_intersects(
    const HyrAabb3 *left, const HyrAabb3 *right, int *out_intersects
);
HyrCollisionStatus hyr_aabb3_contact(
    const HyrAabb3 *left, const HyrAabb3 *right, HyrContact3 *out_contact
);

#ifdef __cplusplus
}
#endif

#endif
