#include "hyr/hyr_codecs.h"

#include <stdio.h>
#include <jpeglib.h>
#include <png.h>
#include <setjmp.h>
#include <string.h>
#include <stdint.h>
#include <webp/decode.h>

struct HyrJpegError {
    struct jpeg_error_mgr base;
    jmp_buf jump;
};

static void hyr_jpeg_error_exit(j_common_ptr common) {
    struct HyrJpegError *error = (struct HyrJpegError *)common->err;
    longjmp(error->jump, 1);
}

static HyrStatus validate_image_dimensions(
    uint32_t width,
    uint32_t height,
    size_t capacity,
    HyrDecodedImageInfo *out_info) {
    uint64_t stride;
    uint64_t required;
    if (width == 0u || height == 0u ||
        width > HYR_MAX_TEXTURE_DIMENSION ||
        height > HYR_MAX_TEXTURE_DIMENSION ||
        (uint64_t)width * height > HYR_MAX_TEXTURE_PIXELS) return HYR_INVALID;
    stride = (uint64_t)width * 4u;
    required = stride * height;
    if (stride > UINT32_MAX || required > SIZE_MAX) return HYR_OVERFLOW;
    if (capacity < (size_t)required) return HYR_BUFFER_SMALL;
    *out_info = (HyrDecodedImageInfo){width, height, (uint32_t)stride, (size_t)required};
    return HYR_OK;
}

static HyrStatus decode_png(
    const uint8_t *encoded,
    size_t encoded_bytes,
    uint8_t *output,
    size_t capacity,
    HyrDecodedImageInfo *info) {
    png_image image;
    HyrStatus status;
    memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;
    if (png_image_begin_read_from_memory(&image, encoded, encoded_bytes) == 0) {
        return HYR_INVALID;
    }
    status = validate_image_dimensions(image.width, image.height, capacity, info);
    if (status != HYR_OK) {
        png_image_free(&image);
        return status;
    }
    image.format = PNG_FORMAT_RGBA;
    if (png_image_finish_read(&image, NULL, output, (png_int_32)info->stride_bytes, NULL) == 0) {
        png_image_free(&image);
        return HYR_INVALID;
    }
    png_image_free(&image);
    return HYR_OK;
}

static HyrStatus decode_jpeg(
    const uint8_t *encoded,
    size_t encoded_bytes,
    uint8_t *output,
    size_t capacity,
    HyrDecodedImageInfo *info) {
    struct jpeg_decompress_struct decoder;
    struct HyrJpegError error;
    JSAMPARRAY row;
    HyrStatus status;

    memset(&decoder, 0, sizeof(decoder));
    decoder.err = jpeg_std_error(&error.base);
    error.base.error_exit = hyr_jpeg_error_exit;
    if (setjmp(error.jump) != 0) {
        jpeg_destroy_decompress(&decoder);
        return HYR_INVALID;
    }
    jpeg_create_decompress(&decoder);
    jpeg_mem_src(&decoder, (unsigned char *)encoded, (unsigned long)encoded_bytes);
    if (jpeg_read_header(&decoder, TRUE) != JPEG_HEADER_OK) {
        jpeg_destroy_decompress(&decoder);
        return HYR_INVALID;
    }
    /* Reject pathological dimensions before libjpeg allocates decoder buffers. */
    status = validate_image_dimensions(
        decoder.image_width, decoder.image_height, capacity, info);
    if (status != HYR_OK) {
        jpeg_destroy_decompress(&decoder);
        return status;
    }
    decoder.out_color_space = JCS_RGB;
    jpeg_start_decompress(&decoder);
    if (decoder.output_width != info->width ||
        decoder.output_height != info->height || decoder.output_components != 3u) {
        jpeg_abort_decompress(&decoder);
        jpeg_destroy_decompress(&decoder);
        return status == HYR_OK ? HYR_INVALID : status;
    }

    row = (*decoder.mem->alloc_sarray)(
        (j_common_ptr)&decoder, JPOOL_IMAGE,
        decoder.output_width * (JDIMENSION)decoder.output_components, 1u);
    while (decoder.output_scanline < decoder.output_height) {
        JDIMENSION y = decoder.output_scanline;
        JDIMENSION x;
        if (jpeg_read_scanlines(&decoder, row, 1u) != 1u) {
            jpeg_abort_decompress(&decoder);
            jpeg_destroy_decompress(&decoder);
            return HYR_INVALID;
        }
        for (x = 0u; x < decoder.output_width; ++x) {
            size_t output_index = (size_t)y * info->stride_bytes + (size_t)x * 4u;
            output[output_index] = row[0][x * 3u];
            output[output_index + 1u] = row[0][x * 3u + 1u];
            output[output_index + 2u] = row[0][x * 3u + 2u];
            output[output_index + 3u] = 255u;
        }
    }
    jpeg_finish_decompress(&decoder);
    jpeg_destroy_decompress(&decoder);
    return HYR_OK;
}

