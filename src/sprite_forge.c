#include "reaper/sprite_forge.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define SPRITE_FORGE_BUCKET_COUNT 256u
#define SPRITE_FORGE_MAX_ANALYSIS_SAMPLES 1048576u
#define SPRITE_FORGE_CHANNEL_MAX 255u
#define SPRITE_FORGE_FIXED_ONE 65536u

typedef struct {
    uint32_t draw_x;
    uint32_t draw_y;
    uint32_t draw_width;
    uint32_t draw_height;
    uint32_t crop_x;
    uint32_t crop_y;
    uint32_t crop_width;
    uint32_t crop_height;
} ReaperSpriteFitRect;

static uint64_t ceil_div_u64(uint64_t value, uint64_t divisor) {
    return value / divisor + ((value % divisor) != 0u ? 1u : 0u);
}

static int image_view_valid(const ReaperSpriteImageView *image) {
    uint64_t minimum_stride;
    uint64_t pixel_count;

    if (image == NULL || image->rgba == NULL ||
        image->width == 0u || image->height == 0u ||
        image->width > REAPER_SPRITE_FORGE_MAX_DIMENSION ||
        image->height > REAPER_SPRITE_FORGE_MAX_DIMENSION) {
        return 0;
    }

    minimum_stride = (uint64_t)image->width * 4u;
    pixel_count = (uint64_t)image->width * image->height;
    return (uint64_t)image->stride_bytes >= minimum_stride &&
           pixel_count <= REAPER_SPRITE_FORGE_MAX_PIXELS;
}

static int options_valid(const ReaperSpriteForgeOptions *options) {
    if (options == NULL ||
        options->canvas_width == 0u || options->canvas_height == 0u ||
        options->canvas_width > REAPER_SPRITE_FORGE_MAX_DIMENSION ||
        options->canvas_height > REAPER_SPRITE_FORGE_MAX_DIMENSION ||
        (uint64_t)options->canvas_width * options->canvas_height >
            REAPER_SPRITE_FORGE_MAX_PIXELS ||
        options->style_strength > 1000u) {
        return 0;
    }

    if (options->fit_mode != REAPER_SPRITE_FIT_CONTAIN &&
        options->fit_mode != REAPER_SPRITE_FIT_COVER) {
        return 0;
    }

    return options->filter == REAPER_SPRITE_FILTER_NEAREST ||
           options->filter == REAPER_SPRITE_FILTER_BILINEAR;
}

static int output_buffer_valid(
    const ReaperSpriteImageBuffer *output,
    const ReaperSpriteForgeOptions *options) {
    uint64_t minimum_stride;
    uint64_t buffer_bytes;

    if (output == NULL || output->rgba == NULL ||
        output->width != options->canvas_width ||
        output->height != options->canvas_height) {
        return 0;
    }

    minimum_stride = (uint64_t)output->width * 4u;
    buffer_bytes = (uint64_t)output->stride_bytes * output->height;
    return (uint64_t)output->stride_bytes >= minimum_stride &&
           buffer_bytes <= (uint64_t)SIZE_MAX;
}

static uint32_t color_bucket(uint8_t red, uint8_t green, uint8_t blue) {
    return ((uint32_t)(red >> 5u) << 5u) |
           ((uint32_t)(green >> 5u) << 2u) |
           (uint32_t)(blue >> 6u);
}

static void bucket_color(uint32_t bucket, uint8_t color[4]) {
    uint32_t red_level = (bucket >> 5u) & 7u;
    uint32_t green_level = (bucket >> 2u) & 7u;
    uint32_t blue_level = bucket & 3u;

    color[0] = (uint8_t)((red_level * SPRITE_FORGE_CHANNEL_MAX + 3u) / 7u);
    color[1] = (uint8_t)((green_level * SPRITE_FORGE_CHANNEL_MAX + 3u) / 7u);
    color[2] = (uint8_t)((blue_level * SPRITE_FORGE_CHANNEL_MAX + 1u) / 3u);
    color[3] = SPRITE_FORGE_CHANNEL_MAX;
}

static uint64_t sampled_pixel_count(
    const ReaperSpriteImageView *references,
    uint32_t reference_count,
    uint32_t step) {
    uint64_t total = 0u;
    uint32_t index;

    for (index = 0u; index < reference_count; ++index) {
        uint64_t sampled_width = ceil_div_u64(references[index].width, step);
        uint64_t sampled_height = ceil_div_u64(references[index].height, step);
        total += sampled_width * sampled_height;
    }

    return total;
}

