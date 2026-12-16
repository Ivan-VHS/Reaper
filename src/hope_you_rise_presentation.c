#include "reaper/hope_you_rise_presentation.h"

#include <limits.h>
#include <stdint.h>

#define HYR_PRESENTATION_ARGB_ALPHA UINT32_C(0xff000000)
#define HYR_PRESENTATION_RED_MASK UINT32_C(0x00ff0000)
#define HYR_PRESENTATION_GREEN_MASK UINT32_C(0x0000ff00)
#define HYR_PRESENTATION_BLUE_MASK UINT32_C(0x000000ff)

static HyrPresentationResult validate_clip_shape(const HyrPresentationClip *clip) {
    uint16_t index;

    if (clip == NULL || clip->frames == NULL || clip->frame_count == 0u ||
        clip->frame_count > HYR_PRESENTATION_MAX_FRAMES || clip->loop > 1u ||
        clip->reserved != 0u) {
        return HYR_PRESENTATION_INVALID_ARGUMENT;
    }

    for (index = 0u; index < clip->frame_count; ++index) {
        const HyrPresentationFrame *frame = &clip->frames[index];

        if (frame->width == 0u || frame->height == 0u ||
            frame->duration_ticks == 0u || frame->reserved != 0u) {
            return HYR_PRESENTATION_INVALID_ARGUMENT;
        }
    }

    return HYR_PRESENTATION_OK;
}

static HyrPresentationResult validate_player(
    const HyrPresentationClip *clip,
    const HyrPresentationPlayer *player) {
    if (validate_clip_shape(clip) != HYR_PRESENTATION_OK || player == NULL ||
        player->frame_index >= clip->frame_count ||
        player->elapsed_ticks >= clip->frames[player->frame_index].duration_ticks ||
        player->is_playing > 1u || player->reserved[0] != 0u ||
        player->reserved[1] != 0u || player->reserved[2] != 0u ||
        (player->is_playing == 0u && player->frame_index != (uint16_t)(clip->frame_count - 1u))) {
        return HYR_PRESENTATION_INVALID_ARGUMENT;
    }

    return HYR_PRESENTATION_OK;
}

static HyrPresentationResult validate_atlas(const HyrPresentationAtlas *atlas) {
    size_t required_pixels;
    size_t required_bytes;

    if (atlas == NULL || atlas->pixels == NULL || atlas->width == 0u ||
        atlas->height == 0u || atlas->width > HYR_PRESENTATION_MAX_DIMENSION ||
        atlas->height > HYR_PRESENTATION_MAX_DIMENSION ||
        atlas->pitch_pixels < atlas->width ||
        atlas->pitch_pixels > HYR_PRESENTATION_MAX_DIMENSION) {
        return HYR_PRESENTATION_INVALID_ARGUMENT;
    }

    if ((size_t)atlas->pitch_pixels > SIZE_MAX / (size_t)atlas->height) {
        return HYR_PRESENTATION_OVERFLOW;
    }
    required_pixels = (size_t)atlas->pitch_pixels * (size_t)atlas->height;
    if (required_pixels > HYR_PRESENTATION_MAX_PIXELS ||
        required_pixels > SIZE_MAX / sizeof(uint32_t)) {
        return HYR_PRESENTATION_CAPACITY_EXCEEDED;
    }

    required_bytes = required_pixels * sizeof(uint32_t);
    if (atlas->buffer_bytes < required_bytes) {
        return HYR_PRESENTATION_BUFFER_TOO_SMALL;
    }

    return HYR_PRESENTATION_OK;
}

HyrPresentationResult hyr_presentation_clip_validate(
    const HyrPresentationAtlas *atlas,
    const HyrPresentationClip *clip) {
    HyrPresentationResult result;
    uint16_t index;

    result = validate_atlas(atlas);
    if (result != HYR_PRESENTATION_OK) {
        return result;
    }
    result = validate_clip_shape(clip);
    if (result != HYR_PRESENTATION_OK) {
        return result;
    }

    for (index = 0u; index < clip->frame_count; ++index) {
        const HyrPresentationFrame *frame = &clip->frames[index];
        const uint32_t right = (uint32_t)frame->x + (uint32_t)frame->width;
        const uint32_t bottom = (uint32_t)frame->y + (uint32_t)frame->height;

        if (right > atlas->width || bottom > atlas->height) {
            return HYR_PRESENTATION_INVALID_ARGUMENT;
        }
    }

    return HYR_PRESENTATION_OK;
}

