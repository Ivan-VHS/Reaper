#include "hyr/hyr.h"

#include <stdint.h>
#include <string.h>

#define F_SPRITE UINT32_C(8)

static uint16_t read_u16_le(const uint8_t *bytes) {
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8));
}

static uint32_t read_u32_le(const uint8_t *bytes) {
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) |
           ((uint32_t)bytes[3] << 24);
}

static void hash_byte(uint64_t *hash, uint8_t value) {
    *hash ^= (uint64_t)value;
    *hash *= UINT64_C(1099511628211);
}

static void hash_u32(uint64_t *hash, uint32_t value) {
    unsigned shift;
    for (shift = 0u; shift < 32u; shift += 8u) {
        hash_byte(hash, (uint8_t)(value >> shift));
    }
}

static uint64_t hash_pixels(
    const uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    uint32_t pitch_pixels) {
    uint64_t hash = UINT64_C(14695981039346656037);
    uint32_t y;
    uint32_t x;

    hash_u32(&hash, width);
    hash_u32(&hash, height);
    for (y = 0u; y < height; ++y) {
        for (x = 0u; x < width; ++x) {
            hash_u32(&hash, pixels[(size_t)y * pitch_pixels + x]);
        }
    }
    return hash;
}

static int ranges_overlap(
    const void *left,
    size_t left_size,
    const void *right,
    size_t right_size) {
    uintptr_t left_begin = (uintptr_t)left;
    uintptr_t right_begin = (uintptr_t)right;
    uintptr_t left_end;
    uintptr_t right_end;

    if (left_size > UINTPTR_MAX - left_begin ||
        right_size > UINTPTR_MAX - right_begin) {
        return 1;
    }
    left_end = left_begin + left_size;
    right_end = right_begin + right_size;
    return left_begin < right_end && right_begin < left_end;
}

HyrStatus hyr_texture_register_argb8888(
    HyrWorld *world,
    const uint32_t *pixels,
    size_t buffer_bytes,
    uint32_t width,
    uint32_t height,
    uint32_t pitch_pixels,
    HyrTextureHandle *out_handle) {
    size_t required_pixels;
    size_t required_bytes;
    uint32_t index;

    if (world == NULL || world->world_id == 0u || world->tick_hz == 0u ||
        pixels == NULL || out_handle == NULL || width == 0u || height == 0u ||
        width > HYR_MAX_TEXTURE_DIMENSION || height > HYR_MAX_TEXTURE_DIMENSION ||
        pitch_pixels < width || pitch_pixels > HYR_MAX_TEXTURE_DIMENSION ||
        (uint64_t)width * (uint64_t)height > HYR_MAX_TEXTURE_PIXELS ||
        (size_t)pitch_pixels > SIZE_MAX / (size_t)height) {
        return HYR_INVALID;
    }

    required_pixels = (size_t)pitch_pixels * (size_t)height;
    if (required_pixels > SIZE_MAX / sizeof(uint32_t)) {
        return HYR_OVERFLOW;
    }
    required_bytes = required_pixels * sizeof(uint32_t);
    if (buffer_bytes < required_bytes) {
        return HYR_BUFFER_SMALL;
    }

    for (index = 0u; index < HYR_MAX_TEXTURES; ++index) {
        HyrTextureSlot *slot = &world->textures[index];
        if (slot->active == 0u && slot->generation != 0u &&
            slot->generation != UINT32_MAX) {
            slot->pixels = pixels;
            slot->buffer_bytes = buffer_bytes;
            slot->width = width;
            slot->height = height;
            slot->pitch_pixels = pitch_pixels;
            slot->content_hash = hash_pixels(pixels, width, height, pitch_pixels);
            slot->active = 1u;
            *out_handle = (HyrTextureHandle){world->world_id, index, slot->generation};
            return HYR_OK;
        }
    }
    return HYR_CAPACITY;
}

HyrStatus hyr_texture_unregister(HyrWorld *world, HyrTextureHandle handle) {
    HyrTextureSlot *slot;
    uint32_t index;
    uint32_t next_generation;

    if (world == NULL || handle.world_id != world->world_id ||
        handle.index >= HYR_MAX_TEXTURES || handle.generation == 0u) {
        return HYR_STALE;
    }
    slot = &world->textures[handle.index];
    if (slot->active != 1u || slot->generation != handle.generation) {
        return HYR_STALE;
    }

    for (index = 0u; index < HYR_MAX_ENTITIES; ++index) {
        const HyrEntity *entity = &world->entities[index];
        if (entity->active == 1u && (entity->flags & F_SPRITE) != 0u &&
            entity->sprite.texture_generation == handle.generation &&
            entity->sprite.texture_index == handle.index) {
            return HYR_BUSY;
        }
    }

    next_generation = slot->generation + 1u;
    memset(slot, 0, sizeof(*slot));
    if (next_generation == 0u) {
        slot->generation = UINT32_MAX;
        slot->active = 2u;
    } else {
        slot->generation = next_generation;
    }
    return HYR_OK;
}

