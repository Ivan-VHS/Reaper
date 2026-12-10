#include "reaper/tensor_compute.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static bool checked_multiply_size(size_t left, size_t right, size_t *result)
{
    if (result == NULL || (right != 0U && left > SIZE_MAX / right)) {
        return false;
    }
    *result = left * right;
    return true;
}

static bool tensor_span(size_t rows, size_t columns, size_t stride, size_t *span)
{
    size_t prefix;
    if (span == NULL || rows == 0U || columns == 0U || stride < columns ||
        !checked_multiply_size(rows - 1U, stride, &prefix) ||
        prefix > SIZE_MAX - columns) {
        return false;
    }
    *span = prefix + columns;
    return *span <= REAPER_TENSOR_MAX_ELEMENTS;
}

static bool valid_const_view(ReaperTensorConstF32 view, size_t *span)
{
    return view.data != NULL &&
           tensor_span(view.rows, view.columns, view.stride, span);
}

static bool valid_mutable_view(ReaperTensorF32 view, size_t *span)
{
    return view.data != NULL &&
           tensor_span(view.rows, view.columns, view.stride, span);
}

static bool ranges_overlap(
    const void *left,
    size_t left_bytes,
    const void *right,
    size_t right_bytes
)
{
    uintptr_t left_start = (uintptr_t)left;
    uintptr_t right_start = (uintptr_t)right;
    uintptr_t left_end;
    uintptr_t right_end;

    if (left_bytes > UINTPTR_MAX - left_start ||
        right_bytes > UINTPTR_MAX - right_start) {
        return true;
    }
    left_end = left_start + left_bytes;
    right_end = right_start + right_bytes;
    return left_start < right_end && right_start < left_end;
}

static bool values_in_range(ReaperTensorConstF32 view)
{
    size_t row;
    size_t column;
    for (row = 0U; row < view.rows; ++row) {
        for (column = 0U; column < view.columns; ++column) {
            float value = view.data[row * view.stride + column];
            if (!isfinite(value) || fabsf(value) > REAPER_TENSOR_MAX_INPUT_ABS) {
                return false;
            }
        }
    }
    return true;
}

static bool valid_scale(float scale)
{
    return isfinite(scale) && scale >= 0.000001F && scale <= 1000000.0F;
}

static uint16_t float_to_fp16(float value)
{
    uint32_t bits;
    uint32_t sign;
    uint32_t exponent;
    uint32_t mantissa;
    int32_t adjusted_exponent;
    uint32_t rounded;

    (void)memcpy(&bits, &value, sizeof bits);
    sign = (bits >> 16U) & UINT32_C(0x8000);
    exponent = (bits >> 23U) & UINT32_C(0xff);
    mantissa = bits & UINT32_C(0x7fffff);
    adjusted_exponent = (int32_t)exponent - 127 + 15;

    if (adjusted_exponent <= 0) {
        uint32_t shift;
        uint32_t remainder;
        if (adjusted_exponent < -10) {
            return (uint16_t)sign;
        }
        mantissa |= UINT32_C(0x800000);
        shift = (uint32_t)(14 - adjusted_exponent);
        rounded = mantissa >> shift;
        remainder = mantissa & ((UINT32_C(1) << shift) - UINT32_C(1));
        if (remainder > (UINT32_C(1) << (shift - 1U)) ||
            (remainder == (UINT32_C(1) << (shift - 1U)) && (rounded & 1U) != 0U)) {
            ++rounded;
        }
        return (uint16_t)(sign | rounded);
    }

    if (adjusted_exponent >= 31) {
        return (uint16_t)(sign | UINT32_C(0x7bff));
    }

    rounded = mantissa >> 13U;
    if ((mantissa & UINT32_C(0x1fff)) > UINT32_C(0x1000) ||
        ((mantissa & UINT32_C(0x1fff)) == UINT32_C(0x1000) && (rounded & 1U) != 0U)) {
        ++rounded;
        if (rounded == UINT32_C(0x400)) {
            rounded = 0U;
            ++adjusted_exponent;
            if (adjusted_exponent >= 31) {
                return (uint16_t)(sign | UINT32_C(0x7bff));
            }
        }
    }
    return (uint16_t)(sign | ((uint32_t)adjusted_exponent << 10U) | rounded);
}