ReaperSpriteForgeStatus reaper_sprite_style_analyze(
    const ReaperSpriteImageView *references,
    uint32_t reference_count,
    ReaperSpriteStyleProfile *profile) {
    uint64_t histogram[SPRITE_FORGE_BUCKET_COUNT] = {0u};
    ReaperSpriteStyleProfile result;
    uint64_t total_samples;
    uint32_t step = 1u;
    uint32_t image_index;
    uint32_t palette_index;
    uint32_t bucket;

    if (references == NULL || profile == NULL ||
        reference_count == 0u ||
        reference_count > REAPER_SPRITE_FORGE_MAX_REFERENCES) {
        return REAPER_SPRITE_FORGE_INVALID_ARGUMENT;
    }

    for (image_index = 0u; image_index < reference_count; ++image_index) {
        if (!image_view_valid(&references[image_index])) {
            return REAPER_SPRITE_FORGE_INVALID_DIMENSIONS;
        }
    }

    total_samples = sampled_pixel_count(references, reference_count, step);
    while (total_samples > SPRITE_FORGE_MAX_ANALYSIS_SAMPLES) {
        ++step;
        total_samples = sampled_pixel_count(references, reference_count, step);
    }

    memset(&result, 0, sizeof(result));
    result.reference_count = reference_count;
    result.sampled_pixels = total_samples;

    for (image_index = 0u; image_index < reference_count; ++image_index) {
        const ReaperSpriteImageView *image = &references[image_index];
        uint32_t y;

        for (y = 0u; y < image->height; y += step) {
            uint32_t x;

            for (x = 0u; x < image->width; x += step) {
                const uint8_t *pixel = image->rgba +
                    (size_t)y * image->stride_bytes + (size_t)x * 4u;

                if (pixel[3] != 0u) {
                    ++histogram[color_bucket(pixel[0], pixel[1], pixel[2])];
                }
            }
        }
    }

    for (palette_index = 0u;
         palette_index < REAPER_SPRITE_FORGE_PALETTE_SIZE;
         ++palette_index) {
        uint64_t best_count = 0u;
        uint32_t best_bucket = SPRITE_FORGE_BUCKET_COUNT;

        for (bucket = 0u; bucket < SPRITE_FORGE_BUCKET_COUNT; ++bucket) {
            if (histogram[bucket] > best_count) {
                best_count = histogram[bucket];
                best_bucket = bucket;
            }
        }

        if (best_bucket == SPRITE_FORGE_BUCKET_COUNT) {
            break;
        }

        bucket_color(best_bucket, result.rgba[palette_index]);
        histogram[best_bucket] = 0u;
        ++result.color_count;
    }

    if (result.color_count == 0u) {
        return REAPER_SPRITE_FORGE_EMPTY_REFERENCE;
    }

    *profile = result;
    return REAPER_SPRITE_FORGE_OK;
}

static uint32_t color_distance(
    const uint8_t *left,
    const uint8_t *right) {
    int32_t red_delta = (int32_t)left[0] - (int32_t)right[0];
    int32_t green_delta = (int32_t)left[1] - (int32_t)right[1];
    int32_t blue_delta = (int32_t)left[2] - (int32_t)right[2];

    return (uint32_t)(red_delta * red_delta * 3 +
                      green_delta * green_delta * 4 +
                      blue_delta * blue_delta * 2);
}

static const uint8_t *nearest_palette_color(
    const uint8_t *pixel,
    const ReaperSpriteStyleProfile *profile) {
    const uint8_t *best = profile->rgba[0];
    uint32_t best_distance = color_distance(pixel, best);
    uint32_t index;

    for (index = 1u; index < profile->color_count; ++index) {
        uint32_t distance = color_distance(pixel, profile->rgba[index]);
        if (distance < best_distance) {
            best_distance = distance;
            best = profile->rgba[index];
        }
    }

    return best;
}

static uint32_t interpolate_q16(
    uint32_t top_left,
    uint32_t top_right,
    uint32_t bottom_left,
    uint32_t bottom_right,
    uint32_t fraction_x,
    uint32_t fraction_y) {
    uint64_t inverse_x = SPRITE_FORGE_FIXED_ONE - fraction_x;
    uint64_t inverse_y = SPRITE_FORGE_FIXED_ONE - fraction_y;
    uint64_t top = (uint64_t)top_left * inverse_x +
                   (uint64_t)top_right * fraction_x;
    uint64_t bottom = (uint64_t)bottom_left * inverse_x +
                      (uint64_t)bottom_right * fraction_x;
    uint64_t value = top * inverse_y + bottom * fraction_y;

    return (uint32_t)((value + (UINT64_C(1) << 31u)) >> 32u);
}

