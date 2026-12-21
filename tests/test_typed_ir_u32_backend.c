#include "reaper/backend.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef REAPER_TYPED_IR_U32_BACKEND_FIXTURE_PATH
#error "REAPER_TYPED_IR_U32_BACKEND_FIXTURE_PATH must point to the generated C17 fixture"
#endif

/* Include the generated fixture in this test translation unit so its private
 * checked helpers can be exercised at arithmetic boundaries as well. */
#include REAPER_TYPED_IR_U32_BACKEND_FIXTURE_PATH

int reaper_generated_typed_ir_entry(int64_t *result);

static const unsigned char source_text[] = "u32: (120 + 24 - 24) * 24 / 48";
static const ReaperSourceFile sources[] = {
    { 7u, "examples/u32-arithmetic.rpr", source_text, sizeof source_text - 1u, 1u }
};
static const ReaperSpan spans[] = {
    { 3u, 7u, 0u, sizeof source_text - 1u, 1u, 1u, 1u,
      (uint32_t)(sizeof source_text) }
};
static const ReaperTypedIrType types[] = {
    { 0u, REAPER_TIR_TYPE_UNIT, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
      0u, 0u, 1u, 0u, 0u, 3u, "unit" },
    { 1u, REAPER_TIR_TYPE_U32, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
      0u, 4u, 4u, 0u, 0u, 3u, "u32" }
};
static const ReaperTypedIrValue values[] = {
    { 0u, 10u, 1u, REAPER_TIR_OP_CONST_U32,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 120, 3u },
    { 1u, 10u, 1u, REAPER_TIR_OP_CONST_U32,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 24, 3u },
    { 2u, 10u, 1u, REAPER_TIR_OP_ADD_U32, 0u, 1u, 0, 3u },
    { 3u, 10u, 1u, REAPER_TIR_OP_SUB_U32, 2u, 1u, 0, 3u },
    { 4u, 10u, 1u, REAPER_TIR_OP_MUL_U32, 3u, 1u, 0, 3u },
    { 5u, 10u, 1u, REAPER_TIR_OP_CONST_U32,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 48, 3u },
    { 6u, 10u, 1u, REAPER_TIR_OP_DIV_U32, 4u, 5u, 0, 3u }
};
static const ReaperTypedIrBlock blocks[] = {
    { 10u, 9u, 0u, 7u, REAPER_TIR_TERM_RETURN, 6u,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 3u }
};
static const ReaperTypedIrFunction functions[] = {
    { 9u, "main", 1u, 0u, 0u, 0u, 1u, 10u, 3u }
};
static const ReaperTypedIrModule module = {
    REAPER_TIR_VERSION,
    "x86_64-unknown-linux-gnu",
    8u,
    8u,
    { sources, 1u, spans, 1u },
    types, sizeof types / sizeof types[0],
    NULL, 0u,
    NULL, 0u,
    values, sizeof values / sizeof values[0],
    blocks, sizeof blocks / sizeof blocks[0],
    functions, sizeof functions / sizeof functions[0]
};

static char *read_fixture(size_t *length) {
    FILE *file = fopen(REAPER_TYPED_IR_U32_BACKEND_FIXTURE_PATH, "rb");
    long size;
    char *data;
    assert(file != NULL);
    assert(fseek(file, 0, SEEK_END) == 0);
    size = ftell(file);
    assert(size >= 0);
    assert(fseek(file, 0, SEEK_SET) == 0);
    data = (char *)malloc((size_t)size + 1u);
    assert(data != NULL);
    assert(fread(data, 1u, (size_t)size, file) == (size_t)size);
    data[size] = '\0';
    fclose(file);
    *length = (size_t)size;
    return data;
}

