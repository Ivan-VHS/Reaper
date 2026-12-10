#include "reaper/tensor_compute.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

static void test_matrix_multiply(void)
{
    const float left_values[] = { 1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F };
    const float right_values[] = { 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F };
    float output_values[4] = { 0.0F, 0.0F, 0.0F, 0.0F };
    ReaperTensorConstF32 left = { left_values, 2U, 3U, 3U };
    ReaperTensorConstF32 right = { right_values, 3U, 2U, 2U };
    ReaperTensorF32 output = { output_values, 2U, 2U, 2U };

    assert(reaper_tensor_matmul_f32(left, right, output) == REAPER_TENSOR_OK);
    assert(output_values[0] == 58.0F);
    assert(output_values[1] == 64.0F);
    assert(output_values[2] == 139.0F);
    assert(output_values[3] == 154.0F);
}

static void test_strided_inputs_and_outputs(void)
{
    const float left_values[] = { 1.0F, 2.0F, 99.0F, 3.0F, 4.0F, 99.0F };
    const float right_values[] = { 5.0F, 6.0F, 99.0F, 7.0F, 8.0F, 99.0F };
    float output_values[] = { 0.0F, 0.0F, -1.0F, 0.0F, 0.0F, -1.0F };
    ReaperTensorConstF32 left = { left_values, 2U, 2U, 3U };
    ReaperTensorConstF32 right = { right_values, 2U, 2U, 3U };
    ReaperTensorF32 output = { output_values, 2U, 2U, 3U };

    assert(reaper_tensor_matmul_f32(left, right, output) == REAPER_TENSOR_OK);
    assert(output_values[0] == 19.0F);
    assert(output_values[1] == 22.0F);
    assert(output_values[3] == 43.0F);
    assert(output_values[4] == 50.0F);
    assert(output_values[2] == -1.0F);
}

static void test_elementwise_operations(void)
{
    const float left_values[] = { -2.0F, 3.0F, 4.0F, -5.0F };
    const float right_values[] = { 1.0F, 2.0F, -4.0F, 6.0F };
    float sum_values[4] = { 0.0F };
    float relu_values[4] = { 0.0F };
    ReaperTensorConstF32 left = { left_values, 2U, 2U, 2U };
    ReaperTensorConstF32 right = { right_values, 2U, 2U, 2U };
    ReaperTensorF32 sum = { sum_values, 2U, 2U, 2U };
    ReaperTensorConstF32 sum_view = { sum_values, 2U, 2U, 2U };
    ReaperTensorF32 relu = { relu_values, 2U, 2U, 2U };

    assert(reaper_tensor_add_f32(left, right, sum) == REAPER_TENSOR_OK);
    assert(sum_values[0] == -1.0F && sum_values[1] == 5.0F);
    assert(reaper_tensor_relu_f32(sum_view, relu) == REAPER_TENSOR_OK);
    assert(relu_values[0] == 0.0F && relu_values[1] == 5.0F);
}

static void test_quantization_formats(void)
{
    const float values[] = { -1.0F, -0.5F, 0.0F, 0.5F, 1.0F };
    float decoded[5] = { 0.0F };
    uint16_t fp16[5] = { 0U };
    int8_t int8[5] = { 0 };
    uint8_t fp8[5] = { 0U };

    assert(reaper_tensor_quantize_f32(values, 5U, REAPER_TENSOR_FORMAT_FP16, 1.0F,
                                      fp16, sizeof fp16) == REAPER_TENSOR_OK);
    assert(reaper_tensor_dequantize_f32(fp16, sizeof fp16, 5U, REAPER_TENSOR_FORMAT_FP16,
                                        1.0F, decoded, 5U) == REAPER_TENSOR_OK);
    assert(fabsf(decoded[0] + 1.0F) < 0.001F);
    assert(fabsf(decoded[4] - 1.0F) < 0.001F);

    assert(reaper_tensor_quantize_f32(values, 5U, REAPER_TENSOR_FORMAT_INT8_SYMMETRIC,
                                      100.0F, int8, sizeof int8) == REAPER_TENSOR_OK);
    assert(int8[0] == -100 && int8[4] == 100);
    assert(reaper_tensor_dequantize_f32(int8, sizeof int8, 5U,
                                        REAPER_TENSOR_FORMAT_INT8_SYMMETRIC,
                                        100.0F, decoded, 5U) == REAPER_TENSOR_OK);
    assert(fabsf(decoded[1] + 0.5F) < 0.0001F);

    assert(reaper_tensor_quantize_f32(values, 5U, REAPER_TENSOR_FORMAT_FP8_E4M3FN,
                                      1.0F, fp8, sizeof fp8) == REAPER_TENSOR_OK);
    assert(reaper_tensor_dequantize_f32(fp8, sizeof fp8, 5U,
                                        REAPER_TENSOR_FORMAT_FP8_E4M3FN,
                                        1.0F, decoded, 5U) == REAPER_TENSOR_OK);
    assert(fabsf(decoded[0] + 1.0F) < 0.01F);
    assert(fabsf(decoded[4] - 1.0F) < 0.01F);
}