static HyrStatus decode_webp(
    const uint8_t *encoded,
    size_t encoded_bytes,
    uint8_t *output,
    size_t capacity,
    HyrDecodedImageInfo *info) {
    int width = 0;
    int height = 0;
    HyrStatus status;
    if (encoded_bytes > (size_t)INT_MAX ||
        WebPGetInfo(encoded, encoded_bytes, &width, &height) == 0 ||
        width <= 0 || height <= 0) return HYR_INVALID;
    status = validate_image_dimensions((uint32_t)width, (uint32_t)height, capacity, info);
    if (status != HYR_OK) return status;
    if (WebPDecodeRGBAInto(encoded, encoded_bytes, output,
                           info->required_bytes, (int)info->stride_bytes) == NULL) {
        return HYR_INVALID;
    }
    return HYR_OK;
}

HyrStatus hyr_image_decode_rgba8(
    HyrImageFormat format,
    const uint8_t *encoded,
    size_t encoded_bytes,
    uint8_t *output_rgba,
    size_t output_capacity,
    HyrDecodedImageInfo *out_info) {
    uintptr_t input_begin;
    uintptr_t output_begin;
    if (encoded == NULL || encoded_bytes == 0u || output_rgba == NULL ||
        out_info == NULL || encoded_bytes > ULONG_MAX) return HYR_INVALID;
    input_begin = (uintptr_t)encoded;
    output_begin = (uintptr_t)output_rgba;
    if (encoded_bytes > UINTPTR_MAX - input_begin ||
        output_capacity > UINTPTR_MAX - output_begin) return HYR_INVALID;
    if (input_begin < output_begin + output_capacity &&
        output_begin < input_begin + encoded_bytes) return HYR_INVALID;
    switch (format) {
        case HYR_IMAGE_PNG:
            return decode_png(encoded, encoded_bytes, output_rgba, output_capacity, out_info);
        case HYR_IMAGE_JPEG:
            return decode_jpeg(encoded, encoded_bytes, output_rgba, output_capacity, out_info);
        case HYR_IMAGE_WEBP:
            return decode_webp(encoded, encoded_bytes, output_rgba, output_capacity, out_info);
        default:
            return HYR_INVALID;
    }
}

HyrStatus hyr_rgba8_to_argb8888(
    const uint8_t *input_rgba,
    size_t input_bytes,
    uint32_t width,
    uint32_t height,
    uint32_t input_stride_bytes,
    uint32_t *output_argb,
    size_t output_capacity_bytes,
    uint32_t output_pitch_pixels) {
    uint64_t minimum_stride;
    uint64_t required_input;
    uint64_t required_output;
    uint32_t y;

    if (input_rgba == NULL || output_argb == NULL || width == 0u ||
        height == 0u || width > HYR_MAX_TEXTURE_DIMENSION ||
        height > HYR_MAX_TEXTURE_DIMENSION ||
        (uint64_t)width * height > HYR_MAX_TEXTURE_PIXELS ||
        output_pitch_pixels < width ||
        output_pitch_pixels > HYR_MAX_TEXTURE_DIMENSION ||
        input_stride_bytes > HYR_MAX_TEXTURE_DIMENSION * 4u) {
        return HYR_INVALID;
    }
    minimum_stride = (uint64_t)width * 4u;
    if (input_stride_bytes < minimum_stride ||
        (uint64_t)input_stride_bytes * height > SIZE_MAX ||
        (size_t)input_stride_bytes > SIZE_MAX / (size_t)height ||
        (size_t)output_pitch_pixels > SIZE_MAX / (size_t)height) {
        return HYR_INVALID;
    }
    required_input = (uint64_t)input_stride_bytes * height;
    required_output = (uint64_t)output_pitch_pixels * height * sizeof(uint32_t);
    if (required_input > input_bytes || required_output > SIZE_MAX ||
        output_capacity_bytes < (size_t)required_output) {
        return HYR_BUFFER_SMALL;
    }
    {
        uintptr_t input_begin = (uintptr_t)input_rgba;
        uintptr_t output_begin = (uintptr_t)output_argb;
        if (required_input > UINTPTR_MAX - input_begin ||
            required_output > UINTPTR_MAX - output_begin ||
            (input_begin < output_begin + (size_t)required_output &&
             output_begin < input_begin + (size_t)required_input)) {
            return HYR_INVALID;
        }
    }

    for (y = 0u; y < height; ++y) {
        const uint8_t *source_row =
            &input_rgba[(size_t)y * input_stride_bytes];
        uint32_t *destination_row =
            &output_argb[(size_t)y * output_pitch_pixels];
        uint32_t x;
        for (x = 0u; x < width; ++x) {
            const uint8_t *pixel = &source_row[(size_t)x * 4u];
            destination_row[x] = ((uint32_t)pixel[3] << 24) |
                ((uint32_t)pixel[0] << 16) |
                ((uint32_t)pixel[1] << 8) |
                (uint32_t)pixel[2];
        }
    }
    return HYR_OK;
}
