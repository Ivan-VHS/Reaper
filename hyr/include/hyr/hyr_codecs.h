#ifndef HYR_CODECS_H
#define HYR_CODECS_H

#include "hyr/hyr.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum HyrImageFormat {
    HYR_IMAGE_PNG = 1,
    HYR_IMAGE_JPEG = 2,
    HYR_IMAGE_WEBP = 3
} HyrImageFormat;

typedef struct HyrDecodedImageInfo {
    uint32_t width;
    uint32_t height;
    uint32_t stride_bytes;
    size_t required_bytes;
} HyrDecodedImageInfo;

/* Optional target hyr-codecs. Decodes PNG, JPEG and WebP into caller-owned
 * straight-alpha RGBA8 memory. No file I/O or heap ownership is transferred. */
HyrStatus hyr_image_decode_rgba8(
    HyrImageFormat format,
    const uint8_t *encoded,
    size_t encoded_bytes,
    uint8_t *output_rgba,
    size_t output_capacity,
    HyrDecodedImageInfo *out_info);

/* Convert decoded straight-alpha RGBA8 into the ARGB8888 layout accepted by
 * hyr_texture_register_argb8888. Both buffers remain caller-owned. */
HyrStatus hyr_rgba8_to_argb8888(
    const uint8_t *input_rgba,
    size_t input_bytes,
    uint32_t width,
    uint32_t height,
    uint32_t input_stride_bytes,
    uint32_t *output_argb,
    size_t output_capacity_bytes,
    uint32_t output_pitch_pixels);

#ifdef __cplusplus
}
#endif
#endif
