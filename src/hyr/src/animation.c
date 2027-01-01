#include "hyr/hyr_animation.h"

#include <string.h>

static HyrAnimStatus advance_one(
    const HyrAnimClip *clip, HyrAnimPlayer *player, HyrAnimEvent *event, int *has_event)
{
    uint32_t next_frame;

    *has_event = 0;
    if (player->finished != 0u) {
        return HYR_ANIM_FINISHED;
    }

    ++player->ticks_in_frame;
    if (player->ticks_in_frame < clip->frame_duration_ticks) {
        return HYR_ANIM_OK;
    }
    player->ticks_in_frame = 0u;

    if (clip->loop_mode == (uint8_t)HYR_ANIM_ONCE) {
        if (player->frame_index + 1u >= clip->frame_count) {
            player->finished = 1u;
            return HYR_ANIM_FINISHED;
        }
        ++player->frame_index;
    } else if (clip->loop_mode == (uint8_t)HYR_ANIM_LOOP) {
        next_frame = player->frame_index + 1u;
        if (next_frame >= clip->frame_count) {
            next_frame = 0u;
        }
        player->frame_index = next_frame;
    } else {
        if (clip->frame_count > 1u) {
            if (player->direction > 0 && player->frame_index + 1u >= clip->frame_count) {
                player->direction = -1;
            } else if (player->direction < 0 && player->frame_index == 0u) {
                player->direction = 1;
            }
            player->frame_index = (uint32_t)((int32_t)player->frame_index + player->direction);
        }
    }

    if (clip->frame_events != NULL && clip->frame_events[player->frame_index] != 0u) {
        event->frame_index = player->frame_index;
        event->event_mask = clip->frame_events[player->frame_index];
        *has_event = 1;
    }
    return HYR_ANIM_OK;
}

HyrAnimStatus hyr_anim_clip_validate(const HyrAnimClip *clip)
{
    if (clip == NULL || clip->frame_ids == NULL || clip->frame_count == 0u ||
        clip->frame_count > 65535u || clip->frame_duration_ticks == 0u ||
        clip->reserved != 0u || clip->loop_mode > (uint8_t)HYR_ANIM_PING_PONG) {
        return HYR_ANIM_INVALID;
    }
    return HYR_ANIM_OK;
}

HyrAnimStatus hyr_anim_player_init(const HyrAnimClip *clip, HyrAnimPlayer *player)
{
    if (hyr_anim_clip_validate(clip) != HYR_ANIM_OK || player == NULL) {
        return HYR_ANIM_INVALID;
    }
    memset(player, 0, sizeof(*player));
    player->direction = 1;
    return HYR_ANIM_OK;
}

uint32_t hyr_anim_current_frame_id(const HyrAnimClip *clip, const HyrAnimPlayer *player)
{
    if (hyr_anim_clip_validate(clip) != HYR_ANIM_OK || player == NULL ||
        player->frame_index >= clip->frame_count) {
        return 0u;
    }
    return clip->frame_ids[player->frame_index];
}

HyrAnimStatus hyr_anim_advance(
    const HyrAnimClip *clip, HyrAnimPlayer *player, uint32_t ticks,
    HyrAnimEvent *events, size_t event_capacity, size_t *out_event_count)
{
    HyrAnimPlayer candidate;
    size_t required = 0u;
    uint32_t i;

    if (hyr_anim_clip_validate(clip) != HYR_ANIM_OK || player == NULL ||
        out_event_count == NULL || (events == NULL && event_capacity != 0u) ||
        player->frame_index >= clip->frame_count ||
        (player->direction != 1 && player->direction != -1) ||
        player->ticks_in_frame >= clip->frame_duration_ticks ||
        player->finished > 1u || ticks > HYR_ANIM_MAX_ADVANCE_TICKS) {
        return HYR_ANIM_INVALID;
    }

    candidate = *player;
    for (i = 0u; i < ticks; ++i) {
        HyrAnimEvent event = {0u, 0u};
        int has_event = 0;
        (void)advance_one(clip, &candidate, &event, &has_event);
        if (has_event != 0) {
            ++required;
        }
    }
    *out_event_count = required;
    if (required > event_capacity) {
        return HYR_ANIM_BUFFER_SMALL;
    }

    candidate = *player;
    required = 0u;
    for (i = 0u; i < ticks; ++i) {
        HyrAnimEvent event = {0u, 0u};
        int has_event = 0;
        (void)advance_one(clip, &candidate, &event, &has_event);
        if (has_event != 0) {
            events[required] = event;
            ++required;
        }
    }

    *player = candidate;
    *out_event_count = required;
    return candidate.finished != 0u ? HYR_ANIM_FINISHED : HYR_ANIM_OK;
}