static int64_t map_sample_coordinate(
    uint32_t local_position,
    uint32_t source_start,
    uint32_t source_length,
    uint32_t destination_length) {
    uint64_t center_numerator =
        ((uint64_t)local_position * 2u + 1u) *
        source_length * 32768u;
    int64_t coordinate = (int64_t)((uint64_t)source_start *
        SPRITE_FORGE_FIXED_ONE +
        center_numerator / destination_length) - 32768;
    int64_t minimum = (int64_t)source_start * SPRITE_FORGE_FIXED_ONE;
    int64_t maximum = (int64_t)(source_start + source_length - 1u) *
                      SPRITE_FORGE_FIXED_ONE;

    if (coordinate < minimum) {
        coordinate = minimum;
    } else if (coordinate > maximum) {
        coordinate = maximum;
    }

    return coordinate;
}

static void sample_nearest(
    const ReaperSpriteImageView *source,
    const ReaperSpriteFitRect *rect,
    uint32_t local_x,
    uint32_t local_y,
    uint8_t output[4]) {
    uint32_t source_x = rect->crop_x +
        (uint32_t)(((uint64_t)local_x * rect->crop_width) / rect->draw_width);
    uint32_t source_y = rect->crop_y +
        (uint32_t)(((uint64_t)local_y * rect->crop_height) / rect->draw_height);
    const uint8_t *pixel;

    if (source_x >= rect->crop_x + rect->crop_width) {
        source_x = rect->crop_x + rect->crop_width - 1u;
    }
    if (source_y >= rect->crop_y + rect->crop_height) {
        source_y = rect->crop_y + rect->crop_height - 1u;
    }

    pixel = source->rgba + (size_t)source_y * source->stride_bytes +
            (size_t)source_x * 4u;
    memcpy(output, pixel, 4u);
}

static void sample_bilinear(
    const ReaperSpriteImageView *source,
    const ReaperSpriteFitRect *rect,
    uint32_t local_x,
    uint32_t local_y,
    uint8_t output[4]) {
    int64_t x_q16 = map_sample_coordinate(
        local_x, rect->crop_x, rect->crop_width, rect->draw_width);
    int64_t y_q16 = map_sample_coordinate(
        local_y, rect->crop_y, rect->crop_height, rect->draw_height);
    uint32_t x0 = (uint32_t)(x_q16 >> 16u);
    uint32_t y0 = (uint32_t)(y_q16 >> 16u);
    uint32_t x1 = x0 + 1u < source->width ? x0 + 1u : x0;
    uint32_t y1 = y0 + 1u < source->height ? y0 + 1u : y0;
    uint32_t fraction_x = (uint32_t)x_q16 & 65535u;
    uint32_t fraction_y = (uint32_t)y_q16 & 65535u;
    const uint8_t *pixels[4];
    uint32_t alpha;
    uint32_t channel;

    pixels[0] = source->rgba + (size_t)y0 * source->stride_bytes +
                (size_t)x0 * 4u;
    pixels[1] = source->rgba + (size_t)y0 * source->stride_bytes +
                (size_t)x1 * 4u;
    pixels[2] = source->rgba + (size_t)y1 * source->stride_bytes +
                (size_t)x0 * 4u;
    pixels[3] = source->rgba + (size_t)y1 * source->stride_bytes +
                (size_t)x1 * 4u;

    alpha = interpolate_q16(
        pixels[0][3], pixels[1][3], pixels[2][3], pixels[3][3],
        fraction_x, fraction_y);
    output[3] = (uint8_t)alpha;

    if (alpha == 0u) {
        output[0] = 0u;
        output[1] = 0u;
        output[2] = 0u;
        return;
    }

    for (channel = 0u; channel < 3u; ++channel) {
        uint32_t premultiplied = interpolate_q16(
            (uint32_t)pixels[0][channel] * pixels[0][3],
            (uint32_t)pixels[1][channel] * pixels[1][3],
            (uint32_t)pixels[2][channel] * pixels[2][3],
            (uint32_t)pixels[3][channel] * pixels[3][3],
            fraction_x, fraction_y);
        uint32_t straight = (premultiplied + alpha / 2u) / alpha;

        if (straight > SPRITE_FORGE_CHANNEL_MAX) {
            straight = SPRITE_FORGE_CHANNEL_MAX;
        }
        output[channel] = (uint8_t)straight;
    }
}

