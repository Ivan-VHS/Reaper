#ifndef REAPER_TENSOR_COMPUTE_H
#define REAPER_TENSOR_COMPUTE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_TENSOR_ABI_VERSION 1U
#define REAPER_TENSOR_MAX_ELEMENTS 16777216U
#define REAPER_TENSOR_MAX_INPUT_ABS 1000000.0F

typedef enum ReaperTensorStatus {
    REAPER_TENSOR_OK = 0,
    REAPER_TENSOR_INVALID_ARGUMENT = -1,
    REAPER_TENSOR_INVALID_SHAPE = -2,
    REAPER_TENSOR_CAPACITY = -3,
    REAPER_TENSOR_NUMERIC_RANGE = -4,
    REAPER_TENSOR_UNSUPPORTED_FORMAT = -5
} ReaperTensorStatus;

typedef enum ReaperTensorFormat {
    REAPER_TENSOR_FORMAT_FP16 = 1,
    REAPER_TENSOR_FORMAT_INT8_SYMMETRIC = 2,
    REAPER_TENSOR_FORMAT_FP8_E4M3FN = 3
} ReaperTensorFormat;

typedef struct ReaperTensorConstF32 {
    const float *data;
    size_t rows;
    size_t columns;
    size_t stride;
} ReaperTensorConstF32;

typedef struct ReaperTensorF32 {
    float *data;
    size_t rows;
    size_t columns;
    size_t stride;
} ReaperTensorF32;

/* Caller owns all storage. Views are row-major and stride is measured in floats. */
ReaperTensorStatus reaper_tensor_matmul_f32(
    ReaperTensorConstF32 left,
    ReaperTensorConstF32 right,
    ReaperTensorF32 output
);

ReaperTensorStatus reaper_tensor_add_f32(
    ReaperTensorConstF32 left,
    ReaperTensorConstF32 right,
    ReaperTensorF32 output
);

ReaperTensorStatus reaper_tensor_relu_f32(
    ReaperTensorConstF32 input,
    ReaperTensorF32 output
);

/*
 * Quantization is deterministic and allocation-free.
 * scale must be finite and in [1e-6, 1e6]. INT8 is symmetric with zero point 0.
 * FP8 uses E4M3FN; FP16 uses IEEE-754 binary16 with finite saturation.
 */
ReaperTensorStatus reaper_tensor_quantize_f32(
    const float *input,
    size_t element_count,
    ReaperTensorFormat format,
    float scale,
    void *output,
    size_t output_capacity
);

ReaperTensorStatus reaper_tensor_dequantize_f32(
    const void *input,
    size_t input_bytes,
    size_t element_count,
    ReaperTensorFormat format,
    float scale,
    float *output,
    size_t output_capacity
);

const char *reaper_tensor_status_name(ReaperTensorStatus status);

#ifdef __cplusplus
}
#endif

#endif
