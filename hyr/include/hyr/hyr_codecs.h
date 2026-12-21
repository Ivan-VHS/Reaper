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

#ifdef __cplusplus
}
#endif
#endif
