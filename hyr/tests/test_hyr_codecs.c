#include "hyr/hyr_codecs.h"

#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <jpeglib.h>
#include <png.h>
#include <stdlib.h>
#include <string.h>
#include <webp/encode.h>

static size_t make_png(uint8_t *encoded, size_t capacity, const uint8_t rgba[4]) {
    png_image image;
    png_alloc_size_t size = (png_alloc_size_t)capacity;
    memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;
    image.width = 1u;
    image.height = 1u;
    image.format = PNG_FORMAT_RGBA;
    assert(png_image_write_to_memory(&image, encoded, &size, 0, rgba, 0, NULL) != 0);
    return (size_t)size;
}

static size_t make_jpeg(uint8_t **encoded, const uint8_t rgb[3]) {
    struct jpeg_compress_struct encoder;
    struct jpeg_error_mgr error;
    unsigned long length = 0u;
    JSAMPROW row = (JSAMPROW)rgb;
    memset(&encoder, 0, sizeof(encoder));
    encoder.err = jpeg_std_error(&error);
    jpeg_create_compress(&encoder);
    jpeg_mem_dest(&encoder, encoded, &length);
    encoder.image_width = 1u;
    encoder.image_height = 1u;
    encoder.input_components = 3;
    encoder.in_color_space = JCS_RGB;
    jpeg_set_defaults(&encoder);
    jpeg_set_quality(&encoder, 95, TRUE);
    jpeg_start_compress(&encoder, TRUE);
    assert(jpeg_write_scanlines(&encoder, &row, 1u) == 1u);
    jpeg_finish_compress(&encoder);
    jpeg_destroy_compress(&encoder);
    return (size_t)length;
}

static size_t make_webp(uint8_t **encoded, const uint8_t rgba[4]) {
    return WebPEncodeLosslessRGBA(rgba, 1, 1, 4, encoded);
}

int main(void) {
    const uint8_t rgba[4] = {240u, 32u, 64u, 255u};
    const uint8_t rgb[3] = {240u, 32u, 64u};
    uint8_t png_bytes[256];
    uint8_t output[4] = {0u};
    HyrDecodedImageInfo info;
    uint32_t argb_pixel = UINT32_C(0x12345678);
    size_t png_size;
    uint8_t *jpeg_bytes = NULL;
    size_t jpeg_size;
    uint8_t *webp_bytes = NULL;
    size_t webp_size;

    png_size = make_png(png_bytes, sizeof(png_bytes), rgba);
    assert(hyr_image_decode_rgba8(
        HYR_IMAGE_PNG, png_bytes, png_size, output, sizeof(output), &info) == HYR_OK);
    assert(info.width == 1u && info.height == 1u && info.required_bytes == 4u);
    assert(memcmp(output, rgba, sizeof(rgba)) == 0);

    jpeg_size = make_jpeg(&jpeg_bytes, rgb);
    memset(output, 0, sizeof(output));
    assert(hyr_image_decode_rgba8(
        HYR_IMAGE_JPEG, jpeg_bytes, jpeg_size, output, sizeof(output), &info) == HYR_OK);
    assert(output[0] > 190u && output[1] < 80u && output[2] < 110u && output[3] == 255u);
    free(jpeg_bytes);

    webp_size = make_webp(&webp_bytes, rgba);
    assert(webp_size > 0u);
    memset(output, 0, sizeof(output));
    assert(hyr_image_decode_rgba8(
        HYR_IMAGE_WEBP, webp_bytes, webp_size, output, sizeof(output), &info) == HYR_OK);
    assert(memcmp(output, rgba, sizeof(rgba)) == 0);
    assert(hyr_rgba8_to_argb8888(
        output, sizeof(output), 1u, 1u, 4u,
        &argb_pixel, sizeof(argb_pixel), 1u) == HYR_OK);
    assert(argb_pixel == UINT32_C(0xfff02040));
    argb_pixel = UINT32_C(0x12345678);
    assert(hyr_rgba8_to_argb8888(
        output, sizeof(output), 1u, 1u, 4u,
        &argb_pixel, 0u, 1u) == HYR_BUFFER_SMALL);
    assert(argb_pixel == UINT32_C(0x12345678));
    WebPFree(webp_bytes);

    memset(output, 0x5a, sizeof(output));
    assert(hyr_image_decode_rgba8(
        HYR_IMAGE_PNG, png_bytes, png_size, output, 3u, &info) == HYR_BUFFER_SMALL);
    assert(output[0] == 0x5au && output[3] == 0x5au);
    assert(hyr_image_decode_rgba8(
        (HyrImageFormat)99, png_bytes, png_size, output, sizeof(output), &info) == HYR_INVALID);
    puts("HYR PNG/JPEG/WebP codecs tests: PASS");
    return 0;
}
