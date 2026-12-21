#include "reaper/compiler_pipeline.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_expression_compiles_through_all_stages(void) {
    char generated[16384];
    size_t generated_length = 0u;
    ReaperCompilerPipelineError error;

    assert(reaper_native_compile_expression_c17(
        "-(19 + 23) * 2",
        "examples/native_expression.rpr",
        "native.desktop",
        generated,
        sizeof generated,
        &generated_length,
        &error
    ));

    assert(error.stage == REAPER_COMPILER_PIPELINE_STAGE_NONE);
    assert(generated_length > 0u);
    assert(generated_length == strlen(generated));
    assert(strstr(generated, "ReaperGeneratedInstruction") != NULL);
    assert(strstr(generated, "native.desktop") != NULL);
    assert(strstr(generated, "lir.native_unary") != NULL);
    assert(strstr(generated, "lir.native_arithmetic") != NULL);
}

static void test_semantic_failure_keeps_source_location(void) {
    char generated[1024] = "stale";
    size_t generated_length = 77u;
    ReaperCompilerPipelineError error;

    assert(!reaper_native_compile_expression_c17(
        "unknown_name + 2",
        "examples/unknown.rpr",
        "native.desktop",
        generated,
        sizeof generated,
        &generated_length,
        &error
    ));

    assert(error.stage == REAPER_COMPILER_PIPELINE_STAGE_HIR);
    assert(strcmp(error.source, "examples/unknown.rpr") == 0);
    assert(error.line == 1u);
    assert(error.column > 0u);
    assert(strstr(error.message, "identifier") != NULL);
    assert(generated[0] == '\0');
    assert(generated_length == 0u);
}

static void test_parser_failure_is_stage_aware(void) {
    char generated[1024];
    size_t generated_length = 0u;
    ReaperCompilerPipelineError error;

    assert(!reaper_native_compile_expression_c17(
        "1 + )",
        "examples/invalid.rpr",
        "native.desktop",
        generated,
        sizeof generated,
        &generated_length,
        &error
    ));

    assert(error.stage == REAPER_COMPILER_PIPELINE_STAGE_PARSER);
    assert(error.line == 1u);
    assert(error.column > 0u);
    assert(generated[0] == '\0');
    assert(generated_length == 0u);
}

static void test_output_capacity_failure_is_atomic(void) {
    char generated[8] = "dirty";
    size_t generated_length = 123u;
    ReaperCompilerPipelineError error;

    assert(!reaper_native_compile_expression_c17(
        "(20 + 22) * 2",
        "examples/capacity.rpr",
        "native.desktop",
        generated,
        sizeof generated,
        &generated_length,
        &error
    ));

    assert(error.stage == REAPER_COMPILER_PIPELINE_STAGE_C17);
    assert(generated[0] == '\0');
    assert(generated_length == 0u);
}

static void test_arguments_are_checked(void) {
    char generated[32] = "dirty";
    size_t generated_length = 1u;
    ReaperCompilerPipelineError error;

    assert(!reaper_native_compile_expression_c17(
        "1 + 2",
        "arguments.rpr",
        "",
        generated,
        sizeof generated,
        &generated_length,
        &error
    ));

    assert(error.stage == REAPER_COMPILER_PIPELINE_STAGE_ARGUMENTS);
    assert(generated[0] == '\0');
    assert(generated_length == 0u);
}

int main(void) {
    test_expression_compiles_through_all_stages();
    test_semantic_failure_keeps_source_location();
    test_parser_failure_is_stage_aware();
    test_output_capacity_failure_is_atomic();
    test_arguments_are_checked();
    puts("native compiler pipeline tests: 5 groups passed");
    return 0;
}