static int fit_rect_calculate(
    const ReaperSpriteImageView *source,
    const ReaperSpriteForgeOptions *options,
    ReaperSpriteFitRect *rect) {
    uint64_t source_aspect = (uint64_t)source->width * options->canvas_height;
    uint64_t canvas_aspect = (uint64_t)source->height * options->canvas_width;

    memset(rect, 0, sizeof(*rect));

    if (options->fit_mode == REAPER_SPRITE_FIT_CONTAIN) {
        rect->crop_width = source->width;
        rect->crop_height = source->height;
        if (source_aspect >= canvas_aspect) {
            rect->draw_width = options->canvas_width;
            rect->draw_height = (uint32_t)(
                (uint64_t)source->height * options->canvas_width / source->width);
        } else {
            rect->draw_height = options->canvas_height;
            rect->draw_width = (uint32_t)(
                (uint64_t)source->width * options->canvas_height / source->height);
        }

        if (rect->draw_width == 0u) {
            rect->draw_width = 1u;
        }
        if (rect->draw_height == 0u) {
            rect->draw_height = 1u;
        }
        rect->draw_x = (options->canvas_width - rect->draw_width) / 2u;
        rect->draw_y = (options->canvas_height - rect->draw_height) / 2u;
        return 1;
    }

    rect->draw_width = options->canvas_width;
    rect->draw_height = options->canvas_height;
    if (source_aspect >= canvas_aspect) {
        rect->crop_height = source->height;
        rect->crop_width = (uint32_t)(
            (uint64_t)source->height * options->canvas_width /
            options->canvas_height);
        if (rect->crop_width == 0u) {
            rect->crop_width = 1u;
        }
        if (rect->crop_width > source->width) {
            rect->crop_width = source->width;
        }
        rect->crop_x = (source->width - rect->crop_width) / 2u;
    } else {
        rect->crop_width = source->width;
        rect->crop_height = (uint32_t)(
            (uint64_t)source->width * options->canvas_height /
            options->canvas_width);
        if (rect->crop_height == 0u) {
            rect->crop_height = 1u;
        }
        if (rect->crop_height > source->height) {
            rect->crop_height = source->height;
        }
        rect->crop_y = (source->height - rect->crop_height) / 2u;
    }

    return rect->crop_width > 0u && rect->crop_height > 0u;
}

static void apply_style_validated(
    const ReaperSpriteImageView *source,
    const ReaperSpriteStyleProfile *profile,
    const ReaperSpriteForgeOptions *options,
    ReaperSpriteImageBuffer *output) {
    ReaperSpriteFitRect rect;
    uint32_t local_y;
    size_t output_bytes = (size_t)output->stride_bytes * output->height;

    (void)fit_rect_calculate(source, options, &rect);
    memset(output->rgba, 0, output_bytes);

    for (local_y = 0u; local_y < rect.draw_height; ++local_y) {
        uint32_t local_x;

        for (local_x = 0u; local_x < rect.draw_width; ++local_x) {
            uint32_t destination_x = rect.draw_x + local_x;
            uint32_t destination_y = rect.draw_y + local_y;
            uint8_t sampled[4];
            uint8_t *destination = output->rgba +
                (size_t)destination_y * output->stride_bytes +
                (size_t)destination_x * 4u;

            if (options->filter == REAPER_SPRITE_FILTER_BILINEAR) {
                sample_bilinear(source, &rect, local_x, local_y, sampled);
            } else {
                sample_nearest(source, &rect, local_x, local_y, sampled);
            }

            if (sampled[3] != 0u && options->style_strength != 0u) {
                const uint8_t *palette_color =
                    nearest_palette_color(sampled, profile);
                uint32_t channel;

                for (channel = 0u; channel < 3u; ++channel) {
                    uint32_t original_weight = 1000u - options->style_strength;
                    uint32_t mapped_weight = options->style_strength;
                    uint32_t mixed =
                        (uint32_t)sampled[channel] * original_weight +
                        (uint32_t)palette_color[channel] * mapped_weight;
                    sampled[channel] = (uint8_t)((mixed + 500u) / 1000u);
                }
            }

            memcpy(destination, sampled, 4u);
        }
    }
}

