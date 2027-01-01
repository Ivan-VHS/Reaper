#ifndef HYR_SCENE_H
#define HYR_SCENE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_SCENE_MAX_NODES 128u
#define HYR_SCENE_NO_PARENT UINT32_MAX

typedef enum HyrSceneStatus {
    HYR_SCENE_OK = 0,
    HYR_SCENE_INVALID,
    HYR_SCENE_CAPACITY,
    HYR_SCENE_STALE,
    HYR_SCENE_CYCLE,
    HYR_SCENE_HAS_CHILDREN,
    HYR_SCENE_OVERFLOW
} HyrSceneStatus;

typedef struct HyrSceneHandle {
    uint32_t slot;
    uint32_t generation;
} HyrSceneHandle;

typedef struct HyrVec3 {
    int32_t x;
    int32_t y;
    int32_t z;
} HyrVec3;

typedef struct HyrMat4 {
    /* Row-major matrix; vectors are column vectors; values are signed Q16.16. */
    int32_t m[16];
} HyrMat4;

typedef struct HyrSceneNode {
    uint32_t generation;
    uint32_t active;
    HyrSceneHandle parent;
    HyrMat4 local;
    HyrMat4 world;
} HyrSceneNode;

typedef struct HyrScene {
    uint32_t count;
    HyrSceneNode nodes[HYR_SCENE_MAX_NODES];
} HyrScene;

/* Matrix helpers use deterministic integer Q16.16 arithmetic. */
void hyr_mat4_identity(HyrMat4 *out);
HyrSceneStatus hyr_mat4_multiply(const HyrMat4 *left, const HyrMat4 *right, HyrMat4 *out);
HyrSceneStatus hyr_mat4_transform_point(const HyrMat4 *matrix, HyrVec3 point, HyrVec3 *out);
HyrSceneStatus hyr_projection_orthographic(
    int32_t left, int32_t right, int32_t bottom, int32_t top,
    int32_t near_plane, int32_t far_plane, HyrMat4 *out
);
HyrSceneStatus hyr_projection_perspective(
    int32_t focal_length, int32_t aspect, int32_t near_plane,
    int32_t far_plane, HyrMat4 *out
);

/* Scene mutations are bounded. Evaluate is transactional: failed evaluation
 * leaves every previously published world matrix untouched. */
HyrSceneStatus hyr_scene_init(HyrScene *scene);
HyrSceneStatus hyr_scene_create(HyrScene *scene, HyrSceneHandle *out);
HyrSceneStatus hyr_scene_destroy(HyrScene *scene, HyrSceneHandle handle);
HyrSceneStatus hyr_scene_set_local(HyrScene *scene, HyrSceneHandle handle, const HyrMat4 *local);
HyrSceneStatus hyr_scene_set_parent(
    HyrScene *scene, HyrSceneHandle child, const HyrSceneHandle *parent
);
HyrSceneStatus hyr_scene_evaluate(HyrScene *scene);
HyrSceneStatus hyr_scene_get_world(
    const HyrScene *scene, HyrSceneHandle handle, HyrMat4 *out
);

#ifdef __cplusplus
}
#endif

#endif