HyrPresentationResult hyr_presentation_animation_start(
    const HyrPresentationClip *clip,
    HyrPresentationPlayer *player) {
    if (validate_clip_shape(clip) != HYR_PRESENTATION_OK || player == NULL) {
        return HYR_PRESENTATION_INVALID_ARGUMENT;
    }

    *player = (HyrPresentationPlayer){ 0 };
    player->is_playing = 1u;
    return HYR_PRESENTATION_OK;
}

static HyrPresentationResult advance_one_tick(
    const HyrPresentationClip *clip,
    HyrPresentationPlayer *player,
    HyrPresentationEvent *event,
    int *has_event) {
    const HyrPresentationFrame *frame;

    *has_event = 0;
    if (player->is_playing == 0u) {
        return HYR_PRESENTATION_OK;
    }

    frame = &clip->frames[player->frame_index];
    ++player->elapsed_ticks;
    if (player->elapsed_ticks < frame->duration_ticks) {
        return HYR_PRESENTATION_OK;
    }

    if ((uint16_t)(player->frame_index + 1u) < clip->frame_count) {
        ++player->frame_index;
    } else if (clip->loop != 0u) {
        if (player->loops_completed == UINT32_MAX) {
            return HYR_PRESENTATION_OVERFLOW;
        }
        ++player->loops_completed;
        player->frame_index = 0u;
    } else {
        player->is_playing = 0u;
        player->elapsed_ticks = (uint16_t)(frame->duration_ticks - 1u);
        return HYR_PRESENTATION_OK;
    }

    player->elapsed_ticks = 0u;
    frame = &clip->frames[player->frame_index];
    if (frame->event_flags != 0u) {
        event->frame_index = player->frame_index;
        event->reserved = 0u;
        event->event_flags = frame->event_flags;
        event->loop_index = player->loops_completed;
        *has_event = 1;
    }

    return HYR_PRESENTATION_OK;
}

HyrPresentationResult hyr_presentation_animation_advance(
    const HyrPresentationClip *clip,
    HyrPresentationPlayer *player,
    uint32_t elapsed_ticks,
    HyrPresentationEvent *events,
    size_t event_capacity,
    size_t *required_events) {
    HyrPresentationPlayer next;
    size_t required = 0u;
    uint32_t tick_index;

    if (validate_player(clip, player) != HYR_PRESENTATION_OK ||
        required_events == NULL || (events == NULL && event_capacity != 0u)) {
        return HYR_PRESENTATION_INVALID_ARGUMENT;
    }
    if (elapsed_ticks > HYR_PRESENTATION_MAX_ADVANCE_TICKS) {
        return HYR_PRESENTATION_CAPACITY_EXCEEDED;
    }

    next = *player;
    for (tick_index = 0u; tick_index < elapsed_ticks; ++tick_index) {
        HyrPresentationEvent event = { 0u, 0u, 0u, 0u };
        int has_event = 0;
        HyrPresentationResult result = advance_one_tick(clip, &next, &event, &has_event);
        if (result != HYR_PRESENTATION_OK) {
            return result;
        }
        if (has_event != 0) {
            ++required;
        }
    }

    *required_events = required;
    if (required > event_capacity) {
        return HYR_PRESENTATION_BUFFER_TOO_SMALL;
    }

    next = *player;
    required = 0u;
    for (tick_index = 0u; tick_index < elapsed_ticks; ++tick_index) {
        HyrPresentationEvent event = { 0u, 0u, 0u, 0u };
        int has_event = 0;
        HyrPresentationResult result = advance_one_tick(clip, &next, &event, &has_event);
        if (result != HYR_PRESENTATION_OK) {
            return result;
        }
        if (has_event != 0) {
            events[required] = event;
            ++required;
        }
    }

    *player = next;
    return HYR_PRESENTATION_OK;
}

HyrPresentationResult hyr_presentation_animation_current_frame(
    const HyrPresentationClip *clip,
    const HyrPresentationPlayer *player,
    const HyrPresentationFrame **frame) {
    if (validate_player(clip, player) != HYR_PRESENTATION_OK || frame == NULL) {
        return HYR_PRESENTATION_INVALID_ARGUMENT;
    }

    *frame = &clip->frames[player->frame_index];
    return HYR_PRESENTATION_OK;
}

