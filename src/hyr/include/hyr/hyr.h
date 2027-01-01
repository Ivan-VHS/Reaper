#ifndef HYR_H
#define HYR_H
#include <stddef.h>
#include <stdint.h>
#define HYR_MAX_ENTITIES 128u
#define HYR_MAX_PAIRS ((HYR_MAX_ENTITIES * (HYR_MAX_ENTITIES - 1u)) / 2u)
#define HYR_Q16_ONE INT32_C(65536)
typedef enum HyrStatus { HYR_OK=0, HYR_INVALID, HYR_CAPACITY, HYR_STALE, HYR_BUFFER_SMALL, HYR_OVERFLOW } HyrStatus;
typedef struct HyrHandle { uint64_t world_id; uint32_t index, generation; } HyrHandle;
typedef struct HyrTransform { int32_t x, y, sx, sy; } HyrTransform;
typedef struct HyrVelocity { int32_t x_per_sec, y_per_sec; int64_t rx, ry; } HyrVelocity;
typedef struct HyrBody { int32_t half_w, half_h; uint32_t layer_mask, collide_mask; } HyrBody;
typedef struct HyrSprite { uint32_t color; int32_t width, height, layer; } HyrSprite;
typedef struct HyrEntity { uint32_t generation, active, flags; HyrTransform transform; HyrVelocity velocity; HyrBody body; HyrSprite sprite; } HyrEntity;
typedef struct HyrWorld { uint64_t world_id; uint32_t tick_hz; uint64_t tick, accumulator; HyrEntity entities[HYR_MAX_ENTITIES]; } HyrWorld;
typedef struct HyrReport { uint32_t steps; uint64_t tick, backlog; } HyrReport;
typedef struct HyrPair { uint32_t a, b; } HyrPair;
typedef struct HyrSurface { uint32_t *pixels; size_t buffer_bytes; uint32_t width, height, pitch_pixels; } HyrSurface;
typedef struct HyrCamera { int32_t x, y, zoom; } HyrCamera;
/* Canonical, endian-independent FNV-1a hash of the complete simulation state. */
HyrStatus hyr_world_state_hash(const HyrWorld *w, uint64_t *out_hash);
HyrStatus hyr_world_init(HyrWorld *w, uint64_t world_id, uint32_t tick_hz);
HyrStatus hyr_entity_create(HyrWorld *w, HyrHandle *out);
HyrStatus hyr_entity_destroy(HyrWorld *w, HyrHandle h);
HyrStatus hyr_transform_set(HyrWorld *w, HyrHandle h, HyrTransform t);
HyrStatus hyr_velocity_set(HyrWorld *w, HyrHandle h, int32_t vx, int32_t vy);
HyrStatus hyr_body_set(HyrWorld *w, HyrHandle h, HyrBody b);
HyrStatus hyr_sprite_set(HyrWorld *w, HyrHandle h, HyrSprite s);
HyrStatus hyr_advance(HyrWorld *w, uint64_t elapsed_ns, uint32_t max_steps, HyrReport *out);
HyrStatus hyr_collide_aabb(const HyrWorld *w, HyrPair *pairs, size_t cap, size_t *required);
HyrStatus hyr_render(const HyrWorld *w, HyrSurface dst, HyrCamera camera, uint32_t clear);
#endif
