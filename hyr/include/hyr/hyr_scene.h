#ifndef HYR_SCENE_H
#define HYR_SCENE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


#define HYR_SCENE_MAX_NODES 64u
#define HYR_SCENE_NO_PARENT UINT32_MAX

typedef struct HyrVec3 {
    int32_t x;
    int32_t y;
    int32_t z;
} HyrVec3;

/* Row-major Q16.16 4x4 transform matrix. */
typedef struct HyrMat4 {
    int32_t m[16];
} HyrMat4;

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
    uint32_t index;
    uint32_t generation;
} HyrSceneHandle;

typedef struct HyrSceneNode {
    uint32_t generation;
    uint32_t active;
    uint32_t parent_index;
    uint32_t parent_generation;
    HyrMat4 local;
    HyrMat4 world;
} HyrSceneNode;

typedef struct HyrScene {
    HyrSceneNode nodes[HYR_SCENE_MAX_NODES];
} HyrScene;

/* Fixed-point matrix and projection helpers. Matrix operations are transactional. */
void hyr_mat4_identity(HyrMat4 *matrix);
HyrSceneStatus hyr_mat4_multiply(const HyrMat4 *left, const HyrMat4 *right, HyrMat4 *output);
HyrSceneStatus hyr_mat4_transform_point(const HyrMat4 *matrix, HyrVec3 point, HyrVec3 *output);
HyrSceneStatus hyr_projection_orthographic(int32_t left, int32_t right, int32_t bottom, int32_t top, int32_t near_plane, int32_t far_plane, HyrMat4 *output);
/* vertical_scale is a Q16.16 projection scale; aspect is width / height. */
HyrSceneStatus hyr_projection_perspective(int32_t vertical_scale, int32_t aspect, int32_t near_plane, int32_t far_plane, HyrMat4 *output);

/* Generation-checked scene graph. Evaluation publishes all world transforms or none. */
HyrSceneStatus hyr_scene_init(HyrScene *scene);
HyrSceneStatus hyr_scene_create(HyrScene *scene, HyrSceneHandle *out_handle);
HyrSceneStatus hyr_scene_destroy(HyrScene *scene, HyrSceneHandle handle);
HyrSceneStatus hyr_scene_set_local(HyrScene *scene, HyrSceneHandle handle, const HyrMat4 *local);
HyrSceneStatus hyr_scene_set_parent(HyrScene *scene, HyrSceneHandle child, const HyrSceneHandle *parent);
HyrSceneStatus hyr_scene_evaluate(HyrScene *scene);
HyrSceneStatus hyr_scene_get_world(const HyrScene *scene, HyrSceneHandle handle, HyrMat4 *out_world);
#define HYR_SCENE_HISTORY_CAPACITY 64u
#define HYR_SCENE_SAVE_VERSION 1u
#define HYR_SCENE_SAVE_BYTES (32u + HYR_MAX_ENTITIES * 124u + 4u)
#define HYR_SCENE_MAX_NODES 128u

typedef struct HyrVec3 {
    int32_t x;
    int32_t y;
    int32_t z;
} HyrVec3;

typedef struct HyrMat4 {
    int32_t m[16];
} HyrMat4;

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
    uint32_t index;
    uint32_t generation;
} HyrSceneHandle;

typedef struct HyrSceneNode {
    uint32_t generation;
    uint32_t active;
    uint32_t has_parent;
    HyrSceneHandle parent;
    HyrMat4 local;
    HyrMat4 world;
} HyrSceneNode;

/* Fixed-capacity transform hierarchy. Handles are generation-qualified and
 * evaluation publishes all world matrices atomically or publishes none. */
typedef struct HyrScene {
    uint32_t active_count;
    HyrSceneNode nodes[HYR_SCENE_MAX_NODES];
} HyrScene;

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

HyrSceneStatus hyr_mat4_identity(HyrMat4 *out_matrix);
HyrSceneStatus hyr_mat4_multiply(
    const HyrMat4 *left, const HyrMat4 *right, HyrMat4 *out_matrix);
HyrSceneStatus hyr_mat4_transform_point(
    const HyrMat4 *matrix, HyrVec3 point, HyrVec3 *out_point);
HyrSceneStatus hyr_projection_orthographic(
    int32_t left, int32_t right, int32_t bottom, int32_t top,
    int32_t near_plane, int32_t far_plane, HyrMat4 *out_matrix);
HyrSceneStatus hyr_projection_perspective(
    int32_t vertical_scale, int32_t aspect,
    int32_t near_plane, int32_t far_plane, HyrMat4 *out_matrix);

HyrSceneStatus hyr_scene_init(HyrScene *scene);
HyrSceneStatus hyr_scene_create(HyrScene *scene, HyrSceneHandle *out_handle);
HyrSceneStatus hyr_scene_destroy(HyrScene *scene, HyrSceneHandle handle);
HyrSceneStatus hyr_scene_set_local(
    HyrScene *scene, HyrSceneHandle handle, const HyrMat4 *local);
HyrSceneStatus hyr_scene_set_parent(
    HyrScene *scene, HyrSceneHandle child, const HyrSceneHandle *parent);
HyrSceneStatus hyr_scene_evaluate(HyrScene *scene);
HyrSceneStatus hyr_scene_get_world(
    const HyrScene *scene, HyrSceneHandle handle, HyrMat4 *out_world);

HyrStatus hyr_scene_save(
    const HyrWorld *world,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_bytes);
HyrStatus hyr_scene_load(
    HyrWorld *world,
    const uint8_t *encoded,
    size_t encoded_bytes,
    uint64_t destination_world_id);
HyrStatus hyr_scene_editor_init(HyrSceneEditor *editor, HyrWorld *world);
HyrStatus hyr_scene_editor_select(HyrSceneEditor *editor, HyrHandle entity);
HyrStatus hyr_scene_editor_transform(HyrSceneEditor *editor, HyrTransform transform);
HyrStatus hyr_scene_editor_undo(HyrSceneEditor *editor);
HyrStatus hyr_scene_editor_redo(HyrSceneEditor *editor);

#ifdef __cplusplus
}
#endif

#endif