static float fp16_to_float(uint16_t value)
{
    uint32_t sign = (uint32_t)(value & UINT16_C(0x8000));
    uint32_t exponent = (uint32_t)((value >> 10U) & UINT16_C(0x001f));
    uint32_t mantissa = (uint32_t)(value & UINT16_C(0x03ff));
    float decoded;

    if (exponent == 0U) {
        decoded = ldexpf((float)mantissa, -24);
    } else if (exponent == 31U) {
        return NAN;
    } else {
        decoded = ldexpf(1.0F + (float)mantissa / 1024.0F,
                         (int)exponent - 15);
    }
    return sign != 0U ? -decoded : decoded;
}

static float fp8_e4m3fn_to_float(uint8_t value)
{
    uint32_t exponent = (uint32_t)((value >> 3U) & UINT8_C(0x0f));
    uint32_t mantissa = (uint32_t)(value & UINT8_C(0x07));
    float decoded;

    if (exponent == 0U) {
        decoded = ldexpf((float)mantissa, -9);
    } else if (exponent == 15U && mantissa == 7U) {
        return NAN;
    } else {
        decoded = ldexpf(1.0F + (float)mantissa / 8.0F,
                         (int)exponent - 7);
    }
    return (value & UINT8_C(0x80)) != 0U ? -decoded : decoded;
}

static uint8_t float_to_fp8_e4m3fn(float value)
{
    float magnitude = fabsf(value);
    float best_distance = INFINITY;
    uint8_t best_code = 0U;
    uint32_t candidate;

    if (magnitude >= 448.0F) {
        return (uint8_t)((signbit(value) ? UINT8_C(0x80) : 0U) | UINT8_C(0x7e));
    }

    /* The bounded reference path favors exact, deterministic nearest-value selection. */
    for (candidate = 0U; candidate <= UINT32_C(0x7e); ++candidate) {
        float decoded = fp8_e4m3fn_to_float((uint8_t)candidate);
        float distance = fabsf(magnitude - decoded);
        if (distance < best_distance ||
            (distance == best_distance && (candidate & 1U) == 0U &&
             (best_code & 1U) != 0U)) {
            best_distance = distance;
            best_code = (uint8_t)candidate;
        }
    }
    if (signbit(value)) {
        best_code = (uint8_t)(best_code | UINT8_C(0x80));
    }
    return best_code;
}

static size_t format_size(ReaperTensorFormat format)
{
    switch (format) {
        case REAPER_TENSOR_FORMAT_FP16:
            return 2U;
        case REAPER_TENSOR_FORMAT_INT8_SYMMETRIC:
        case REAPER_TENSOR_FORMAT_FP8_E4M3FN:
            return 1U;
        default:
            return 0U;
    }
}