static HyrPresentationResult validate_surface(const HyrPresentationSurface *surface) {
    size_t required_pixels;

    if (surface == NULL || surface->pixels == NULL || surface->width == 0u ||
        surface->height == 0u || surface->width > HYR_PRESENTATION_MAX_DIMENSION ||
        surface->height > HYR_PRESENTATION_MAX_DIMENSION ||
        surface->pitch_pixels < surface->width ||
        surface->pitch_pixels > HYR_PRESENTATION_MAX_DIMENSION) {
        return HYR_PRESENTATION_INVALID_ARGUMENT;
    }

    if ((size_t)surface->pitch_pixels > SIZE_MAX / (size_t)surface->height) {
        return HYR_PRESENTATION_OVERFLOW;
    }
    required_pixels = (size_t)surface->pitch_pixels * (size_t)surface->height;
    if (required_pixels > HYR_PRESENTATION_MAX_PIXELS ||
        required_pixels > SIZE_MAX / sizeof(uint32_t)) {
        return HYR_PRESENTATION_CAPACITY_EXCEEDED;
    }
    if (surface->buffer_bytes < required_pixels * sizeof(uint32_t)) {
        return HYR_PRESENTATION_BUFFER_TOO_SMALL;
    }

    return HYR_PRESENTATION_OK;
}

static int memory_ranges_overlap(
    const void *left,
    size_t left_bytes,
    const void *right,
    size_t right_bytes) {
    const uintptr_t left_start = (uintptr_t)left;
    const uintptr_t right_start = (uintptr_t)right;
    uintptr_t left_end;
    uintptr_t right_end;

    if (left_bytes > UINTPTR_MAX - left_start ||
        right_bytes > UINTPTR_MAX - right_start) {
        return 1;
    }
    left_end = left_start + left_bytes;
    right_end = right_start + right_bytes;
    return left_start < right_end && right_start < left_end;
}

static int compare_draw_order(
    const HyrPresentationFighter *left,
    const HyrPresentationFighter *right) {
    if (left->layer != right->layer) {
        return left->layer < right->layer ? -1 : 1;
    }
    if (left->fighter.handle.slot != right->fighter.handle.slot) {
        return left->fighter.handle.slot < right->fighter.handle.slot ? -1 : 1;
    }
    if (left->fighter.handle.generation != right->fighter.handle.generation) {
        return left->fighter.handle.generation < right->fighter.handle.generation ? -1 : 1;
    }
    return 0;
}

static uint32_t multiply_channel(uint32_t left, uint32_t right) {
    return (left * right + 127u) / 255u;
}

static uint32_t blend_pixel(uint32_t destination, uint32_t source, uint32_t tint) {
    const uint32_t source_alpha = multiply_channel(source >> 24u, tint >> 24u);
    const uint32_t source_red = multiply_channel((source >> 16u) & 255u, (tint >> 16u) & 255u);
    const uint32_t source_green = multiply_channel((source >> 8u) & 255u, (tint >> 8u) & 255u);
    const uint32_t source_blue = multiply_channel(source & 255u, tint & 255u);
    const uint32_t destination_alpha = destination >> 24u;
    const uint32_t inverse_alpha = 255u - source_alpha;
    const uint32_t output_alpha =
        source_alpha + multiply_channel(destination_alpha, inverse_alpha);
    uint32_t output_red;
    uint32_t output_green;
    uint32_t output_blue;

    if (source_alpha == 0u) {
        return destination;
    }
    if (output_alpha == 0u) {
        return 0u;
    }

    output_red = (source_red * source_alpha +
        multiply_channel(((destination >> 16u) & 255u) * destination_alpha, inverse_alpha) +
        output_alpha / 2u) / output_alpha;
    output_green = (source_green * source_alpha +
        multiply_channel(((destination >> 8u) & 255u) * destination_alpha, inverse_alpha) +
        output_alpha / 2u) / output_alpha;
    output_blue = (source_blue * source_alpha +
        multiply_channel((destination & 255u) * destination_alpha, inverse_alpha) +
        output_alpha / 2u) / output_alpha;

    return (output_alpha << 24u) | (output_red << 16u) |
        (output_green << 8u) | output_blue;
}

static int64_t floor_q16(int64_t value) {
    if (value >= 0) {
        return value / HYR_PRESENTATION_Q16_ONE;
    }
    return -((-value + HYR_PRESENTATION_Q16_ONE - 1) / HYR_PRESENTATION_Q16_ONE);
}

