#include "hyr/hyr.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

#define F_TRANSFORM UINT32_C(1)
#define F_SPRITE UINT32_C(8)

static int draw_ranges_overlap(
    const void *left,
    size_t left_size,
    const void *right,
    size_t right_size) {
    uintptr_t left_begin = (uintptr_t)left;
    uintptr_t right_begin = (uintptr_t)right;
    if (left_size > UINTPTR_MAX - left_begin ||
        right_size > UINTPTR_MAX - right_begin) return 1;
    return left_begin < right_begin + right_size &&
        right_begin < left_begin + left_size;
}

static const HyrTextureSlot *resolve_texture(
    const HyrWorld *world,
    const HyrSprite *sprite) {
    const HyrTextureSlot *slot;
    if (sprite->texture_generation == 0u) return NULL;
    if (sprite->texture_index >= HYR_MAX_TEXTURES) return NULL;
    slot = &world->textures[sprite->texture_index];
    if (slot->active != 1u || slot->generation != sprite->texture_generation ||
        slot->pixels == NULL || sprite->source_width == 0u ||
        sprite->source_height == 0u || sprite->source_x > slot->width ||
        sprite->source_y > slot->height ||
        sprite->source_width > slot->width - sprite->source_x ||
        sprite->source_height > slot->height - sprite->source_y) {
        return NULL;
    }
    return slot;
}

/* One canonical transform, validation and stable layer-order path for every
 * renderer. The returned list contains no pointers into caller-owned assets. */
HyrStatus hyr_build_draw_list(
    const HyrWorld *world,
    HyrCamera camera,
    HyrDrawCommand *commands,
    size_t capacity,
    size_t *required) {
    HyrDrawCommand ordered[HYR_MAX_ENTITIES];
    size_t count = 0u;
    uint32_t index;
    int64_t zoom;

    if (world == NULL || world->world_id == 0u || world->tick_hz == 0u ||
        required == NULL || (commands == NULL && capacity != 0u) ||
        capacity > SIZE_MAX / sizeof(*commands) ||
        camera.zoom <= 0 || camera.zoom > 16 * HYR_Q16_ONE) {
        return HYR_INVALID;
    }
    if (draw_ranges_overlap(world, sizeof(*world), required, sizeof(*required)) ||
        (commands != NULL &&
         (draw_ranges_overlap(world, sizeof(*world), commands,
                              capacity * sizeof(*commands)) ||
          draw_ranges_overlap(required, sizeof(*required), commands,
                              capacity * sizeof(*commands))))) {
        return HYR_INVALID;
    }
    zoom = camera.zoom;

    for (index = 0u; index < HYR_MAX_ENTITIES; ++index) {
        const HyrEntity *entity = &world->entities[index];
        const HyrSprite *sprite = &entity->sprite;
        int64_t width;
        int64_t height;
        int64_t x;
        int64_t y;
        HyrDrawCommand command;
        size_t at;

        if (entity->active != 1u ||
            (entity->flags & (F_TRANSFORM | F_SPRITE)) != (F_TRANSFORM | F_SPRITE)) {
            continue;
        }

        if (entity->transform.sx < 0 || entity->transform.sy < 0 ||
            entity->transform.sx > INT32_C(64) * HYR_Q16_ONE ||
            entity->transform.sy > INT32_C(64) * HYR_Q16_ONE ||
            sprite->width <= 0 || sprite->height <= 0 ||
            sprite->width > (int32_t)HYR_MAX_TEXTURE_DIMENSION ||
            sprite->height > (int32_t)HYR_MAX_TEXTURE_DIMENSION) {
            return HYR_INVALID;
        }
        if (sprite->texture_generation != 0u &&
            resolve_texture(world, sprite) == NULL) {
            return HYR_STALE;
        }

        width = (int64_t)sprite->width * zoom / HYR_Q16_ONE;
        height = (int64_t)sprite->height * zoom / HYR_Q16_ONE;
        width = width *
            (entity->transform.sx > 0 ? entity->transform.sx : HYR_Q16_ONE) /
            HYR_Q16_ONE;
        height = height *
            (entity->transform.sy > 0 ? entity->transform.sy : HYR_Q16_ONE) /
            HYR_Q16_ONE;
        if (width < 1 || height < 1 || width > 32768 || height > 32768) {
            continue;
        }

        x = ((int64_t)entity->transform.x - camera.x) * zoom /
            ((int64_t)HYR_Q16_ONE * HYR_Q16_ONE) - width / 2;
        y = ((int64_t)entity->transform.y - camera.y) * zoom /
            ((int64_t)HYR_Q16_ONE * HYR_Q16_ONE) - height / 2;
        if (x < INT32_MIN || x > INT32_MAX ||
            y < INT32_MIN || y > INT32_MAX) {
            continue;
        }

        command = (HyrDrawCommand){
            (int32_t)x,
            (int32_t)y,
            (int32_t)width,
            (int32_t)height,
            sprite->layer,
            sprite->color,
            sprite->texture_index,
            sprite->texture_generation,
            sprite->source_x,
            sprite->source_y,
            sprite->source_width,
            sprite->source_height,
            index,
            entity->generation
        };

        /* Stable insertion sort: equal layers retain entity-slot order. */
        at = count;
        while (at > 0u && ordered[at - 1u].layer > command.layer) {
            ordered[at] = ordered[at - 1u];
            --at;
        }
        ordered[at] = command;
        ++count;
    }

    *required = count;
    if (capacity < count) return HYR_BUFFER_SMALL;
    if (count > 0u) {
        memcpy(commands, ordered, count * sizeof(ordered[0]));
    }
    return HYR_OK;
}

