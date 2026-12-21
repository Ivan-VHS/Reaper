#include "reaper/backend.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef REAPER_TYPED_IR_PARAMETER_BACKEND_FIXTURE_PATH
#error "REAPER_TYPED_IR_PARAMETER_BACKEND_FIXTURE_PATH must point to the generated C17 fixture"
#endif

int reaper_generated_typed_ir_entry(int64_t *result, int64_t arg0);

static const unsigned char source_text[] = "input + 2";
static const ReaperSourceFile sources[] = {
    { 7u, "examples/parameter.rpr", source_text, sizeof source_text - 1u, 1u }
};
static const ReaperSpan spans[] = {
    { 3u, 7u, 0u, sizeof source_text - 1u, 1u, 1u, 1u,
      (uint32_t)(sizeof source_text) }
};
static const ReaperTypedIrType types[] = {
    { 0u, REAPER_TIR_TYPE_UNIT, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
      0u, 0u, 1u, 0u, 0u, 3u, "unit" },
    { 1u, REAPER_TIR_TYPE_I64, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
      0u, 8u, 8u, 0u, 0u, 3u, "i64" }
};
static const ReaperTypedIrParameter parameters[] = {
    { 9u, "input", 1u, 3u }
};
static const ReaperTypedIrValue values[] = {
    { 0u, 10u, 1u, REAPER_TIR_OP_PARAMETER,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 0, 3u },
    { 1u, 10u, 1u, REAPER_TIR_OP_CONST_I64,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 2, 3u },
    { 2u, 10u, 1u, REAPER_TIR_OP_ADD_I64, 0u, 1u, 0, 3u }
};
static const ReaperTypedIrBlock blocks[] = {
    { 10u, 9u, 0u, 3u, REAPER_TIR_TERM_RETURN, 2u,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 3u }
};
static const ReaperTypedIrFunction functions[] = {
    { 9u, "increment_by_two", 1u, 0u, 1u, 0u, 1u, 10u, 3u }
};
static const ReaperTypedIrModule module = {
    REAPER_TIR_VERSION,
    "x86_64-unknown-linux-gnu",
    8u,
    8u,
    { sources, 1u, spans, 1u },
    types, sizeof types / sizeof types[0],
    NULL, 0u,
    parameters, sizeof parameters / sizeof parameters[0],
    values, sizeof values / sizeof values[0],
    blocks, sizeof blocks / sizeof blocks[0],
    functions, sizeof functions / sizeof functions[0]
};

static char *read_fixture(size_t *length) {
    FILE *file = fopen(REAPER_TYPED_IR_PARAMETER_BACKEND_FIXTURE_PATH, "rb");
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

static void test_parameterized_function_emits_and_executes(void) {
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
    assert(reaper_typed_ir_verify(&module, NULL));
    assert(reaper_backend_host_c17_emit_typed_ir(
        &module, generated, sizeof generated, &generated_bytes, &error
    ) == REAPER_IMPORT_OK);
    assert(generated_bytes == strlen(generated));
    golden = read_fixture(&fixture_bytes);
    assert(generated_bytes == fixture_bytes);
    assert(memcmp(generated, golden, generated_bytes) == 0);
    free(golden);

    assert(reaper_generated_typed_ir_entry(&result, 40) == 1);
    assert(result == 42);
}

static void test_invalid_parameter_index_fails_closed(void) {
    ReaperTypedIrValue malformed_values[3];
    ReaperTypedIrModule malformed = module;
    ReaperImportError error;
    char output[128] = "dirty";
    size_t output_bytes = 99u;

    memcpy(malformed_values, values, sizeof values);
    malformed_values[0].immediate = 1;
    malformed.values = malformed_values;

    assert(reaper_backend_host_c17_emit_typed_ir(
        &malformed, output, sizeof output, &output_bytes, &error
    ) == REAPER_IMPORT_VERIFICATION_ERROR);
    assert(output_bytes == 0u);
    assert(output[0] == '\0');
    assert(error.status == REAPER_IMPORT_VERIFICATION_ERROR);
}

int main(void) {
    test_parameterized_function_emits_and_executes();
    test_invalid_parameter_index_fails_closed();
    puts("typed IR parameter backend tests: 2 groups passed");
    return 0;
}
