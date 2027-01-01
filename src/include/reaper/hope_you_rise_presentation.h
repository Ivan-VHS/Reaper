#ifndef REAPER_HOPE_YOU_RISE_PRESENTATION_H
#define REAPER_HOPE_YOU_RISE_PRESENTATION_H

#include "reaper/hope_you_rise_combat.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_PRESENTATION_SCHEMA_VERSION 1u
#define HYR_PRESENTATION_MAX_FIGHTERS 32u
#define HYR_PRESENTATION_MAX_FRAMES 256u
#define HYR_PRESENTATION_MAX_ADVANCE_TICKS 4096u
#define HYR_PRESENTATION_MAX_DIMENSION 16384u
#define HYR_PRESENTATION_MAX_PIXELS 16777216u
#define HYR_PRESENTATION_Q16_ONE INT32_C(65536)
#define HYR_PRESENTATION_MAX_SCALE_Q16 (16 * HYR_PRESENTATION_Q16_ONE)

typedef enum {
    HYR_PRESENTATION_OK = 0,
    HYR_PRESENTATION_INVALID_ARGUMENT = 1,
    HYR_PRESENTATION_BUFFER_TOO_SMALL = 2,
    HYR_PRESENTATION_CAPACITY_EXCEEDED = 3,
    HYR_PRESENTATION_OVERFLOW = 4
} HyrPresentationResult;

typedef struct {
    const uint32_t *pixels;
    size_t buffer_bytes;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_pixels;
} HyrPresentationAtlas;

typedef struct {
    uint32_t *pixels;
    size_t buffer_bytes;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_pixels;
} HyrPresentationSurface;

typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    int16_t pivot_x;
    int16_t pivot_y;
    uint16_t duration_ticks;
    uint16_t reserved;
    uint32_t event_flags;
} HyrPresentationFrame;

typedef struct {
    const HyrPresentationFrame *frames;
    uint16_t frame_count;
    uint8_t loop;
    uint8_t reserved;
} HyrPresentationClip;

typedef struct {
    uint16_t frame_index;
    uint16_t elapsed_ticks;
    uint32_t loops_completed;
    uint8_t is_playing;
    uint8_t reserved[3];
} HyrPresentationPlayer;

typedef struct {
    uint16_t frame_index;
    uint16_t reserved;
    uint32_t event_flags;
    uint32_t loop_index;
} HyrPresentationEvent;

typedef struct {
    HyrCombatFighterView fighter;
    HyrPresentationAtlas atlas;
    const HyrPresentationClip *clip;
    const HyrPresentationPlayer *player;
    int32_t scale_x_q16;
    int32_t scale_y_q16;
    int16_t layer;
    uint8_t flip_x;
    uint8_t flip_y;
    uint32_t tint_argb;
} HyrPresentationFighter;

typedef struct {
    int32_t x_q16;
    int32_t y_q16;
    int32_t zoom_q16;
} HyrPresentationCamera;

/* Atlas pixels are caller-owned straight-alpha ARGB8888. No allocation or I/O occurs. */
HyrPresentationResult hyr_presentation_clip_validate(
    const HyrPresentationAtlas *atlas,
    const HyrPresentationClip *clip);

HyrPresentationResult hyr_presentation_animation_start(
    const HyrPresentationClip *clip,
    HyrPresentationPlayer *player);

/*
 * Advance is atomic: when the event buffer is too small, the player and event
 * buffer remain unchanged and required_events reports the complete capacity.
 */
HyrPresentationResult hyr_presentation_animation_advance(
    const HyrPresentationClip *clip,
    HyrPresentationPlayer *player,
    uint32_t elapsed_ticks,
    HyrPresentationEvent *events,
    size_t event_capacity,
    size_t *required_events);

HyrPresentationResult hyr_presentation_animation_current_frame(
    const HyrPresentationClip *clip,
    const HyrPresentationPlayer *player,
    const HyrPresentationFrame **frame);

/*
 * Draws a validated combat snapshot in stable layer/slot/generation order.
 * Pixel-art sampling is nearest-neighbour; facing westward directions mirror
 * the sprite horizontally in addition to the explicit flip flags.
 */
HyrPresentationResult hyr_presentation_render(
    const HyrPresentationFighter *fighters,
    size_t fighter_count,
    HyrPresentationSurface target,
    HyrPresentationCamera camera,
    uint32_t clear_argb);

#ifdef __cplusplus
}
#endif

#endif