static void test_manifest_verification_and_c17_output(void) {
    const ReaperTypedIrBackendManifest *manifest =
        reaper_backend_host_c17_typed_ir_manifest();
    const uint32_t expected_ops =
        REAPER_BACKEND_TIR_OP_CONST_I64 |
        REAPER_BACKEND_TIR_OP_ADD_I64 |
        REAPER_BACKEND_TIR_OP_SUB_I64 |
        REAPER_BACKEND_TIR_OP_MUL_I64 |
        REAPER_BACKEND_TIR_OP_COPY |
        REAPER_BACKEND_TIR_OP_CONST_U32 |
        REAPER_BACKEND_TIR_OP_ADD_U32 |
        REAPER_BACKEND_TIR_OP_SUB_U32 |
        REAPER_BACKEND_TIR_OP_MUL_U32 |
        REAPER_BACKEND_TIR_OP_DIV_U32 |
        REAPER_BACKEND_TIR_OP_PARAMETER;
    ReaperImportError error;
    char generated[8192];
    size_t generated_bytes = 0u;
    size_t fixture_bytes = 0u;
    char *golden;
    int64_t result = -1;

    assert(manifest->supported_opcodes == expected_ops);
    assert(manifest->supported_terminators == REAPER_BACKEND_TIR_TERM_RETURN);
    assert(manifest->source_emission_only == 1u);
    assert(reaper_typed_ir_verify(&module, NULL));
    assert(reaper_backend_host_c17_emit_typed_ir(
        &module, generated, sizeof generated, &generated_bytes, &error
    ) == REAPER_IMPORT_OK);
    assert(generated_bytes == strlen(generated));
    golden = read_fixture(&fixture_bytes);
    assert(generated_bytes == fixture_bytes);
    assert(memcmp(generated, golden, generated_bytes) == 0);
    free(golden);

    assert(reaper_generated_typed_ir_entry(&result) == 1);
    assert(result == 60);
    assert(reaper_generated_typed_ir_entry(NULL) == 0);
}

static void test_checked_u32_fault_paths(void) {
    uint32_t result = 0u;

    assert(reaper_tir_add_u32(UINT32_MAX, 0u, &result));
    assert(result == UINT32_MAX);
    assert(!reaper_tir_add_u32(UINT32_MAX, 1u, &result));
    assert(!reaper_tir_sub_u32(0u, 1u, &result));
    assert(!reaper_tir_mul_u32(UINT32_MAX, 2u, &result));
    assert(reaper_tir_mul_u32(UINT32_MAX, 1u, &result));
    assert(result == UINT32_MAX);
    assert(!reaper_tir_div_u32(1u, 0u, &result));
}

static void test_u32_constant_range_is_verified(void) {
    ReaperTypedIrValue malformed_values[7];
    ReaperTypedIrModule malformed = module;
    ReaperTypedIrError error;

    memcpy(malformed_values, values, sizeof values);
    malformed_values[0].immediate = -1;
    malformed.values = malformed_values;
    assert(!reaper_typed_ir_verify(&malformed, &error));
    assert(error.code == REAPER_TIR_ERROR_VALUE);

    malformed_values[0].immediate = (int64_t)UINT32_MAX + 1;
    assert(!reaper_typed_ir_verify(&malformed, &error));
    assert(error.code == REAPER_TIR_ERROR_VALUE);
}

static void test_unsupported_signature_fails_closed(void) {
    ReaperTypedIrParameter parameter = { 9u, "input", 1u, 3u };
    ReaperTypedIrFunction function = functions[0];
    ReaperTypedIrModule parameterized = module;
    ReaperImportError error;
    char output[128];
    size_t output_bytes = 0u;

    function.parameter_count = 1u;
    parameterized.functions = &function;
    parameterized.parameters = &parameter;
    parameterized.parameter_count = 1u;
    assert(reaper_typed_ir_verify(&parameterized, NULL));
    assert(reaper_backend_host_c17_emit_typed_ir(
        &parameterized, output, sizeof output, &output_bytes, &error
    ) == REAPER_IMPORT_UNSUPPORTED);
    assert(output_bytes == 0u);
    assert(output[0] == '\0');
}

static void test_output_capacity_is_bounded(void) {
    ReaperImportError error;
    char output[8] = "dirty";
    size_t output_bytes = 99u;
    assert(reaper_backend_host_c17_emit_typed_ir(
        &module, output, sizeof output, &output_bytes, &error
    ) == REAPER_IMPORT_CAPACITY_EXCEEDED);
    assert(output_bytes == 0u);
    assert(output[0] == '\0');
}

int main(void) {
    test_manifest_verification_and_c17_output();
    test_checked_u32_fault_paths();
    test_u32_constant_range_is_verified();
    test_unsupported_signature_fails_closed();
    test_output_capacity_is_bounded();
    puts("typed IR u32 host C17 backend tests: 5 groups passed");
    return 0;
}
