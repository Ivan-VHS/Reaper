#ifndef HYR_ANIMATION_H
#define HYR_ANIMATION_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_ANIM_MAX_ADVANCE_TICKS 4096u

typedef enum HyrAnimLoopMode {
    HYR_ANIM_ONCE = 0,
    HYR_ANIM_LOOP = 1,
    HYR_ANIM_PING_PONG = 2
} HyrAnimLoopMode;

typedef enum HyrAnimStatus {
    HYR_ANIM_OK = 0,
    HYR_ANIM_INVALID,
    HYR_ANIM_BUFFER_SMALL,
    HYR_ANIM_FINISHED
} HyrAnimStatus;

typedef struct HyrAnimClip {
    const uint32_t *frame_ids;
    const uint32_t *frame_events;
    uint32_t frame_count;
    uint16_t frame_duration_ticks;
    uint8_t loop_mode;
    uint8_t reserved;
} HyrAnimClip;

typedef struct HyrAnimPlayer {
    uint32_t frame_index;
    uint16_t ticks_in_frame;
    int8_t direction;
    uint8_t finished;
} HyrAnimPlayer;

typedef struct HyrAnimEvent {
    uint32_t frame_index;
    uint32_t event_mask;
} HyrAnimEvent;

HyrAnimStatus hyr_anim_clip_validate(const HyrAnimClip *clip);
HyrAnimStatus hyr_anim_player_init(const HyrAnimClip *clip, HyrAnimPlayer *player);
uint32_t hyr_anim_current_frame_id(const HyrAnimClip *clip, const HyrAnimPlayer *player);

/* Advances in simulation ticks. Frame events fire when entering a frame.
 * A capacity failure reports the required event count and leaves player and
 * event storage unchanged. The maximum single call is bounded. */
HyrAnimStatus hyr_anim_advance(
    const HyrAnimClip *clip, HyrAnimPlayer *player, uint32_t ticks,
    HyrAnimEvent *events, size_t event_capacity, size_t *out_event_count
);

#ifdef __cplusplus
}
#endif

#endif
