#include "reaper/backend.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef REAPER_TYPED_IR_BACKEND_FIXTURE_PATH
#error "REAPER_TYPED_IR_BACKEND_FIXTURE_PATH must point to the generated C17 fixture"
#endif

int reaper_generated_typed_ir_entry(int64_t *result);

static const unsigned char source_text[] = "((20+22)*2)-42";
static const ReaperSourceFile sources[] = {
    { 7u, "examples/add.rpr", source_text, sizeof source_text - 1u, 1u }
};
static const ReaperSpan spans[] = {
    { 3u, 7u, 0u, sizeof source_text - 1u, 1u, 1u, 1u, 15u }
};
static const ReaperTypedIrType types[] = {
    { 0u, REAPER_TIR_TYPE_UNIT, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
      0u, 0u, 1u, 0u, 0u, 3u, "unit" },
    { 1u, REAPER_TIR_TYPE_I64, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
      0u, 8u, 8u, 0u, 0u, 3u, "i64" }
};
static const ReaperTypedIrValue values[] = {
    { 0u, 10u, 1u, REAPER_TIR_OP_CONST_I64,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 20, 3u },
    { 1u, 10u, 1u, REAPER_TIR_OP_CONST_I64,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 22, 3u },
    { 2u, 10u, 1u, REAPER_TIR_OP_ADD_I64, 0u, 1u, 0, 3u },
    { 3u, 10u, 1u, REAPER_TIR_OP_COPY, 2u, REAPER_TIR_NO_ID, 0, 3u },
    { 4u, 10u, 1u, REAPER_TIR_OP_CONST_I64,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 2, 3u },
    { 5u, 10u, 1u, REAPER_TIR_OP_MUL_I64, 4u, 2u, 0, 3u },
    { 6u, 10u, 1u, REAPER_TIR_OP_SUB_I64, 5u, 3u, 0, 3u }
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
    FILE *file = fopen(REAPER_TYPED_IR_BACKEND_FIXTURE_PATH, "rb");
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

static void test_manifest_and_verified_typed_ir_emission(void) {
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

    assert(strcmp(manifest->backend_id, REAPER_HOST_C17_TYPED_IR_BACKEND_ID) == 0);
    assert(manifest->schema_version == REAPER_TIR_VERSION);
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
    assert(result == 42);
}

static void test_malformed_ir_fails_closed(void) {
    ReaperTypedIrValue malformed_values[3];
    ReaperTypedIrModule malformed = module;
    ReaperImportError error;
    char output[128];
    size_t output_bytes = 99u;

    memcpy(malformed_values, values, sizeof values);
    malformed_values[2].lhs = 99u;
    malformed.values = malformed_values;
    assert(reaper_backend_host_c17_emit_typed_ir(
        &malformed, output, sizeof output, &output_bytes, &error
    ) == REAPER_IMPORT_VERIFICATION_ERROR);
    assert(output_bytes == 0u);
    assert(output[0] == '\0');
    assert(error.status == REAPER_IMPORT_VERIFICATION_ERROR);
    assert(error.instruction_index == 2u);
}

static void test_unsupported_parameter_type_fails_closed(void) {
    ReaperTypedIrType extended_types[3];
    memcpy(extended_types, types, sizeof types);
    extended_types[2] = (ReaperTypedIrType){
        2u, REAPER_TIR_TYPE_F64, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
        0u, 8u, 8u, 0u, 0u, 3u, "f64"
    };
    ReaperTypedIrParameter parameter = { 9u, "input", 2u, 3u };
    ReaperTypedIrFunction function = functions[0];
    ReaperTypedIrModule parameterized = module;
    ReaperImportError error;
    char output[128] = "dirty";
    size_t output_bytes = 1u;

    function.parameter_count = 1u;
    parameterized.types = extended_types;
    parameterized.type_count = 3u;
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

static void test_output_capacity_is_bounded_and_atomic(void) {
    char output[8] = "dirty";
    size_t output_bytes = 123u;
    ReaperImportError error;

    assert(reaper_backend_host_c17_emit_typed_ir(
        &module, output, sizeof output, &output_bytes, &error
    ) == REAPER_IMPORT_CAPACITY_EXCEEDED);
    assert(output_bytes == 0u);
    assert(output[0] == '\0');
    assert(error.status == REAPER_IMPORT_CAPACITY_EXCEEDED);
}

int main(void) {
    test_manifest_and_verified_typed_ir_emission();
    test_malformed_ir_fails_closed();
    test_unsupported_parameter_type_fails_closed();
    test_output_capacity_is_bounded_and_atomic();
    puts("typed IR host C17 backend tests: 4 groups passed");
    return 0;
}
