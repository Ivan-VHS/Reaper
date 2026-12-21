#ifndef HYR_H
#define HYR_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_MAX_ENTITIES 128u
#define HYR_MAX_PAIRS ((HYR_MAX_ENTITIES * (HYR_MAX_ENTITIES - 1u)) / 2u)
#define HYR_MAX_TEXTURES 64u
#define HYR_MAX_TEXTURE_DIMENSION 16384u
#define HYR_MAX_TEXTURE_PIXELS 16777216u
#define HYR_Q16_ONE INT32_C(65536)

typedef enum HyrStatus {
    HYR_OK = 0,
    HYR_INVALID,
    HYR_CAPACITY,
    HYR_STALE,
    HYR_BUFFER_SMALL,
    HYR_OVERFLOW,
    HYR_BUSY
} HyrStatus;

typedef struct HyrHandle {
    uint64_t world_id;
    uint32_t index;
    uint32_t generation;
} HyrHandle;

typedef struct HyrTextureHandle {
    uint64_t world_id;
    uint32_t index;
    uint32_t generation;
} HyrTextureHandle;

typedef struct HyrTransform {
    int32_t x;
    int32_t y;
    int32_t sx;
    int32_t sy;
} HyrTransform;

typedef struct HyrVelocity {
    int32_t x_per_sec;
    int32_t y_per_sec;
    int64_t rx;
    int64_t ry;
} HyrVelocity;

typedef struct HyrBody {
    int32_t half_w;
    int32_t half_h;
    uint32_t layer_mask;
    uint32_t collide_mask;
} HyrBody;

typedef enum HyrRigidBodyType {
    HYR_RIGID_BODY_NONE = 0,
    HYR_RIGID_BODY_STATIC = 1,
    HYR_RIGID_BODY_DYNAMIC = 2,
    HYR_RIGID_BODY_KINEMATIC = 3
} HyrRigidBodyType;

/* Material coefficients and inverse mass use Q16.16. Static/kinematic
 * bodies have zero inverse mass; dynamic bodies must have positive inverse mass. */
typedef struct HyrRigidBody {
    uint32_t type;
    int32_t inverse_mass;
    int32_t restitution;
    int32_t friction;
} HyrRigidBody;

/* A zero texture_generation selects the solid-color sprite path. */
typedef struct HyrSprite {
    uint32_t color;
    int32_t width;
    int32_t height;
    int32_t layer;
    uint32_t texture_index;
    uint32_t texture_generation;
    uint32_t source_x;
    uint32_t source_y;
    uint32_t source_width;
    uint32_t source_height;
} HyrSprite;

typedef struct HyrEntity {
    uint32_t generation;
    uint32_t active;
    uint32_t flags;
    HyrTransform transform;
    HyrVelocity velocity;
    HyrBody body;
    HyrSprite sprite;
} HyrEntity;

/* Pixel memory is borrowed, immutable and owned by the host application. */
typedef struct HyrTextureSlot {
    const uint32_t *pixels;
    size_t buffer_bytes;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_pixels;
    uint32_t generation;
    uint32_t active;
    uint64_t content_hash;
} HyrTextureSlot;

typedef struct HyrWorld {
    uint64_t world_id;
    uint32_t tick_hz;
    uint64_t tick;
    uint64_t accumulator;
    HyrEntity entities[HYR_MAX_ENTITIES];
    HyrTextureSlot textures[HYR_MAX_TEXTURES];
    HyrRigidBody rigid_bodies[HYR_MAX_ENTITIES];
} HyrWorld;

typedef struct HyrReport {
    uint32_t steps;
    uint64_t tick;
    uint64_t backlog;
} HyrReport;

typedef struct HyrPair {
    uint32_t a;
    uint32_t b;
} HyrPair;

typedef struct HyrSurface {
    uint32_t *pixels;
    size_t buffer_bytes;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_pixels;
} HyrSurface;

typedef struct HyrCamera {
    int32_t x;
    int32_t y;
    int32_t zoom;
} HyrCamera;

typedef struct HyrImageInfo {
    uint32_t width;
    uint32_t height;
    uint32_t pitch_pixels;
    size_t required_bytes;
} HyrImageInfo;

/* Canonical renderer-neutral draw command. HYR builds and sorts these once;
 * CPU and host/GPU renderers consume the same validated command stream. */
typedef struct HyrDrawCommand {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
    int32_t layer;
    uint32_t color;
    uint32_t texture_index;
    uint32_t texture_generation;
    uint32_t source_x;
    uint32_t source_y;
    uint32_t source_width;
    uint32_t source_height;
    uint32_t entity_index;
    uint32_t entity_generation;
} HyrDrawCommand;

/* Canonical, endian-independent state hash v3 includes textures and rigid bodies. */
HyrStatus hyr_world_state_hash(const HyrWorld *world, uint64_t *out_hash);
HyrStatus hyr_world_init(HyrWorld *world, uint64_t world_id, uint32_t tick_hz);
HyrStatus hyr_entity_create(HyrWorld *world, HyrHandle *out_handle);
HyrStatus hyr_entity_destroy(HyrWorld *world, HyrHandle handle);
HyrStatus hyr_transform_set(HyrWorld *world, HyrHandle handle, HyrTransform transform);
HyrStatus hyr_velocity_set(HyrWorld *world, HyrHandle handle, int32_t vx, int32_t vy);
HyrStatus hyr_body_set(HyrWorld *world, HyrHandle handle, HyrBody body);
HyrStatus hyr_sprite_set(HyrWorld *world, HyrHandle handle, HyrSprite sprite);
HyrStatus hyr_rigidbody_set(HyrWorld *world, HyrHandle handle, HyrRigidBody body);

/* The host must keep pixels alive and unchanged until unregister succeeds. */
HyrStatus hyr_texture_register_argb8888(
    HyrWorld *world,
    const uint32_t *pixels,
    size_t buffer_bytes,
    uint32_t width,
    uint32_t height,
    uint32_t pitch_pixels,
    HyrTextureHandle *out_handle);
HyrStatus hyr_texture_unregister(HyrWorld *world, HyrTextureHandle handle);
HyrStatus hyr_sprite_texture_set(
    HyrWorld *world,
    HyrHandle entity,
    HyrTextureHandle texture,
    uint32_t source_x,
    uint32_t source_y,
    uint32_t source_width,
    uint32_t source_height,
    int32_t destination_width,
    int32_t destination_height,
    int32_t layer,
    uint32_t tint_argb);

/* Decode uncompressed 24/32-bit BI_RGB BMP bytes to caller-owned ARGB8888 storage. */
HyrStatus hyr_bmp_decode_argb8888(
    const uint8_t *encoded,
    size_t encoded_bytes,
    uint32_t *output_pixels,
    size_t output_capacity_bytes,
    HyrImageInfo *out_info);

HyrStatus hyr_advance(HyrWorld *world, uint64_t elapsed_ns, uint32_t max_steps, HyrReport *out_report);
HyrStatus hyr_collide_aabb(const HyrWorld *world, HyrPair *pairs, size_t capacity, size_t *required);
HyrStatus hyr_build_draw_list(
    const HyrWorld *world,
    HyrCamera camera,
    HyrDrawCommand *commands,
    size_t capacity,
    size_t *required);
HyrStatus hyr_render(const HyrWorld *world, HyrSurface destination, HyrCamera camera, uint32_t clear_argb);

#ifdef __cplusplus
}
#endif

#endif