ReaperTensorStatus reaper_tensor_matmul_f32(
    ReaperTensorConstF32 left,
    ReaperTensorConstF32 right,
    ReaperTensorF32 output
)
{
    size_t left_span;
    size_t right_span;
    size_t output_span;
    size_t left_bytes;
    size_t right_bytes;
    size_t output_bytes;
    size_t row;
    size_t column;

    if (!valid_const_view(left, &left_span) ||
        !valid_const_view(right, &right_span) ||
        !valid_mutable_view(output, &output_span)) {
        return REAPER_TENSOR_INVALID_ARGUMENT;
    }
    if (left.columns != right.rows || output.rows != left.rows ||
        output.columns != right.columns) {
        return REAPER_TENSOR_INVALID_SHAPE;
    }
    if (!checked_multiply_size(left_span, sizeof(float), &left_bytes) ||
        !checked_multiply_size(right_span, sizeof(float), &right_bytes) ||
        !checked_multiply_size(output_span, sizeof(float), &output_bytes)) {
        return REAPER_TENSOR_CAPACITY;
    }
    if (ranges_overlap(left.data, left_bytes, output.data, output_bytes) ||
        ranges_overlap(right.data, right_bytes, output.data, output_bytes)) {
        return REAPER_TENSOR_INVALID_ARGUMENT;
    }
    if (!values_in_range(left) || !values_in_range(right)) {
        return REAPER_TENSOR_NUMERIC_RANGE;
    }

    for (row = 0U; row < output.rows; ++row) {
        for (column = 0U; column < output.columns; ++column) {
            size_t inner;
            double sum = 0.0;
            for (inner = 0U; inner < left.columns; ++inner) {
                sum += (double)left.data[row * left.stride + inner] *
                       (double)right.data[inner * right.stride + column];
            }
            output.data[row * output.stride + column] = (float)sum;
        }
    }
    return REAPER_TENSOR_OK;
}

ReaperTensorStatus reaper_tensor_add_f32(
    ReaperTensorConstF32 left,
    ReaperTensorConstF32 right,
    ReaperTensorF32 output
)
{
    size_t left_span;
    size_t right_span;
    size_t output_span;
    size_t row;
    size_t column;

    if (!valid_const_view(left, &left_span) ||
        !valid_const_view(right, &right_span) ||
        !valid_mutable_view(output, &output_span)) {
        return REAPER_TENSOR_INVALID_ARGUMENT;
    }
    (void)left_span;
    (void)right_span;
    (void)output_span;
    if (left.rows != right.rows || left.columns != right.columns ||
        output.rows != left.rows || output.columns != left.columns) {
        return REAPER_TENSOR_INVALID_SHAPE;
    }
    if (!values_in_range(left) || !values_in_range(right)) {
        return REAPER_TENSOR_NUMERIC_RANGE;
    }
    for (row = 0U; row < output.rows; ++row) {
        for (column = 0U; column < output.columns; ++column) {
            output.data[row * output.stride + column] =
                left.data[row * left.stride + column] +
                right.data[row * right.stride + column];
        }
    }
    return REAPER_TENSOR_OK;
}

ReaperTensorStatus reaper_tensor_relu_f32(
    ReaperTensorConstF32 input,
    ReaperTensorF32 output
)
{
    size_t input_span;
    size_t output_span;
    size_t row;
    size_t column;

    if (!valid_const_view(input, &input_span) ||
        !valid_mutable_view(output, &output_span)) {
        return REAPER_TENSOR_INVALID_ARGUMENT;
    }
    (void)input_span;
    (void)output_span;
    if (input.rows != output.rows || input.columns != output.columns) {
        return REAPER_TENSOR_INVALID_SHAPE;
    }
    if (!values_in_range(input)) {
        return REAPER_TENSOR_NUMERIC_RANGE;
    }
    for (row = 0U; row < output.rows; ++row) {
        for (column = 0U; column < output.columns; ++column) {
            float value = input.data[row * input.stride + column];
            output.data[row * output.stride + column] = value > 0.0F ? value : 0.0F;
        }
    }
    return REAPER_TENSOR_OK;
}