HyrStatus hyr_sprite_texture_set(
    HyrWorld *world,
    HyrHandle entity_handle,
    HyrTextureHandle texture_handle,
    uint32_t source_x,
    uint32_t source_y,
    uint32_t source_width,
    uint32_t source_height,
    int32_t destination_width,
    int32_t destination_height,
    int32_t layer,
    uint32_t tint_argb) {
    HyrEntity *entity;
    HyrTextureSlot *texture;
    HyrSprite sprite;

    if (world == NULL || entity_handle.world_id != world->world_id ||
        entity_handle.index >= HYR_MAX_ENTITIES || entity_handle.generation == 0u) {
        return HYR_STALE;
    }
    entity = &world->entities[entity_handle.index];
    if (entity->active != 1u || entity->generation != entity_handle.generation) {
        return HYR_STALE;
    }

    if (texture_handle.world_id != world->world_id ||
        texture_handle.index >= HYR_MAX_TEXTURES || texture_handle.generation == 0u) {
        return HYR_STALE;
    }
    texture = &world->textures[texture_handle.index];
    if (texture->active != 1u || texture->generation != texture_handle.generation) {
        return HYR_STALE;
    }

    if (source_width == 0u || source_height == 0u ||
        source_x > texture->width || source_y > texture->height ||
        source_width > texture->width - source_x ||
        source_height > texture->height - source_y ||
        destination_width <= 0 || destination_height <= 0 ||
        destination_width > (int32_t)HYR_MAX_TEXTURE_DIMENSION ||
        destination_height > (int32_t)HYR_MAX_TEXTURE_DIMENSION) {
        return HYR_INVALID;
    }

    memset(&sprite, 0, sizeof(sprite));
    sprite.color = tint_argb;
    sprite.width = destination_width;
    sprite.height = destination_height;
    sprite.layer = layer;
    sprite.texture_index = texture_handle.index;
    sprite.texture_generation = texture_handle.generation;
    sprite.source_x = source_x;
    sprite.source_y = source_y;
    sprite.source_width = source_width;
    sprite.source_height = source_height;
    entity->sprite = sprite;
    entity->flags |= F_SPRITE;
    return HYR_OK;
}

HyrStatus hyr_bmp_decode_argb8888(
    const uint8_t *encoded,
    size_t encoded_bytes,
    uint32_t *output_pixels,
    size_t output_capacity_bytes,
    HyrImageInfo *out_info) {
    uint32_t pixel_offset;
    uint32_t dib_size;
    uint32_t raw_width;
    uint32_t raw_height;
    uint32_t width;
    uint32_t height;
    uint32_t compression;
    uint16_t planes;
    uint16_t bits_per_pixel;
    uint32_t bytes_per_pixel;
    uint64_t row_bytes;
    uint64_t row_stride;
    uint64_t source_bytes;
    uint64_t output_bytes;
    uint32_t y;
    int top_down;

    if (encoded == NULL || output_pixels == NULL || out_info == NULL) {
        return HYR_INVALID;
    }
    if (encoded_bytes < 54u) {
        return HYR_BUFFER_SMALL;
    }
    if (encoded[0] != (uint8_t)'B' || encoded[1] != (uint8_t)'M') {
        return HYR_INVALID;
    }

    pixel_offset = read_u32_le(&encoded[10]);
    dib_size = read_u32_le(&encoded[14]);
    raw_width = read_u32_le(&encoded[18]);
    raw_height = read_u32_le(&encoded[22]);
    planes = read_u16_le(&encoded[26]);
    bits_per_pixel = read_u16_le(&encoded[28]);
    compression = read_u32_le(&encoded[30]);

    if (dib_size < 40u || UINT64_C(14) + dib_size > encoded_bytes ||
        raw_width == 0u || raw_width > HYR_MAX_TEXTURE_DIMENSION ||
        raw_height == 0u || raw_height == UINT32_C(0x80000000) ||
        planes != 1u || (bits_per_pixel != 24u && bits_per_pixel != 32u) ||
        compression != 0u) {
        return HYR_INVALID;
    }

    top_down = (raw_height & UINT32_C(0x80000000)) != 0u;
    width = raw_width;
    height = top_down ? (~raw_height + 1u) : raw_height;
    if (height == 0u || height > HYR_MAX_TEXTURE_DIMENSION ||
        (uint64_t)width * (uint64_t)height > HYR_MAX_TEXTURE_PIXELS) {
        return HYR_INVALID;
    }

    bytes_per_pixel = (uint32_t)bits_per_pixel / 8u;
    row_bytes = (uint64_t)width * bytes_per_pixel;
    row_stride = (row_bytes + UINT64_C(3)) & ~UINT64_C(3);
    source_bytes = row_stride * height;
    output_bytes = (uint64_t)width * height * sizeof(uint32_t);

    if ((uint64_t)pixel_offset < UINT64_C(14) + dib_size ||
        (uint64_t)pixel_offset > encoded_bytes ||
        source_bytes > (uint64_t)encoded_bytes - pixel_offset) {
        return HYR_BUFFER_SMALL;
    }
    if (output_bytes > SIZE_MAX || output_capacity_bytes < (size_t)output_bytes) {
        return HYR_BUFFER_SMALL;
    }
    if (ranges_overlap(encoded, encoded_bytes, output_pixels, (size_t)output_bytes)) {
        return HYR_INVALID;
    }

    for (y = 0u; y < height; ++y) {
        uint32_t source_y = top_down ? y : (height - 1u - y);
        const uint8_t *row = &encoded[(size_t)pixel_offset +
            (size_t)((uint64_t)source_y * row_stride)];
        uint32_t x;
        for (x = 0u; x < width; ++x) {
            const uint8_t *pixel = &row[(size_t)x * bytes_per_pixel];
            uint32_t blue = pixel[0];
            uint32_t green = pixel[1];
            uint32_t red = pixel[2];
            /* BI_RGB 32-bit alpha is reserved, so output is explicitly opaque. */
            output_pixels[(size_t)y * width + x] =
                UINT32_C(0xff000000) | (red << 16) | (green << 8) | blue;
        }
    }

    *out_info = (HyrImageInfo){width, height, width, (size_t)output_bytes};
    return HYR_OK;
}
