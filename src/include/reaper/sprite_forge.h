#ifndef REAPER_SPRITE_FORGE_H
#define REAPER_SPRITE_FORGE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_SPRITE_FORGE_PALETTE_SIZE 16u
#define REAPER_SPRITE_FORGE_MAX_DIMENSION 4096u
#define REAPER_SPRITE_FORGE_MAX_PIXELS 16777216u
#define REAPER_SPRITE_FORGE_MAX_REFERENCES 32u
#define REAPER_SPRITE_FORGE_MAX_SOURCES 128u

typedef enum {
    REAPER_SPRITE_FIT_CONTAIN = 0,
    REAPER_SPRITE_FIT_COVER = 1
} ReaperSpriteFitMode;

typedef enum {
    REAPER_SPRITE_FILTER_NEAREST = 0,
    REAPER_SPRITE_FILTER_BILINEAR = 1
} ReaperSpriteFilter;

typedef enum {
    REAPER_SPRITE_FORGE_OK = 0,
    REAPER_SPRITE_FORGE_INVALID_ARGUMENT,
    REAPER_SPRITE_FORGE_INVALID_DIMENSIONS,
    REAPER_SPRITE_FORGE_INVALID_STRIDE,
    REAPER_SPRITE_FORGE_RESOURCE_LIMIT,
    REAPER_SPRITE_FORGE_EMPTY_REFERENCE,
    REAPER_SPRITE_FORGE_INVALID_PROFILE,
    REAPER_SPRITE_FORGE_OUTPUT_MISMATCH,
    REAPER_SPRITE_FORGE_ALIASING
} ReaperSpriteForgeStatus;

/* Input pixels are decoded, straight-alpha RGBA8. The image decoder belongs
 * to the platform host; this module is deliberately codec-independent. */
typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t stride_bytes;
    const uint8_t *rgba;
} ReaperSpriteImageView;

typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t stride_bytes;
    uint8_t *rgba;
} ReaperSpriteImageBuffer;

/* Palette entries are ordered from most frequent to least frequent in the
 * reference set. Ties are resolved by the lower 3-3-2 color bucket. */
typedef struct {
    uint8_t rgba[REAPER_SPRITE_FORGE_PALETTE_SIZE][4];
    uint32_t color_count;
    uint32_t reference_count;
    uint64_t sampled_pixels;
} ReaperSpriteStyleProfile;

typedef struct {
    uint32_t canvas_width;
    uint32_t canvas_height;
    ReaperSpriteFitMode fit_mode;
    ReaperSpriteFilter filter;
    /* 0 preserves source colors; 1000 fully maps them to the shared palette. */
    uint16_t style_strength;
} ReaperSpriteForgeOptions;

/* Derive a deterministic shared palette from 1..32 reference images. */
ReaperSpriteForgeStatus reaper_sprite_style_analyze(
    const ReaperSpriteImageView *references,
    uint32_t reference_count,
    ReaperSpriteStyleProfile *profile);

/* Resize one source into a caller-owned transparent canvas and harmonize its
 * opaque pixels against a previously analyzed style profile. */
ReaperSpriteForgeStatus reaper_sprite_apply_style(
    const ReaperSpriteImageView *source,
    const ReaperSpriteStyleProfile *profile,
    const ReaperSpriteForgeOptions *options,
    ReaperSpriteImageBuffer *output);

/* One-call workflow: analyze reference images, then forge every source into
 * matching canvases. All inputs and output buffers are validated before the
 * first output is modified. Output buffers must not overlap one another or
 * any input image buffer. */
ReaperSpriteForgeStatus reaper_sprite_forge_batch(
    const ReaperSpriteImageView *references,
    uint32_t reference_count,
    const ReaperSpriteImageView *sources,
    uint32_t source_count,
    const ReaperSpriteForgeOptions *options,
    ReaperSpriteImageBuffer *outputs,
    ReaperSpriteStyleProfile *profile_out);

const char *reaper_sprite_forge_status_name(ReaperSpriteForgeStatus status);

#ifdef __cplusplus
}
#endif

#endif