static HyrPresentationResult validate_fighter(
    const HyrPresentationFighter *fighter,
    const HyrPresentationSurface *target) {
    HyrPresentationResult result;
    size_t atlas_pixels;
    size_t atlas_bytes;

    if (fighter == NULL || fighter->fighter.is_active != 1u ||
        fighter->fighter.handle.slot >= HYR_COMBAT_MAX_FIGHTERS ||
        fighter->fighter.handle.generation == 0u ||
        fighter->fighter.facing > HYR_FACING_NE ||
        fighter->flip_x > 1u || fighter->flip_y > 1u ||
        fighter->scale_x_q16 <= 0 || fighter->scale_y_q16 <= 0 ||
        fighter->scale_x_q16 > HYR_PRESENTATION_MAX_SCALE_Q16 ||
        fighter->scale_y_q16 > HYR_PRESENTATION_MAX_SCALE_Q16 ||
        fighter->clip == NULL || fighter->player == NULL) {
        return HYR_PRESENTATION_INVALID_ARGUMENT;
    }

    result = hyr_presentation_clip_validate(&fighter->atlas, fighter->clip);
    if (result != HYR_PRESENTATION_OK) {
        return result;
    }
    if (validate_player(fighter->clip, fighter->player) != HYR_PRESENTATION_OK) {
        return HYR_PRESENTATION_INVALID_ARGUMENT;
    }

    atlas_pixels = (size_t)fighter->atlas.pitch_pixels * (size_t)fighter->atlas.height;
    atlas_bytes = atlas_pixels * sizeof(uint32_t);
    if (memory_ranges_overlap(
            fighter->atlas.pixels, atlas_bytes,
            target->pixels,
            (size_t)target->pitch_pixels * (size_t)target->height * sizeof(uint32_t))) {
        return HYR_PRESENTATION_INVALID_ARGUMENT;
    }

    return HYR_PRESENTATION_OK;
}

static void draw_fighter(
    const HyrPresentationFighter *fighter,
    HyrPresentationSurface target,
    HyrPresentationCamera camera) {
    const HyrPresentationFrame *frame =
        &fighter->clip->frames[fighter->player->frame_index];
    const int64_t scale_x =
        ((int64_t)fighter->scale_x_q16 * camera.zoom_q16) / HYR_PRESENTATION_Q16_ONE;
    const int64_t scale_y =
        ((int64_t)fighter->scale_y_q16 * camera.zoom_q16) / HYR_PRESENTATION_Q16_ONE;
    const uint64_t scaled_width_value =
        ((uint64_t)frame->width * (uint64_t)scale_x +
         (uint64_t)HYR_PRESENTATION_Q16_ONE / 2u) /
        (uint64_t)HYR_PRESENTATION_Q16_ONE;
    const uint64_t scaled_height_value =
        ((uint64_t)frame->height * (uint64_t)scale_y +
         (uint64_t)HYR_PRESENTATION_Q16_ONE / 2u) /
        (uint64_t)HYR_PRESENTATION_Q16_ONE;
    const int64_t scaled_width = (int64_t)(scaled_width_value == 0u ? 1u : scaled_width_value);
    const int64_t scaled_height = (int64_t)(scaled_height_value == 0u ? 1u : scaled_height_value);
    const int64_t center_x_q16 =
        (((int64_t)fighter->fighter.position.x - camera.x_q16) * camera.zoom_q16) /
        HYR_PRESENTATION_Q16_ONE + ((int64_t)target.width / 2) * HYR_PRESENTATION_Q16_ONE;
    const int64_t center_y_q16 =
        (((int64_t)fighter->fighter.position.y - camera.y_q16) * camera.zoom_q16) /
        HYR_PRESENTATION_Q16_ONE + ((int64_t)target.height / 2) * HYR_PRESENTATION_Q16_ONE;
    const int64_t left = floor_q16(center_x_q16 - (int64_t)frame->pivot_x * scale_x);
    const int64_t top = floor_q16(center_y_q16 - (int64_t)frame->pivot_y * scale_y);
    const int64_t right = left + scaled_width;
    const int64_t bottom = top + scaled_height;
    const int64_t clip_left = left < 0 ? 0 : left;
    const int64_t clip_top = top < 0 ? 0 : top;
    const int64_t clip_right = right > (int64_t)target.width ? (int64_t)target.width : right;
    const int64_t clip_bottom = bottom > (int64_t)target.height ? (int64_t)target.height : bottom;
    const int mirror_x = (fighter->flip_x != 0u) ^
        (fighter->fighter.facing == HYR_FACING_W ||
         fighter->fighter.facing == HYR_FACING_SW ||
         fighter->fighter.facing == HYR_FACING_NW);
    const int mirror_y = fighter->flip_y != 0u;
    int64_t destination_y;

    for (destination_y = clip_top; destination_y < clip_bottom; ++destination_y) {
        const uint64_t local_y = (uint64_t)(destination_y - top);
        uint32_t source_y = (uint32_t)((local_y * frame->height) / (uint64_t)scaled_height);
        int64_t destination_x;

        if (source_y >= frame->height) {
            source_y = (uint32_t)frame->height - 1u;
        }
        if (mirror_y != 0) {
            source_y = (uint32_t)frame->height - 1u - source_y;
        }

        for (destination_x = clip_left; destination_x < clip_right; ++destination_x) {
            const uint64_t local_x = (uint64_t)(destination_x - left);
            uint32_t source_x = (uint32_t)((local_x * frame->width) / (uint64_t)scaled_width);
            const size_t atlas_index =
                (size_t)(frame->y + source_y) * fighter->atlas.pitch_pixels +
                (size_t)(frame->x + source_x);
            const size_t target_index =
                (size_t)destination_y * target.pitch_pixels + (size_t)destination_x;

            if (source_x >= frame->width) {
                source_x = (uint32_t)frame->width - 1u;
            }
            if (mirror_x != 0) {
                source_x = (uint32_t)frame->width - 1u - source_x;
            }

            target.pixels[target_index] = blend_pixel(
                target.pixels[target_index],
                fighter->atlas.pixels[atlas_index],
                fighter->tint_argb);
        }
    }
}

