#include "reaper/rpr_core.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_core_inventory(void)
{
    const uint64_t expected =
        RPR_CORE_CAP_BOUNDED_MEMORY_ARENAS |
        RPR_CORE_CAP_TYPED_IR_V1_VERIFY |
        RPR_CORE_CAP_TYPED_IR_V2_VERIFY |
        RPR_CORE_CAP_NATIVE_EXPRESSION_EMISSION |
        RPR_CORE_CAP_SINGLE_FACADE_ENTRYPOINT;
    RprCoreInfo info = {0};

    assert(rpr_core_query_info(&info) == RPR_CORE_OK);
    assert(info.abi_version == RPR_CORE_ABI_VERSION);
    assert(info.struct_size == (uint32_t)sizeof(info));
    assert((info.capabilities & expected) == expected);
    assert(rpr_core_query_info(NULL) == RPR_CORE_INVALID_ARGUMENT);
}

static void test_existing_native_frontend_uses_bounded_arena(void)
{
    union {
        max_align_t alignment;
        unsigned char bytes[4096];
    } storage;
    ReaperArena arena = {0};
    ReaperArenaStats stats = {0};
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    ReaperAst ast = {0};
    ReaperParseError parse_error = {{0}, 0u, 0u};

    assert(reaper_arena_init(&arena, storage.bytes, sizeof(storage.bytes)) ==
           REAPER_MEMORY_OK);
    assert(reaper_lex("20 + 22", &tokens, &lex_error));
    assert(reaper_parse_expression_in_arena(
        &tokens, &arena, &ast, &parse_error
    ));
    assert(ast.root < ast.length);
    assert(ast.items[ast.root].kind == REAPER_AST_BINARY);
    assert(strcmp(ast.items[ast.root].text, "+") == 0);
    assert(reaper_arena_get_stats(&arena, &stats) == REAPER_MEMORY_OK);
    assert(stats.allocation_count > 0u);

    reaper_tokens_free(&tokens);
    assert(reaper_arena_destroy(&arena) == REAPER_MEMORY_OK);
}

static void test_native_c17_expression_emission(void)
{
    char generated[16384];
    size_t generated_length = 0u;
    ReaperCompilerPipelineError error = {0};

    assert(reaper_native_compile_expression_c17(
        "(20 + 22) * 2",
        "tests/librpr_core_smoke.rpr",
        "host-c17",
        generated,
        sizeof(generated),
        &generated_length,
        &error
    ));
    assert(error.stage == REAPER_COMPILER_PIPELINE_STAGE_NONE);
    assert(generated_length > 0u);
    assert(generated_length == strlen(generated));
    assert(strstr(generated, "ReaperGeneratedInstruction") != NULL);
}

int main(void)
{
    test_core_inventory();
    test_existing_native_frontend_uses_bounded_arena();
    test_native_c17_expression_emission();
    puts("librpr_core native foundation tests: 3 groups passed");
    return 0;
}