static uint32_t blend_argb8888(uint32_t destination, uint32_t source) {
    uint32_t source_alpha = source >> 24;
    uint32_t destination_alpha = destination >> 24;
    uint32_t inverse_alpha = 255u - source_alpha;
    uint32_t output_alpha = source_alpha +
        (destination_alpha * inverse_alpha + 127u) / 255u;
    uint32_t red_premultiplied;
    uint32_t green_premultiplied;
    uint32_t blue_premultiplied;
    uint32_t red;
    uint32_t green;
    uint32_t blue;

    if (output_alpha == 0u) return 0u;

    red_premultiplied = ((source >> 16) & 255u) * source_alpha +
        ((((destination >> 16) & 255u) * destination_alpha * inverse_alpha + 127u) / 255u);
    green_premultiplied = ((source >> 8) & 255u) * source_alpha +
        ((((destination >> 8) & 255u) * destination_alpha * inverse_alpha + 127u) / 255u);
    blue_premultiplied = (source & 255u) * source_alpha +
        (((destination & 255u) * destination_alpha * inverse_alpha + 127u) / 255u);

    red = (red_premultiplied + output_alpha / 2u) / output_alpha;
    green = (green_premultiplied + output_alpha / 2u) / output_alpha;
    blue = (blue_premultiplied + output_alpha / 2u) / output_alpha;
    return (output_alpha << 24) | (red << 16) | (green << 8) | blue;
}

static uint32_t modulate_argb8888(uint32_t pixel, uint32_t tint) {
    uint32_t alpha = ((pixel >> 24) * (tint >> 24) + 127u) / 255u;
    uint32_t red = (((pixel >> 16) & 255u) * ((tint >> 16) & 255u) + 127u) / 255u;
    uint32_t green = (((pixel >> 8) & 255u) * ((tint >> 8) & 255u) + 127u) / 255u;
    uint32_t blue = ((pixel & 255u) * (tint & 255u) + 127u) / 255u;
    return (alpha << 24) | (red << 16) | (green << 8) | blue;
}

HyrStatus hyr_render(
    const HyrWorld *world,
    HyrSurface destination,
    HyrCamera camera,
    uint32_t clear_argb) {
    HyrDrawCommand commands[HYR_MAX_ENTITIES];
    size_t command_count = 0u;
    size_t required_pixels;
    size_t command_index;
    uint32_t y;

    if (world == NULL || destination.pixels == NULL ||
        destination.width == 0u || destination.height == 0u ||
        destination.width > 16384u || destination.height > 16384u ||
        destination.pitch_pixels < destination.width ||
        (size_t)destination.pitch_pixels > SIZE_MAX / (size_t)destination.height) {
        return HYR_INVALID;
    }
    required_pixels = (size_t)destination.pitch_pixels * destination.height;
    if (required_pixels > SIZE_MAX / sizeof(uint32_t) ||
        required_pixels * sizeof(uint32_t) > destination.buffer_bytes) {
        return HYR_INVALID;
    }

    /* Build and validate every command before modifying the destination. */
    {
        HyrStatus status = hyr_build_draw_list(
            world, camera, commands, HYR_MAX_ENTITIES, &command_count);
        if (status != HYR_OK) return status;
    }

    for (y = 0u; y < destination.height; ++y) {
        uint32_t x;
        for (x = 0u; x < destination.width; ++x) {
            destination.pixels[(size_t)y * destination.pitch_pixels + x] = clear_argb;
        }
    }

    for (command_index = 0u; command_index < command_count; ++command_index) {
        const HyrDrawCommand *command = &commands[command_index];
        const HyrTextureSlot *texture = NULL;
        int64_t x = command->x;
        int64_t y_pos = command->y;
        int64_t width = command->width;
        int64_t height = command->height;
        int64_t left = x < 0 ? 0 : x;
        int64_t top = y_pos < 0 ? 0 : y_pos;
        int64_t right = x + width;
        int64_t bottom = y_pos + height;
        int64_t right_clip = right > (int64_t)destination.width
            ? destination.width : right;
        int64_t bottom_clip = bottom > (int64_t)destination.height
            ? destination.height : bottom;
        int64_t py;

        if (command->texture_generation != 0u) {
            texture = &world->textures[command->texture_index];
        }
        if (left >= right_clip || top >= bottom_clip) continue;

        for (py = top; py < bottom_clip; ++py) {
            int64_t px;
            uint32_t source_y = texture == NULL ? 0u :
                command->source_y +
                (uint32_t)(((py - y_pos) * command->source_height) / height);
            if (py < 0) continue;
            for (px = left; px < right_clip; ++px) {
                size_t destination_position =
                    (size_t)py * destination.pitch_pixels + (size_t)px;
                uint32_t source_pixel = command->color;

                if (texture != NULL) {
                    uint32_t source_x = command->source_x +
                        (uint32_t)(((px - x) * command->source_width) / width);
                    source_pixel = texture->pixels[
                        (size_t)source_y * texture->pitch_pixels + source_x];
                    source_pixel = modulate_argb8888(source_pixel, command->color);
                }
                destination.pixels[destination_position] =
                    blend_argb8888(destination.pixels[destination_position], source_pixel);
            }
        }
    }

    return HYR_OK;
}