HyrPresentationResult hyr_presentation_render(
    const HyrPresentationFighter *fighters,
    size_t fighter_count,
    HyrPresentationSurface target,
    HyrPresentationCamera camera,
    uint32_t clear_argb) {
    uint8_t order[HYR_PRESENTATION_MAX_FIGHTERS];
    size_t index;
    HyrPresentationResult result;
    size_t target_bytes;

    if ((fighters == NULL && fighter_count != 0u) ||
        fighter_count > HYR_PRESENTATION_MAX_FIGHTERS ||
        camera.zoom_q16 <= 0 ||
        camera.zoom_q16 > HYR_PRESENTATION_MAX_SCALE_Q16) {
        return fighter_count > HYR_PRESENTATION_MAX_FIGHTERS ?
            HYR_PRESENTATION_CAPACITY_EXCEEDED : HYR_PRESENTATION_INVALID_ARGUMENT;
    }

    result = validate_surface(&target);
    if (result != HYR_PRESENTATION_OK) {
        return result;
    }
    target_bytes = (size_t)target.pitch_pixels * (size_t)target.height * sizeof(uint32_t);

    for (index = 0u; index < fighter_count; ++index) {
        size_t previous;
        result = validate_fighter(&fighters[index], &target);
        if (result != HYR_PRESENTATION_OK) {
            return result;
        }
        for (previous = 0u; previous < index; ++previous) {
            if (fighters[previous].fighter.handle.slot == fighters[index].fighter.handle.slot) {
                return HYR_PRESENTATION_INVALID_ARGUMENT;
            }
        }
        if (memory_ranges_overlap(
                fighters[index].atlas.pixels,
                (size_t)fighters[index].atlas.pitch_pixels *
                    (size_t)fighters[index].atlas.height * sizeof(uint32_t),
                target.pixels, target_bytes)) {
            return HYR_PRESENTATION_INVALID_ARGUMENT;
        }
        order[index] = (uint8_t)index;
    }

    for (index = 1u; index < fighter_count; ++index) {
        const uint8_t current = order[index];
        size_t position = index;

        while (position > 0u &&
               compare_draw_order(&fighters[current], &fighters[order[position - 1u]]) < 0) {
            order[position] = order[position - 1u];
            --position;
        }
        order[position] = current;
    }

    for (index = 0u; index < target.height; ++index) {
        uint32_t x;
        for (x = 0u; x < target.width; ++x) {
            target.pixels[index * target.pitch_pixels + x] = clear_argb;
        }
    }

    for (index = 0u; index < fighter_count; ++index) {
        draw_fighter(&fighters[order[index]], target, camera);
    }

    return HYR_PRESENTATION_OK;
}
