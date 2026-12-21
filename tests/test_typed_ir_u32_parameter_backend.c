#include "reaper/backend.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef REAPER_TYPED_IR_U32_PARAMETER_BACKEND_FIXTURE_PATH
#error "REAPER_TYPED_IR_U32_PARAMETER_BACKEND_FIXTURE_PATH must point to the generated C17 fixture"
#endif

int reaper_generated_typed_ir_entry(int64_t *result, uint32_t arg0);

static const unsigned char source_text[] = "input + 2";
static const ReaperSourceFile sources[] = {
    { 7u, "examples/u32_parameter.rpr", source_text, sizeof source_text - 1u, 1u }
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
static const ReaperTypedIrParameter parameters[] = {
    { 9u, "input", 1u, 3u }
};
static const ReaperTypedIrValue values[] = {
    { 0u, 10u, 1u, REAPER_TIR_OP_PARAMETER,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 0, 3u },
    { 1u, 10u, 1u, REAPER_TIR_OP_CONST_U32,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 2, 3u },
    { 2u, 10u, 1u, REAPER_TIR_OP_ADD_U32, 0u, 1u, 0, 3u }
};
static const ReaperTypedIrBlock blocks[] = {
    { 10u, 9u, 0u, 3u, REAPER_TIR_TERM_RETURN, 2u,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 3u }
};
static const ReaperTypedIrFunction functions[] = {
    { 9u, "increment_u32", 1u, 0u, 1u, 0u, 1u, 10u, 3u }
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
    FILE *file = fopen(REAPER_TYPED_IR_U32_PARAMETER_BACKEND_FIXTURE_PATH, "rb");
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

static void test_u32_parameter_is_emitted_with_its_exact_type(void) {
    const ReaperTypedIrBackendManifest *manifest =
        reaper_backend_host_c17_typed_ir_manifest();
    ReaperImportError error;
    char generated[8192];
    size_t generated_bytes = 0u;
    size_t fixture_bytes = 0u;
    char *golden;
    int64_t result = -1;

    assert((manifest->supported_opcodes & REAPER_BACKEND_TIR_OP_PARAMETER) != 0u);
    assert(reaper_typed_ir_verify(&module, NULL));
    assert(reaper_backend_host_c17_emit_typed_ir(
        &module, generated, sizeof generated, &generated_bytes, &error
    ) == REAPER_IMPORT_OK);
    assert(generated_bytes == strlen(generated));
    golden = read_fixture(&fixture_bytes);
    assert(generated_bytes == fixture_bytes);
    assert(memcmp(generated, golden, generated_bytes) == 0);
    free(golden);

    assert(reaper_generated_typed_ir_entry(&result, UINT32_C(40)) == 1);
    assert(result == 42);
}

int main(void) {
    test_u32_parameter_is_emitted_with_its_exact_type();
    puts("typed IR u32 parameter backend tests: 1 group passed");
    return 0;
}
