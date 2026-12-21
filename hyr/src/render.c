#include "hyr/hyr.h"

#include <stdint.h>

#define F_TRANSFORM UINT32_C(1)
#define F_SPRITE UINT32_C(8)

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

    if (output_alpha == 0u) {
        return 0u;
    }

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

static const HyrTextureSlot *resolve_sprite_texture(
    const HyrWorld *world,
    const HyrSprite *sprite) {
    const HyrTextureSlot *texture;

    if (sprite->texture_generation == 0u) {
        return NULL;
    }
    if (sprite->texture_index >= HYR_MAX_TEXTURES) {
        return NULL;
    }

    texture = &world->textures[sprite->texture_index];
    if (texture->active != 1u || texture->generation != sprite->texture_generation ||
        texture->pixels == NULL || sprite->source_width == 0u ||
        sprite->source_height == 0u || sprite->source_x > texture->width ||
        sprite->source_y > texture->height ||
        sprite->source_width > texture->width - sprite->source_x ||
        sprite->source_height > texture->height - sprite->source_y) {
        return NULL;
    }
    return texture;
}

HyrStatus hyr_render(
    const HyrWorld *world,
    HyrSurface destination,
    HyrCamera camera,
    uint32_t clear_argb) {
    uint32_t order[HYR_MAX_ENTITIES];
    uint32_t count = 0u;
    uint32_t index;
    size_t required_pixels;

    if (world == NULL || world->world_id == 0u || world->tick_hz == 0u ||
        destination.pixels == NULL || destination.width == 0u ||
        destination.height == 0u || destination.width > 16384u ||
        destination.height > 16384u || destination.pitch_pixels < destination.width ||
        camera.zoom <= 0 || camera.zoom > 16 * HYR_Q16_ONE) {
        return HYR_INVALID;
    }
    if ((size_t)destination.pitch_pixels > SIZE_MAX / (size_t)destination.height) {
        return HYR_INVALID;
    }
    required_pixels = (size_t)destination.pitch_pixels * destination.height;
    if (required_pixels > SIZE_MAX / sizeof(uint32_t) ||
        required_pixels * sizeof(uint32_t) > destination.buffer_bytes) {
        return HYR_INVALID;
    }

    /* Reject corrupt texture bindings before clearing or drawing into the surface. */
    for (index = 0u; index < HYR_MAX_ENTITIES; ++index) {
        const HyrEntity *entity = &world->entities[index];
        if (entity->active == 1u &&
            (entity->flags & (F_TRANSFORM | F_SPRITE)) == (F_TRANSFORM | F_SPRITE)) {
            if (entity->transform.sx < 0 || entity->transform.sy < 0 ||
                entity->transform.sx > INT32_C(64) * HYR_Q16_ONE ||
                entity->transform.sy > INT32_C(64) * HYR_Q16_ONE ||
                entity->sprite.width <= 0 || entity->sprite.height <= 0 ||
                entity->sprite.width > (int32_t)HYR_MAX_TEXTURE_DIMENSION ||
                entity->sprite.height > (int32_t)HYR_MAX_TEXTURE_DIMENSION) {
                return HYR_INVALID;
            }
            if (entity->sprite.texture_generation != 0u &&
                resolve_sprite_texture(world, &entity->sprite) == NULL) {
                return HYR_STALE;
            }
        }
    }

    for (index = 0u; index < destination.height; ++index) {
        uint32_t x;
        for (x = 0u; x < destination.width; ++x) {
            destination.pixels[(size_t)index * destination.pitch_pixels + x] = clear_argb;
        }
    }

    /* Insertion sort is bounded by the fixed entity capacity and stable for equal layers. */
    for (index = 0u; index < HYR_MAX_ENTITIES; ++index) {
        const HyrEntity *entity = &world->entities[index];
        if (entity->active == 1u &&
            (entity->flags & (F_TRANSFORM | F_SPRITE)) == (F_TRANSFORM | F_SPRITE)) {
            uint32_t at = count;
            while (at > 0u &&
                world->entities[order[at - 1u]].sprite.layer > entity->sprite.layer) {
                order[at] = order[at - 1u];
                --at;
            }
            order[at] = index;
            ++count;
        }
    }

    for (index = 0u; index < count; ++index) {
        const HyrEntity *entity = &world->entities[order[index]];
        const HyrSprite *sprite = &entity->sprite;
        const HyrTextureSlot *texture = resolve_sprite_texture(world, sprite);
        int64_t zoom = camera.zoom;
        int64_t width = (int64_t)sprite->width * zoom / HYR_Q16_ONE;
        int64_t height = (int64_t)sprite->height * zoom / HYR_Q16_ONE;
        int64_t x;
        int64_t y;
        int64_t right;
        int64_t bottom;
        int64_t left_clip;
        int64_t top_clip;
        int64_t right_clip;
        int64_t bottom_clip;
        int64_t py;

        width = width * (entity->transform.sx > 0 ? entity->transform.sx : HYR_Q16_ONE) /
            HYR_Q16_ONE;
        height = height * (entity->transform.sy > 0 ? entity->transform.sy : HYR_Q16_ONE) /
            HYR_Q16_ONE;
        x = ((int64_t)entity->transform.x - camera.x) * zoom /
            ((int64_t)HYR_Q16_ONE * HYR_Q16_ONE) - width / 2;
        y = ((int64_t)entity->transform.y - camera.y) * zoom /
            ((int64_t)HYR_Q16_ONE * HYR_Q16_ONE) - height / 2;
        if (width < 1 || height < 1 || width > 32768 || height > 32768) {
            continue;
        }

        right = x + width;
        bottom = y + height;
        left_clip = x < 0 ? 0 : x;
        top_clip = y < 0 ? 0 : y;
        right_clip = right > (int64_t)destination.width ? destination.width : right;
        bottom_clip = bottom > (int64_t)destination.height ? destination.height : bottom;
        if (left_clip >= right_clip || top_clip >= bottom_clip) {
            continue;
        }

        for (py = top_clip; py < bottom_clip; ++py) {
            int64_t px;
            uint32_t source_y = texture == NULL ? 0u :
                sprite->source_y + (uint32_t)(((py - y) * sprite->source_height) / height);
            for (px = left_clip; px < right_clip; ++px) {
                size_t destination_position =
                    (size_t)py * destination.pitch_pixels + (size_t)px;
                uint32_t source_pixel = sprite->color;

                if (texture != NULL) {
                    uint32_t source_x = sprite->source_x +
                        (uint32_t)(((px - x) * sprite->source_width) / width);
                    source_pixel = texture->pixels[(size_t)source_y *
                        texture->pitch_pixels + source_x];
                    source_pixel = modulate_argb8888(source_pixel, sprite->color);
                }
                destination.pixels[destination_position] =
                    blend_argb8888(destination.pixels[destination_position], source_pixel);
            }
        }
    }

    return HYR_OK;
}