ReaperTensorStatus reaper_tensor_quantize_f32(
    const float *input,
    size_t element_count,
    ReaperTensorFormat format,
    float scale,
    void *output,
    size_t output_capacity
)
{
    size_t item_size = format_size(format);
    size_t required_bytes;
    size_t index;

    if (input == NULL || output == NULL || element_count == 0U ||
        element_count > REAPER_TENSOR_MAX_ELEMENTS || !valid_scale(scale)) {
        return REAPER_TENSOR_INVALID_ARGUMENT;
    }
    if (item_size == 0U) {
        return REAPER_TENSOR_UNSUPPORTED_FORMAT;
    }
    if (!checked_multiply_size(element_count, item_size, &required_bytes) ||
        output_capacity < required_bytes) {
        return REAPER_TENSOR_CAPACITY;
    }
    if (ranges_overlap(input, element_count * sizeof(float), output, required_bytes)) {
        return REAPER_TENSOR_INVALID_ARGUMENT;
    }
    for (index = 0U; index < element_count; ++index) {
        if (!isfinite(input[index]) || fabsf(input[index]) > REAPER_TENSOR_MAX_INPUT_ABS) {
            return REAPER_TENSOR_NUMERIC_RANGE;
        }
    }

    if (format == REAPER_TENSOR_FORMAT_FP16) {
        unsigned char *destination = (unsigned char *)output;
        for (index = 0U; index < element_count; ++index) {
            uint16_t encoded = float_to_fp16(input[index] * scale);
            (void)memcpy(destination + index * sizeof(encoded), &encoded, sizeof(encoded));
        }
    } else if (format == REAPER_TENSOR_FORMAT_INT8_SYMMETRIC) {
        int8_t *destination = (int8_t *)output;
        for (index = 0U; index < element_count; ++index) {
            float scaled = input[index] * scale;
            if (scaled > 127.0F) scaled = 127.0F;
            if (scaled < -127.0F) scaled = -127.0F;
            destination[index] = (int8_t)lrintf(scaled);
        }
    } else {
        uint8_t *destination = (uint8_t *)output;
        for (index = 0U; index < element_count; ++index) {
            destination[index] = float_to_fp8_e4m3fn(input[index] * scale);
        }
    }
    return REAPER_TENSOR_OK;
}

ReaperTensorStatus reaper_tensor_dequantize_f32(
    const void *input,
    size_t input_bytes,
    size_t element_count,
    ReaperTensorFormat format,
    float scale,
    float *output,
    size_t output_capacity
)
{
    size_t item_size = format_size(format);
    size_t required_input;
    size_t required_output;
    size_t index;

    if (input == NULL || output == NULL || element_count == 0U ||
        element_count > REAPER_TENSOR_MAX_ELEMENTS || !valid_scale(scale)) {
        return REAPER_TENSOR_INVALID_ARGUMENT;
    }
    if (item_size == 0U) {
        return REAPER_TENSOR_UNSUPPORTED_FORMAT;
    }
    if (!checked_multiply_size(element_count, item_size, &required_input) ||
        !checked_multiply_size(element_count, sizeof(float), &required_output) ||
        input_bytes < required_input || output_capacity < element_count) {
        return REAPER_TENSOR_CAPACITY;
    }
    if (ranges_overlap(input, required_input, output, required_output)) {
        return REAPER_TENSOR_INVALID_ARGUMENT;
    }

    for (index = 0U; index < element_count; ++index) {
        float decoded;
        if (format == REAPER_TENSOR_FORMAT_FP16) {
            uint16_t encoded;
            (void)memcpy(&encoded, (const unsigned char *)input + index * sizeof(encoded),
                         sizeof(encoded));
            decoded = fp16_to_float(encoded);
        } else if (format == REAPER_TENSOR_FORMAT_INT8_SYMMETRIC) {
            decoded = (float)((const int8_t *)input)[index];
        } else {
            decoded = fp8_e4m3fn_to_float(((const uint8_t *)input)[index]);
        }
        if (!isfinite(decoded)) {
            return REAPER_TENSOR_NUMERIC_RANGE;
        }
        output[index] = decoded / scale;
    }
    return REAPER_TENSOR_OK;
}

const char *reaper_tensor_status_name(ReaperTensorStatus status)
{
    switch (status) {
        case REAPER_TENSOR_OK: return "ok";
        case REAPER_TENSOR_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_TENSOR_INVALID_SHAPE: return "invalid-shape";
        case REAPER_TENSOR_CAPACITY: return "capacity";
        case REAPER_TENSOR_NUMERIC_RANGE: return "numeric-range";
        case REAPER_TENSOR_UNSUPPORTED_FORMAT: return "unsupported-format";
        default: return "unknown";
    }
}