static void test_rejects_invalid_shapes_and_buffers(void)
{
    const float left_values[] = { 1.0F, 2.0F, 3.0F, 4.0F };
    const float right_values[] = { 1.0F, 2.0F, 3.0F };
    float output_values[4] = { 0.0F };
    ReaperTensorConstF32 left = { left_values, 2U, 2U, 2U };
    ReaperTensorConstF32 wrong = { right_values, 3U, 1U, 1U };
    ReaperTensorF32 output = { output_values, 2U, 2U, 2U };
    uint8_t short_buffer[4] = { 0U };

    assert(reaper_tensor_matmul_f32(left, wrong, output) == REAPER_TENSOR_INVALID_SHAPE);
    wrong.rows = 2U;
    wrong.columns = 2U;
    wrong.stride = 2U;
    assert(reaper_tensor_matmul_f32(left, wrong, output) == REAPER_TENSOR_INVALID_ARGUMENT);
    assert(reaper_tensor_quantize_f32(left_values, 4U, REAPER_TENSOR_FORMAT_FP16,
                                      1.0F, short_buffer, sizeof short_buffer) ==
           REAPER_TENSOR_CAPACITY);
    assert(reaper_tensor_quantize_f32(left_values, 4U, REAPER_TENSOR_FORMAT_INT8_SYMMETRIC,
                                      0.0F, short_buffer, sizeof short_buffer) ==
           REAPER_TENSOR_INVALID_ARGUMENT);
}

static void test_rejects_non_finite_values(void)
{
    const float values[] = { 1.0F, NAN };
    uint8_t output[2] = { 0U };
    assert(reaper_tensor_quantize_f32(values, 2U, REAPER_TENSOR_FORMAT_FP8_E4M3FN,
                                      1.0F, output, sizeof output) ==
           REAPER_TENSOR_NUMERIC_RANGE);
}

static void test_fp16_handles_unaligned_byte_storage(void)
{
    const float values[] = { -1.0F, 0.5F, 1.0F };
    unsigned char encoded_storage[sizeof(uint16_t) * 3U + 1U];
    float decoded[3] = { 0.0F, 0.0F, 0.0F };

    assert(reaper_tensor_quantize_f32(values, 3U, REAPER_TENSOR_FORMAT_FP16, 1.0F,
                                      encoded_storage + 1U, sizeof(encoded_storage) - 1U) ==
           REAPER_TENSOR_OK);
    assert(reaper_tensor_dequantize_f32(encoded_storage + 1U, sizeof(encoded_storage) - 1U,
                                        3U, REAPER_TENSOR_FORMAT_FP16, 1.0F,
                                        decoded, 3U) == REAPER_TENSOR_OK);
    assert(fabsf(decoded[0] + 1.0F) < 0.001F);
    assert(fabsf(decoded[2] - 1.0F) < 0.001F);
}

int main(void)
{
    test_matrix_multiply();
    test_strided_inputs_and_outputs();
    test_elementwise_operations();
    test_quantization_formats();
    test_rejects_invalid_shapes_and_buffers();
    test_rejects_non_finite_values();
    test_fp16_handles_unaligned_byte_storage();
    puts("Reaper tensor compute contracts passed.");
    return 0;
}