ReaperSpriteForgeStatus reaper_sprite_apply_style(
    const ReaperSpriteImageView *source,
    const ReaperSpriteStyleProfile *profile,
    const ReaperSpriteForgeOptions *options,
    ReaperSpriteImageBuffer *output) {
    if (!image_view_valid(source)) {
        return REAPER_SPRITE_FORGE_INVALID_DIMENSIONS;
    }
    if (!options_valid(options)) {
        return REAPER_SPRITE_FORGE_INVALID_ARGUMENT;
    }
    if (profile == NULL || profile->color_count == 0u ||
        profile->color_count > REAPER_SPRITE_FORGE_PALETTE_SIZE ||
        profile->reference_count == 0u) {
        return REAPER_SPRITE_FORGE_INVALID_PROFILE;
    }
    if (!output_buffer_valid(output, options)) {
        return REAPER_SPRITE_FORGE_OUTPUT_MISMATCH;
    }
    if (source->rgba == output->rgba) {
        return REAPER_SPRITE_FORGE_ALIASING;
    }

    apply_style_validated(source, profile, options, output);
    return REAPER_SPRITE_FORGE_OK;
}

ReaperSpriteForgeStatus reaper_sprite_forge_batch(
    const ReaperSpriteImageView *references,
    uint32_t reference_count,
    const ReaperSpriteImageView *sources,
    uint32_t source_count,
    const ReaperSpriteForgeOptions *options,
    ReaperSpriteImageBuffer *outputs,
    ReaperSpriteStyleProfile *profile_out) {
    ReaperSpriteStyleProfile profile;
    uint32_t source_index;
    uint32_t output_index;
    uint32_t reference_index;

    if (references == NULL || sources == NULL || outputs == NULL ||
        profile_out == NULL || reference_count == 0u ||
        reference_count > REAPER_SPRITE_FORGE_MAX_REFERENCES ||
        source_count == 0u ||
        source_count > REAPER_SPRITE_FORGE_MAX_SOURCES ||
        !options_valid(options)) {
        return REAPER_SPRITE_FORGE_INVALID_ARGUMENT;
    }

    for (reference_index = 0u; reference_index < reference_count;
         ++reference_index) {
        if (!image_view_valid(&references[reference_index])) {
            return REAPER_SPRITE_FORGE_INVALID_DIMENSIONS;
        }
    }

    for (source_index = 0u; source_index < source_count; ++source_index) {
        if (!image_view_valid(&sources[source_index])) {
            return REAPER_SPRITE_FORGE_INVALID_DIMENSIONS;
        }
        if (!output_buffer_valid(&outputs[source_index], options)) {
            return REAPER_SPRITE_FORGE_OUTPUT_MISMATCH;
        }
        if (sources[source_index].rgba == outputs[source_index].rgba) {
            return REAPER_SPRITE_FORGE_ALIASING;
        }
        for (reference_index = 0u; reference_index < reference_count;
             ++reference_index) {
            if (outputs[source_index].rgba == references[reference_index].rgba) {
                return REAPER_SPRITE_FORGE_ALIASING;
            }
        }
        for (output_index = 0u; output_index < source_index; ++output_index) {
            if (outputs[source_index].rgba == outputs[output_index].rgba) {
                return REAPER_SPRITE_FORGE_ALIASING;
            }
        }
    }

    if (reaper_sprite_style_analyze(
            references, reference_count, &profile) != REAPER_SPRITE_FORGE_OK) {
        return REAPER_SPRITE_FORGE_EMPTY_REFERENCE;
    }

    for (source_index = 0u; source_index < source_count; ++source_index) {
        apply_style_validated(
            &sources[source_index], &profile, options, &outputs[source_index]);
    }

    *profile_out = profile;
    return REAPER_SPRITE_FORGE_OK;
}

const char *reaper_sprite_forge_status_name(ReaperSpriteForgeStatus status) {
    switch (status) {
        case REAPER_SPRITE_FORGE_OK:
            return "ok";
        case REAPER_SPRITE_FORGE_INVALID_ARGUMENT:
            return "invalid_argument";
        case REAPER_SPRITE_FORGE_INVALID_DIMENSIONS:
            return "invalid_dimensions";
        case REAPER_SPRITE_FORGE_INVALID_STRIDE:
            return "invalid_stride";
        case REAPER_SPRITE_FORGE_RESOURCE_LIMIT:
            return "resource_limit";
        case REAPER_SPRITE_FORGE_EMPTY_REFERENCE:
            return "empty_reference";
        case REAPER_SPRITE_FORGE_INVALID_PROFILE:
            return "invalid_profile";
        case REAPER_SPRITE_FORGE_OUTPUT_MISMATCH:
            return "output_mismatch";
        case REAPER_SPRITE_FORGE_ALIASING:
            return "aliasing";
        default:
            return "unknown_status";
    }
}
